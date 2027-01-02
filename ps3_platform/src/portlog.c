#define _POSIX_C_SOURCE 200809L
#include "portlog.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#ifndef PROBE_PS3
#include <signal.h>
#endif
#ifdef PROBE_PS3
#include <lv2/systime.h>
#include <sys/systime.h>
#endif
#define RING 256u
#define LIMIT (1024u*1024u)
#define PATHMAX 512
typedef struct {uint64_t seq,ms;uint32_t addr;char name[96];} Trace;
typedef struct {const char* name;FILE *fp;size_t bytes;} Log;
enum { RUN, START, MISSING, FILES, WATCH, COUNT };
static Log logs[COUNT]={{"runtime.log",0,0},{"startup.log",0,0},{"missing_apis.log",0,0},{"file_access.log",0,0},{"watchdog.log",0,0}};
static Trace ring[RING];static uint64_t trace_seq,last_snapshot,origin,beat;static char dir[PATHMAX],stage[96]="not started";
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;static pthread_t worker;static unsigned timeout;
static int active,watch_running,watch_stop,watch_warned,crash_fd=-1;
static uint64_t now(void){
#ifdef PROBE_PS3
 return (uint64_t)sysGetSystemTime()/1000u;
#else
 struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return 0;return (uint64_t)t.tv_sec*1000u+t.tv_nsec/1000000u;
#endif
}
static int path(char *out,size_t n,const char *name,const char *suffix){
 int k=snprintf(out,n,"%s/%s%s",dir,name,suffix?suffix:"");return k>=0&&(size_t)k<n;
}
static void clean(char *s){for(;*s;s++)if(*s=='\n'||*s=='\r'||*s=='\t')*s=' ';}
static void durable(FILE*f){if(f){fflush(f);
#ifndef PROBE_PS3
 fsync(fileno(f));
#endif
}}
static int log_replace(const char *a,const char *b){
 if(rename(a,b)==0)return 0;
 struct stat src,dst;
 if(stat(a,&src)||stat(b,&dst)||!S_ISREG(src.st_mode)||!S_ISREG(dst.st_mode))return -1;
 if(unlink(b)&&errno!=ENOENT)return -1;
 return rename(a,b);
}
static FILE *new_log(const char *n){char p[PATHMAX],prev[PATHMAX];if(!path(p,sizeof p,n,NULL)||!path(prev,sizeof prev,n,".previous"))return NULL;
 if(log_replace(p,prev)&&errno!=ENOENT)return fopen(p,"a");
 return fopen(p,"w");}
static void log_write(unsigned idx,const char *line,int critical){
 Log*l=&logs[idx];if(!l->fp)return;size_t n=strlen(line);if(l->bytes+n>LIMIT){
  fclose(l->fp);l->fp=NULL;char p[PATHMAX],old[PATHMAX];
  if(path(p,sizeof p,l->name,NULL)&&path(old,sizeof old,l->name,".1")&&(!log_replace(p,old)||errno==ENOENT))l->fp=fopen(p,"w");
  l->bytes=0;if(!l->fp){fprintf(stderr,"portlog: rotation failed for %s\n",l->name);return;}
 }
 if(fwrite(line,1,n,l->fp)!=n){fprintf(stderr,"portlog: write failed %s\n",l->name);return;}l->bytes+=n;
 if(critical)durable(l->fp);
}
static void emit(pl_level lv,const char *cat,const char *message){
 static const char*names[]={"DEBUG","INFO","WARN","ERROR"};char line[896];
 snprintf(line,sizeof line,"[%010llu ms] [%s] [%s] %s\n",(unsigned long long)(now()-origin),names[(unsigned)lv<4?(unsigned)lv:PL_ERROR],cat,message);
 int critical=lv>=PL_WARN||!strcmp(cat,"STARTUP");
 log_write(RUN,line,critical);
 if(!strcmp(cat,"STARTUP"))log_write(START,line,1);
 if(!strcmp(cat,"MISSING_API"))log_write(MISSING,line,1);
 if(!strcmp(cat,"FILE"))log_write(FILES,line,critical);
 if(!strcmp(cat,"WATCHDOG"))log_write(WATCH,line,1);
 if(lv>=PL_ERROR)fputs(line,stderr);
}
/* One guest thread produces events. Snapshot readers skip overwritten slots. */
enum { HISTORY=2048 };
typedef struct { unsigned seq,kind,caller,detail,value; } Record;
static Record history[HISTORY];
static unsigned newest;
static Record early[256];
#define LOAD(x) __atomic_load_n(&(x),__ATOMIC_ACQUIRE)
#define SAVE(x,v) __atomic_store_n(&(x),(v),__ATOMIC_RELEASE)
void pl_record(unsigned kind,unsigned caller,unsigned detail,unsigned value){
 unsigned n=LOAD(newest)+1;
 if(!n)n=1;
 Record *r=&history[n%HISTORY];
 SAVE(r->seq,0);SAVE(r->kind,kind);SAVE(r->caller,caller);
 SAVE(r->detail,detail);SAVE(r->value,value);SAVE(r->seq,n);
 if(n<=256)early[n-1]=(Record){n,kind,caller,detail,value};
 SAVE(newest,n);
}
static void history_dump(FILE *f){
 unsigned last=LOAD(newest),count=last>HISTORY?HISTORY:last;
 fprintf(f,"Juliet events=%u (1 function+esp, 2 import+arg1, 3 import+result, 4 frame, 5 COM dispatch, 6 allocation)\n",last);
 for(unsigned i=0;i<last&&i<256&&i<last-count;i++){
  Record r=early[i];
  fprintf(f,"%u %u %08x %08x %08x\n",r.seq,r.kind,r.caller,r.detail,r.value);
 }
 for(unsigned i=0;i<count;i++){
  unsigned n=last-count+i+1;Record *r=&history[n%HISTORY];
  if(LOAD(r->seq)!=n)continue;
  unsigned k=LOAD(r->kind),a=LOAD(r->caller),b=LOAD(r->detail),v=LOAD(r->value);
  if(LOAD(r->seq)==n)fprintf(f,"%u %u %08x %08x %08x\n",n,k,a,b,v);
 }
}
static void snapshot(void){
 char temp[PATHMAX],dest[PATHMAX];if(!path(temp,sizeof temp,"recent_trace.log",".tmp")||!path(dest,sizeof dest,"recent_trace.log",NULL))return;
 FILE*f=fopen(temp,"w");if(!f)return;
 fprintf(f,"Juliet SCPJ00410 stage=%s total_trace_calls=%llu\n",stage,(unsigned long long)trace_seq);
 uint64_t first=trace_seq>RING?trace_seq-RING:0;
 for(uint64_t i=first;i<trace_seq;i++){Trace*t=&ring[i%RING];fprintf(f,"%llu %llu ms 0x%08x %s\n",(unsigned long long)t->seq,(unsigned long long)t->ms,(unsigned)t->addr,t->name);}
 history_dump(f);
 durable(f);int close_result=fclose(f);if(!close_result){if(log_replace(temp,dest))fprintf(stderr,"portlog: trace rename failed: %s\n",strerror(errno));}
 last_snapshot=now();
}
int pl_open(const char *directory,const char *build){
 if(!directory||!build||strlen(directory)>sizeof(dir)-40)return 0;
 pthread_mutex_lock(&lock);if(active){pthread_mutex_unlock(&lock);return 0;}
 strcpy(dir,directory);if(mkdir(dir,0755)&&errno!=EEXIST){pthread_mutex_unlock(&lock);return 0;}
 /* Check a real write before rotating the previous run, even on a full USB. */
 char probe[PATHMAX];
 if(!path(probe,sizeof probe,".juliet-write",NULL)){pthread_mutex_unlock(&lock);return 0;}
 int fd=open(probe,O_CREAT|O_WRONLY|O_TRUNC,0644);
 if(fd<0){pthread_mutex_unlock(&lock);return 0;}
 int written=write(fd,"JULIET",5)==5;
 int closed=close(fd);unlink(probe);
 if(!written||closed){pthread_mutex_unlock(&lock);return 0;}
 unsigned opened=0;for(unsigned i=0;i<COUNT;i++){logs[i].fp=new_log(logs[i].name);logs[i].bytes=0;opened+=!!logs[i].fp;}
 char p[PATHMAX],prev[PATHMAX];
 if(path(p,sizeof p,"crash.log",NULL)&&path(prev,sizeof prev,"crash.log",".previous")&&(!log_replace(p,prev)||errno==ENOENT))crash_fd=open(p,O_CREAT|O_WRONLY|O_APPEND,0644);
 if(path(p,sizeof p,"recent_trace.log",NULL)&&path(prev,sizeof prev,"recent_trace.log",".previous"))log_replace(p,prev);
 if(opened!=COUNT||crash_fd<0){for(unsigned i=0;i<COUNT;i++)if(logs[i].fp){fclose(logs[i].fp);logs[i].fp=NULL;}if(crash_fd>=0)close(crash_fd);crash_fd=-1;pthread_mutex_unlock(&lock);return 0;}
 active=1;origin=beat=last_snapshot=now();trace_seq=0;SAVE(newest,0);watch_stop=watch_warned=0;strcpy(stage,"logger initialized");
 char msg[300];snprintf(msg,sizeof msg,"build=%s logger initialized",build);clean(msg);emit(PL_INFO,"STARTUP",msg);
 for(unsigned i=2;i<COUNT;i++)log_write(i,"Alpha 4 Juliet SCPJ00410\n",1);
 snapshot();pthread_mutex_unlock(&lock);return 1;
}
void pl_event(pl_level lv,const char *category,const char *fmt,...){
 if(!category||!fmt)return;char msg[640],cat[64];snprintf(cat,sizeof cat,"%s",category);clean(cat);
 va_list a;va_start(a,fmt);vsnprintf(msg,sizeof msg,fmt,a);va_end(a);clean(msg);
 pthread_mutex_lock(&lock);if(active){emit(lv,cat,msg);if(lv>=PL_ERROR&&strcmp(cat,"FILE"))snapshot();}else if(lv>=PL_WARN)fprintf(stderr,"portlog [%s] %s\n",cat,msg);pthread_mutex_unlock(&lock);
}
void pl_stage(const char *s){if(!s)return;pthread_mutex_lock(&lock);if(active){snprintf(stage,sizeof stage,"%s",s);clean(stage);emit(PL_INFO,"STARTUP",stage);beat=now();}pthread_mutex_unlock(&lock);}
void pl_trace(uint32_t addr,const char *name){
 pthread_mutex_lock(&lock);if(active){Trace*t=&ring[trace_seq%RING];t->seq=++trace_seq;t->ms=now()-origin;t->addr=addr;snprintf(t->name,sizeof t->name,"%s",name?name:"?");clean(t->name);}pthread_mutex_unlock(&lock);
}
void pl_api(const char *name,uint32_t caller,uint32_t result){char s[96];snprintf(s,sizeof s,"API %s result=0x%08x",name?name:"?",result);pl_trace(caller,s);}
void pl_missing(const char* name,uint32_t caller){pl_trace(caller,name);pl_event(PL_ERROR,"MISSING_API","%s caller=0x%08x",name?name:"?",caller);}
void pl_file(const char* p,const char*action,int result,uint64_t bytes){pl_event(result?PL_ERROR:PL_INFO,"FILE","%s %s status=%d bytes=%llu",action?action:"?",p?p:"?",result,(unsigned long long)bytes);}
void pl_flush(void){pthread_mutex_lock(&lock);if(active){snapshot();for(unsigned i=0;i<COUNT;i++)durable(logs[i].fp);}pthread_mutex_unlock(&lock);}
void pl_heartbeat(void){pthread_mutex_lock(&lock);if(active){beat=now();watch_warned=0;}pthread_mutex_unlock(&lock);}
static void *watch_loop(void*unused){(void)unused;for(;;){
#ifdef PROBE_PS3
 sysUsleep(100000);
#else
 struct timespec delay={0,100000000};nanosleep(&delay,NULL);
#endif
 pthread_mutex_lock(&lock);if(watch_stop){pthread_mutex_unlock(&lock);return NULL;}
 static uint64_t drained;
 if(active&&now()-drained>=2000){
  for(unsigned i=0;i<COUNT;i++)fflush(logs[i].fp);
  drained=now();
 }
 uint64_t elapsed=now()-beat;if(active&&!watch_warned&&elapsed>=timeout){char msg[256];snprintf(msg,sizeof msg,"no main-thread heartbeat for %llu ms; stage=%s",(unsigned long long)elapsed,stage);emit(PL_ERROR,"WATCHDOG",msg);snapshot();watch_warned=1;}
 pthread_mutex_unlock(&lock);
 }}
int pl_watchdog_start(unsigned ms){if(ms<100)return 0;pthread_mutex_lock(&lock);if(!active||watch_running){pthread_mutex_unlock(&lock);return 0;}timeout=ms;watch_stop=0;beat=now();watch_running=pthread_create(&worker,NULL,watch_loop,NULL)==0;int ok=watch_running;pthread_mutex_unlock(&lock);return ok;}
#ifndef PROBE_PS3
static volatile sig_atomic_t marker_fd=-1;
static const int signals[]={SIGSEGV,SIGBUS,SIGILL,SIGFPE,SIGABRT};
static struct sigaction old[sizeof signals/sizeof signals[0]];static unsigned installed;
static void marker(int sig){int fd=(int)marker_fd;const char* msg="fatal signal; see recent_trace.log and runtime.log\n";size_t n=50;
 if(sig==SIGSEGV){msg="SIGSEGV\n";n=8;}else if(sig==SIGBUS){msg="SIGBUS\n";n=7;}else if(sig==SIGILL){msg="SIGILL\n";n=7;}else if(sig==SIGFPE){msg="SIGFPE\n";n=7;}else if(sig==SIGABRT){msg="SIGABRT\n";n=8;}
 if(fd>=0)(void)write(fd,msg,n);_exit(128+sig);}
int pl_install_crash_markers(void){pthread_mutex_lock(&lock);if(!active||installed){pthread_mutex_unlock(&lock);return 0;}marker_fd=crash_fd;
 struct sigaction a;memset(&a,0,sizeof a);a.sa_handler=marker;sigfillset(&a.sa_mask);
 for(unsigned i=0;i<sizeof signals/sizeof signals[0];i++){if(sigaction(signals[i],&a,&old[i]))break;installed++;}
 int ok=installed==sizeof signals/sizeof signals[0];if(!ok){while(installed){installed--;sigaction(signals[installed],&old[installed],NULL);}marker_fd=-1;}
 pthread_mutex_unlock(&lock);return ok;}
#else
int pl_install_crash_markers(void){return 0;}
#endif
void pl_close(void){pthread_mutex_lock(&lock);if(!active){pthread_mutex_unlock(&lock);return;}watch_stop=1;int join=watch_running;pthread_mutex_unlock(&lock);if(join)pthread_join(worker,NULL);
 pthread_mutex_lock(&lock);watch_running=0;emit(PL_INFO,"STARTUP","clean logger shutdown");snapshot();
#ifndef PROBE_PS3
 while(installed){installed--;sigaction(signals[installed],&old[installed],NULL);}marker_fd=-1;
#endif
 if(crash_fd>=0)close(crash_fd);crash_fd=-1;
 for(unsigned i=0;i<COUNT;i++){durable(logs[i].fp);fclose(logs[i].fp);logs[i].fp=NULL;}active=0;pthread_mutex_unlock(&lock);}
