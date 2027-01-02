#ifdef PROBE_PS3
extern void juliet_stage(unsigned);
#else
#define juliet_stage(x) ((void)0)
#endif
#include "recomp_types.h"
#include "recomp_funcs.h"
#include "portlog.h"
#include "ddraw_port.h"
uint32_t g_eax,g_ebx,g_ecx,g_edx,g_edi,g_esi,g_esp,g_ebp,g_cur_func;
double g_st[8]; int g_fp_top;
#include "hash.h"
#include <time.h>
#ifdef HOST_TEST
#include <sys/statvfs.h>
#else
#include <ppu-lv2.h>
static int disk_space(uint64_t *total,uint64_t *available){
 lv2syscall3(840,(u64)"/dev_hdd0",(u64)total,(u64)available);
 return_to_user_prog(int);
}
#endif
static uint64_t usec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000+t.tv_nsec/1000;}
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "scx.inc"
uint16_t g_fpu_cw=0x37f,g_seg_cs,g_seg_ds,g_seg_es;
uint32_t g_fs_base=0x20000,g_icall_count,g_icall_trace_idx,g_icall_from[ICALL_TRACE_SIZE],g_icall_trace[ICALL_TRACE_SIZE];
ptrdiff_t g_mem_base;
int32_t sco_scale=1,sco_screen_mode=-1,sco_screen_w=640,sco_screen_h=480;
uint32_t sco_unwind;
int sc_wide,sc_in_world;
static uint64_t sc_wide_notice;
#define mem sc_guest_ram
unsigned char mem[32*1024*1024] __attribute__((aligned(128)));
static unsigned last_progress;
static unsigned calls,top=0x700000,tls[64],ntls,api,allocs;
static jmp_buf unwind;
char reason[80]="BOOT";
unsigned stop_va,import_count,winmain;
#include "geometry_profile.inc"
static void stop(const char *why,uint32_t va){
 geom_profile_dump();
 snprintf(reason,sizeof reason,"%s",why);stop_va=va;
 pl_event(PL_WARN,"STOP","%s target=%08x from=%08x ESP=%08x calls=%u imports=%u",why,va,g_cur_func,g_esp,calls,import_count);
 pl_flush();longjmp(unwind,1);
}
void *hle_bounded_ptr(uint32_t va,uint64_t n){
 if(va>=sizeof mem||n>sizeof mem-va)stop("MEMORY LIMIT",va);
 return mem+va;
}
#include "../src/font.inc"
#include "fps.inc"
void recomp_trace_enter(uint32_t a){
 if(calls<256||!(calls&63u))pl_record(1,a,g_esp,0);
 geom_profile_enter(a);
 if(a==0x4644d0)meter.pending=1;
 if(a==0x4D97B0)pl_stage("CRT constructors");
 if(a==0x4308b0){winmain=1;pl_event(PL_INFO,"WINMAIN","esp=%08x top=%08x slots=%u",g_esp,top,allocs);pl_stage("WinMain");juliet_stage(7);}
 /* Preserve watchdog and frame markers even when trace sampling is active. */
#ifndef SC_FULL_TRACE
 if((calls&4095u)==0)
#endif
   pl_trace(a,"lifted");
 if((calls&1023)==1023)pl_heartbeat();if(++calls-last_progress>6000000)stop("CALL LIMIT",a);
}
/* Native 1x figure painter. The lifted routine sets the clip rectangle. */
void sco_figure_view(void){if(sco_scale!=1)stop("FIGURE SCALE",sco_scale);}
void sco_figure_pixels(uint32_t a,uint32_t colors,unsigned n){
 if(n>4)stop("FIGURE WIDTH",n);
 uint8_t *dst=hle_bounded_ptr(a,n);
 for(unsigned i=0;i<n;i++)dst[i]=(uint8_t)(colors>>(8*i));
}
recomp_func_t recomp_lookup(uint32_t va){
 unsigned l=0,r=recomp_dispatch_count;
 while(l<r){unsigned i=(l+r)/2;uint32_t x=recomp_dispatch_table[i].address;
 if(x==va)return recomp_dispatch_table[i].func;
 if(x<va)l=i+1;else r=i;}
 return NULL;
}
recomp_func_t recomp_lookup_manual(uint32_t va){return NULL;}
static const struct {uint32_t addr;const char *name;} imports[]={
#include "imports.inc"
};
#define ARG(i) MEM32(g_esp+4u*(i))
static struct {uint32_t base,size;} blocks[32768];
static unsigned findblock(uint32_t addr){
 if(addr)for(unsigned i=0;i<allocs;i++)if(blocks[i].base==addr)return i;
 return 32768;
}
static uint32_t allocate(uint32_t bytes,unsigned flags){
 if(allocs==32768||bytes>sizeof mem)goto exhausted;
 if(top<=0xa00000&&(top==0xa00000||bytes>0xa00000-top))top=0xc00000;
 if(top>=sizeof mem||bytes>sizeof mem-top)goto exhausted;
 uint32_t addr=top;top+=((bytes?bytes:1)+15)&~15u;
 pl_record(6,g_cur_func,addr,bytes);
 blocks[allocs].base=addr;blocks[allocs++].size=bytes;
 if(flags&8)memset(mem+addr,0,bytes);
 return addr;
exhausted:
 pl_event(PL_ERROR,"HEAP","request=%u top=%08x slots=%u caller=%08x",bytes,top,allocs,g_cur_func);
 return 0;
}
static char version_path[512], string_path[512], game_root[512], temp_root[512], config_root[512];
static int cd_ready(void){char p[600];snprintf(p,sizeof p,"%s/BMP/CATALOG.BMP",game_root);FILE *f=fopen(p,"rb");if(!f)return 0;fclose(f);return 1;}
static FILE *files[128];
static int map_path(uint32_t a,char *out,size_t cap){
 char in[512];size_t i=0;for(;i<sizeof in-1;i++){in[i]=MEM8(a+i);if(!in[i])break;}if(i==sizeof in-1)return 0;
 char *p=in; int cd=(p[0]|32)=='d'&&p[1]==':';if(p[0]&&p[1]==':'){if((p[0]|32)!='d'&&(p[0]|32)!='c')return 0;p+=2;}while(*p=='\\'||*p=='/')p++;
 if(!strncasecmp(p,"simcopter",9)&&(p[9]=='\\'||p[9]=='/'))p+=10;
 if(strstr(p,"..")||strchr(p,':'))return 0;
 for(char *q=p;*q;q++){if(*q=='\\')*q='/';else if(*q>='a'&&*q<='z')*q-=32;}
 const char *root=game_root; if(!cd && !strncmp(p,"TEMP",4) && (p[4]==0||p[4]=='/')){root=temp_root;p+=4;while(*p=='/')p++;} if(!cd && (!strcmp(p,"COPTER.CFG")||!strcmp(p,"INPUT.CFG")))root=config_root; int n=snprintf(out,cap,"%s/%s",root,p);return n>=0&&(size_t)n<cap;
}
static int drive_letter(uint32_t a){return a?(MEM8(a)|32):'c';}

static uint32_t load_string(uint32_t id,uint32_t dst,uint32_t cap){
 if(!cap)return 0;
 FILE *f=fopen(string_path,"rb");if(!f)stop("STRINGS DAT MISSING",id);
 unsigned char h[8];uint32_t result=0;
 if(fread(h,1,4,f)!=4||memcmp(h,"STR1",4)){fclose(f);stop("STRINGS DAT INVALID",id);}
 while(fread(h,1,8,f)==8){uint32_t key=h[0]|h[1]<<8|h[2]<<16|(uint32_t)h[3]<<24;
 uint32_t len=h[4]|h[5]<<8|h[6]<<16|(uint32_t)h[7]<<24;
 if(len>65535){fclose(f);stop("STRING LENGTH",id);}
 if(key==id){result=len<cap-1?len:cap-1;char *p=hle_bounded_ptr(dst,result+1);if(fread(p,1,result,f)!=result){fclose(f);stop("STRING READ",id);}p[result]=0;break;}
 if(fseek(f,len,SEEK_CUR))break;}
 fclose(f);return result;
}
static int window_slot(uint32_t h);
#include "ddraw_com.inc"
#include "gdi.inc"
#include "dsound.inc"
#include "mmio.inc"
#include "version.inc"
#include "wsprintf.inc"
#include "find.inc"
#include "profile.inc"
#include "smack.inc"
#include "smack_buffer.inc"
static struct {uint32_t handle,proc,style,exstyle,instance,parent,id,userdata,extra[16];int32_t x,y,w,h;int visible;} windows[16];
static uint32_t focus;
static int window_slot(uint32_t h){unsigned i=h-0x60050000u;return i<16&&windows[i].handle==h?(int)i:-1;}
static uint32_t window_callback(uint32_t proc,uint32_t h,uint32_t msg,uint32_t wp,uint32_t lp){
 recomp_func_t f=recomp_lookup(proc);if(!f)stop("WINDOW PROC UNSELECTED",proc);
 unsigned saved_api=api;uint32_t sp=g_esp,cur=g_cur_func,regs[]={g_ebx,g_esi,g_edi,g_ebp};
 g_esp-=20;MEM32(g_esp)=0;MEM32(g_esp+4)=h;MEM32(g_esp+8)=msg;MEM32(g_esp+12)=wp;MEM32(g_esp+16)=lp;
 f();if(g_esp!=sp)stop("WINDOW PROC STACK",proc);api=saved_api;g_cur_func=cur;g_ebx=regs[0];g_esi=regs[1];g_edi=regs[2];g_ebp=regs[3];return g_eax;
}
#ifdef PROBE_PS3
static void hardware_progress(void){
 static unsigned noted,previous;
 if(gdi_drawn<5||previous==ddframes)return;
 previous=ddframes;
 DD8 *s=gdi_surface(SCREEN_DC);
 if(!s||(s->w!=640&&s->w!=WORLD_W)||s->h!=480)return;
 last_progress=calls;
 if(noted)return;
 unsigned char seen[256]={0};unsigned colors=0;
 for(unsigned y=0;y<480;y+=2)for(unsigned x=0;x<640;x+=2){
  unsigned idx=s->pixels[y*s->pitch+x];
  if(!seen[idx]){seen[idx]=1;colors++;}
 }
 if(colors>64){
  noted=1;juliet_stage(8);pl_stage("MENU FRAME");scx_report("menu");
  pl_event(PL_INFO,"MENU","draws=%u indices=%u frame=%u calls=%u",gdi_drawn,colors,ddframes,calls);
 }
}
#endif
#include "timers.inc"
#include "messages.inc"
#ifdef HOST_TEST
#include "desktop.inc"
#endif
#include "loader.inc"
static void bridge(void){
 uint32_t a=ARG(1),b=ARG(2),c=ARG(3),v=0,n=0;
 const char *name=imports[api].name;
 static unsigned last_error;
 static struct {char name[256];uint32_t instance;unsigned char data[40];} classes[32];

 static struct {unsigned count; unsigned char entries[1024];} palettes[32];static uint32_t selected_palette=0x600300ff;
 uint32_t imp=imports[api].addr;
 if(imp>=0x62b93c&&imp<=0x62b97c&&a){
  if(imp==0x62b944||imp==0x62b954||imp==0x62b958||imp==0x62b970)select_buffer(a);
  else if(imp!=0x62b960&&imp!=0x62b964)select_movie(a);
 }
 int trace_import=import_count<256||(!(import_count&63u)&&imp!=0x62b8a0&&imp!=0x62b5c0);
 if(trace_import)pl_record(2,g_cur_func,imp,a);
 if(import_count<64)pl_event(PL_INFO,"CALL","%08x %s a=%08x b=%08x c=%08x",g_cur_func,name,a,b,c);
 switch(imports[api].addr){
 case 0x62b548:{
  char key[256];n=3;v=2;
  if(c)MEM32(c)=0;else v=87;
  pl_event(PL_INFO,"REG","open root=%08x key=%s status=%u",a,profile_guest(b,key,sizeof key)?key:"(null)",v);
  break;}
 case 0x62b544:n=6;v=6;pl_event(PL_INFO,"REG","query invalid handle=%08x",a);break;
 case 0x62b54c:n=1;v=(a>=0x80000000u&&a<=0x80000006u)?0:6;break;
 case 0x62b82c:n=5;
#ifdef HOST_TEST
 menu_poll();
#else
 hardware_progress();
#endif
 if(!a){last_error=87;break;}v=mq_peek(a,b,c,ARG(4),ARG(5));break;
 case 0x62b80c:n=4;if(a&&window_slot(a)<0){last_error=1400;break;}
  v=mq_post(a,b,c,ARG(4));if(!v)last_error=1816;break;
 case 0x62b81c:n=1;mq_quitting=1;mq_exit=a;break;
 case 0x62b824:n=1;if(a)v=mq_translate(a);break;
 case 0x62b834:n=1;if(a){hle_bounded_ptr(a,28);v=mq_send(MEM32(a),MEM32(a+4),MEM32(a+8),MEM32(a+12));}break;
 case 0x62b7fc:n=4;if(window_slot(a)<0){last_error=1400;break;}v=mq_send(a,b,c,ARG(4));break;
 case 0x62b800:n=1;if(a<256&&mq_state[a])v=0xffff8000u;break;
 case 0x62b838:n=1;mq_pump();if(a<256){v=(mq_held[a]?0xffff8000u:0)|mq_pressed[a];mq_pressed[a]=0;}break;
 case 0x62b614:{n=1;char lib[256];if(profile_guest(a,lib,sizeof lib)){pl_event(PL_INFO,"DSOUND","optional library %s unavailable",lib);}last_error=126;v=0;break;}
 case 0x62b948:n=2;v=(a&&a==sm.guest);break; /* ordinal 27 accepted, effect unimplemented */
 case 0x62b968:n=4;if(a&&a==sm.guest){sm.volume=(int32_t)c<0?0:c>32768?32768:c;sm.pan=ARG(4)>65535?65535:ARG(4);v=1;}break;
 case 0x62b880:case 0x62b884:case 0x62b888:case 0x62b88c:case 0x62b890:case 0x62b894:case 0x62b898:case 0x62b89c:case 0x62b8b4:
  n=imp==0x62b898?4:imp==0x62b89c?2:3;v=mm_call(imp,a,b,c,n==4?ARG(4):0);break;
 case 0x62b960:n=6;v=movie_open_buffer(c,ARG(4));break;
 case 0x62b954:n=1;if(a&&a==moviebuf.handle){moviebuf.handle=0;sm.dst=0;}break;
 case 0x62b944:n=3;if(a&&a==moviebuf.handle&&b){movie_palette(b);v=1;}break;
 case 0x62b958:n=1;if(a&&a==moviebuf.handle){v=moviebuf.changed;moviebuf.changed=0;}break;
 case 0x62b974:n=2;v=movie_rect(a);break;
 case 0x62b970:n=8;v=movie_blit(a,c,ARG(4),ARG(5),ARG(6),ARG(7),ARG(8));break;
 case 0x62b940:{ /* SmackSoundUseDirectSound@4: retain logical audio binding; no decoder yet. */
 n=1;static uint32_t smack_sound;smack_sound=a;pl_event(PL_INFO,"SMACK","DirectSound binding=%08x (logical only)",smack_sound);v=(a==DS_OBJ && sound_refs!=0);break;}
 case 0x62b964:n=3;v=sm_open(a);break;
 case 0x62b978:n=1;if(a==sm.guest&&a)sm_frame();break;
 case 0x62b96c:n=1;if(a==sm.guest&&a&&sm.decoded){sm.decoded=0;MEM32(a+0x374)=sm.m.index;}break;
 case 0x62b95c:n=7;if(a==sm.guest&&a){if(ARG(7)!=0)stop("SMACK BUFFER FLAGS",ARG(7));sm.x=b;sm.y=c;sm.pitch=ARG(4);sm.height=ARG(5);sm.dst=ARG(6);sm_copy();}break;
 case 0x62b93c:n=1;if(a==sm.guest&&a){
#ifndef HOST_TEST
 if(usec()-sm.start<(uint64_t)sm.m.index*1000000*sm.m.den/sm.m.num)SDL_Delay(1);else SDL_Delay(0);
#else
 if(getenv("SC_FAST_MOVIES"))break;
 struct timespec delay={0,1000000};nanosleep(&delay,NULL);
#endif
 v=usec()-sm.start<(uint64_t)sm.m.index*1000000*sm.m.den/sm.m.num;}break;
 case 0x62b950:n=1;if(a==sm.guest&&a)sm_close();break;
 case 0x62b560:n=3;v=sound_create(a,b,c);break;
 case 0x62b55c:{n=2;recomp_func_t f=recomp_lookup(a);if(!f)stop("DSOUND CALLBACK UNSELECTED",a);
 uint32_t sp=g_esp,cur=g_cur_func,regs[]={g_ebx,g_esi,g_edi,g_ebp};unsigned saved_api=api;
 const char desc[]="Primary Sound Driver",mod[]="";uint32_t text=allocate(sizeof desc+sizeof mod,0);if(!text){v=0x8007000eu;break;}memcpy(hle_bounded_ptr(text,sizeof desc+sizeof mod),desc,sizeof desc);MEM8(text+sizeof desc)=0;
 g_esp-=20;MEM32(g_esp)=0;MEM32(g_esp+4)=0;MEM32(g_esp+8)=text;MEM32(g_esp+12)=text+sizeof desc;MEM32(g_esp+16)=b;f();if(g_esp!=sp)stop("DSOUND CALLBACK STACK",a);api=saved_api;g_cur_func=cur;g_ebx=regs[0];g_esi=regs[1];g_edi=regs[2];g_ebp=regs[3];v=0;break;}
 case 0x62b7b4:{
  n=1;int slot=window_slot(a);static unsigned destroying;
  if(slot<0||(destroying&(1u<<slot))){last_error=1400;break;}
  destroying|=1u<<slot;
  mq_send(a,2,0,0);mq_send(a,0x82,0,0);
  if(focus==a)focus=0;
  memset(&windows[slot],0,sizeof windows[slot]);
  destroying&=~(1u<<slot);v=1;pl_event(PL_INFO,"WINDOW","DestroyWindow completed %08x",a);break;}
 case 0x62b7c8:{n=12;char key[256];unsigned k,i;if(b<=0xffff){k=b-0xc100u;}else{if(!profile_guest(b,key,sizeof key))break;for(k=0;k<32;k++)if(classes[k].name[0]&&!strcasecmp(classes[k].name,key))break;}if(k>=32||!classes[k].name[0]){last_error=1407;break;}for(i=0;i<16&&windows[i].handle;i++);if(i==16){last_error=8;break;}uint32_t h=0x60050000u+i;memset(&windows[i],0,sizeof windows[i]);windows[i].handle=h;windows[i].style=ARG(4);windows[i].exstyle=a;windows[i].x=ARG(5);windows[i].y=ARG(6);windows[i].w=ARG(7);windows[i].h=ARG(8);windows[i].parent=ARG(9);windows[i].id=ARG(10);windows[i].instance=ARG(11);windows[i].proc=(uint32_t)classes[k].data[4]|(uint32_t)classes[k].data[5]<<8|(uint32_t)classes[k].data[6]<<16|(uint32_t)classes[k].data[7]<<24;
 uint32_t cs=g_esp-48;for(unsigned j=0;j<12;j++)MEM32(cs+4*j)=0;MEM32(cs)=ARG(12);MEM32(cs+4)=ARG(11);MEM32(cs+8)=ARG(10);MEM32(cs+12)=ARG(9);MEM32(cs+16)=ARG(8);MEM32(cs+20)=ARG(7);MEM32(cs+24)=ARG(6);MEM32(cs+28)=ARG(5);MEM32(cs+32)=ARG(4);MEM32(cs+36)=c;MEM32(cs+40)=b;MEM32(cs+44)=a;
 pl_event(PL_INFO,"WINDOW","create hwnd=%08x proc=%08x size=%dx%d",h,windows[i].proc,windows[i].w,windows[i].h);g_esp=cs;
 uint32_t ok=window_callback(windows[i].proc,h,0x81,0,cs);if(ok)ok=window_callback(windows[i].proc,h,1,0,cs)!=~0u;g_esp=cs+48;if(ok){v=h;pl_event(PL_INFO,"WINDOW","creation callbacks completed hwnd=%08x",h);}else windows[i].handle=0;break;}
 case 0x62b804:n=4;v=b==0x81;break;
 case 0x62b7c4:case 0x62b808:{int i=window_slot(a);int32_t idx=(int32_t)b;uint32_t *p=NULL;n=imports[api].addr==0x62b7c4?3:2;if(i<0){last_error=1400;break;}if(idx==-4)p=&windows[i].proc;else if(idx==-21)p=&windows[i].userdata;else if(idx==-16)p=&windows[i].style;else if(idx==-20)p=&windows[i].exstyle;else if(idx>=0&&idx<64&&!(idx&3))p=&windows[i].extra[idx/4];if(p){v=*p;if(n==3)*p=c;}else last_error=1413;break;}
 case 0x62b7d8:{n=2;int i=window_slot(a);if(i>=0){v=windows[i].visible;windows[i].visible=b!=0;}break;}
 case 0x62b7f8:n=1;if(!a||window_slot(a)>=0){v=focus;focus=a;}break;
 case 0x62b7b0:v=focus;break;
 case 0x62b7bc:{n=2;int i=window_slot(a);if(i>=0&&b){hle_bounded_ptr(b,8);MEM32(b)=MEM32(b)+(uint32_t)windows[i].x;MEM32(b+4)=MEM32(b+4)+(uint32_t)windows[i].y;v=1;}else last_error=1400;break;}
 case 0x62b7c0:case 0x62b848:{n=2;int i=window_slot(a);if(i>=0&&b){int screen=imports[api].addr==0x62b848;uint32_t x=screen?windows[i].x:0,y=screen?windows[i].y:0;MEM32(b)=x;MEM32(b+4)=y;MEM32(b+8)=x+windows[i].w;MEM32(b+12)=y+windows[i].h;v=1;}break;}
 case 0x62b5d0: n=4;v=profile_int(a,b,c,ARG(4));break;
 case 0x62b5d4: n=6;v=profile_string(a,b,c,ARG(4),ARG(5),ARG(6));break;
 case 0x62b798:{n=1;static char messages[64][256];static unsigned count;char key[256];if(!profile_guest(a,key,sizeof key)||!key[0])break;unsigned i;for(i=0;i<count;i++)if(!strcmp(messages[i],key))break;if(i==count){if(count==64)break;strcpy(messages[count++],key);}v=0xc000+i;break;}
 case 0x62b810:{n=3;char key[256];if(profile_guest(b,key,sizeof key))for(unsigned i=0;i<32;i++)if(classes[i].name[0]&&!strcmp(key,classes[i].name)&&(a==0||a==classes[i].instance)){memcpy(hle_bounded_ptr(c,40),classes[i].data,40);v=1;break;}if(!v)last_error=1411;break;}
 case 0x62b7cc:{n=1;char key[256];if(!a||!profile_guest(MEM32(a+36),key,sizeof key)||!key[0])break;unsigned i;for(i=0;i<32;i++)if(classes[i].name[0]&&!strcmp(key,classes[i].name)){last_error=1410;break;}if(i<32)break;for(i=0;i<32;i++)if(!classes[i].name[0]){strcpy(classes[i].name,key);classes[i].instance=MEM32(a+16);memcpy(classes[i].data,hle_bounded_ptr(a,40),40);v=0xc100+i;break;}break;}
 case 0x62b56c:n=1;if(a<=19)v=0x60040000+a;break;
 case 0x62b7d4:n=2;v=0;break; /* icon resource not rendered */
 case 0x62b854:n=4;if(a){hle_bounded_ptr(a,16);v=1;}break; /* borderless virtual window */
 case 0x62b870: v=0;break; /* no legacy joystick exposed yet; keyboard fallback */
 case 0x62b5dc:n=2;v=find_first(a,b,&last_error);break;
 case 0x62b5d8:{n=2;int i=find_slot(a);if(i<0)last_error=6;else v=find_next(i,b,&last_error);break;}
 case 0x62b650:{n=1;int i=find_slot(a);if(i<0)last_error=6;else{closedir(searches[i].dir);searches[i].dir=NULL;last_error=0;v=1;}break;}
 case 0x62b794:v=(uint32_t)ws_format(a,b);n=0;break; /* cdecl: pop return address only */
 case 0x62b85c:n=2;if(b)MEM32(b)=0;v=version_size(a);last_error=v?0:1812;break;
 case 0x62b860:n=4;v=version_copy(a,c,ARG(4));last_error=v?0:122;break;
 case 0x62b864:n=4;v=version_query(a,b,c,ARG(4));last_error=v?0:1813;break;
 case 0x62b5f4:v=0x0409;break; /* US English locale */
 case 0x62b5cc:{n=2;const char t[]="C:\\TEMP\\";v=sizeof t;if(a>=sizeof t){memcpy(hle_bounded_ptr(b,sizeof t),t,sizeof t);v--;}break;}
 case 0x62b604:{n=4;char p[1024],prefix[4]={0};last_error=3;if(!map_path(a,p,sizeof p)||strncmp(p,temp_root,strlen(temp_root))|| (p[strlen(temp_root)] && p[strlen(temp_root)]!='/'))break;for(unsigned i=0;i<3;i++){unsigned ch=MEM8(b+i);if(!ch)break;prefix[i]=(ch>='a'&&ch<='z')?ch-32:ch;if(!((prefix[i]>='A'&&prefix[i]<='Z')||(prefix[i]>='0'&&prefix[i]<='9')))prefix[i]='T';}static unsigned seq=1;for(unsigned i=0;i<65535;i++){unsigned id=c?(c&65535):((seq++%65535)+1);char leaf[32],guest[260],host[1024];snprintf(leaf,sizeof leaf,"%s%04X.TMP",prefix,id);snprintf(guest,sizeof guest,"C:\\TEMP\\%s",leaf);snprintf(host,sizeof host,"%s/%s",temp_root,leaf);if(!c){int fd=open(host,O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0){if(errno==EEXIST)continue;last_error=5;break;}close(fd);}memcpy(hle_bounded_ptr(ARG(4),strlen(guest)+1),guest,strlen(guest)+1);v=id;last_error=0;break;}break;}
 case 0x62b600:{n=3;v=~0u;last_error=2;char guest[128],p[1024];if(!b){last_error=87;break;}memset(hle_bounded_ptr(b,136),0,136);MEM8(b)=136;MEM8(b+1)=1;
 if(!a||!profile_guest(a,guest,sizeof guest)||!map_path(a,p,sizeof p)){last_error=3;MEM16(b+2)=last_error;break;}
 memcpy(hle_bounded_ptr(b+8,strlen(guest)+1),guest,strlen(guest)+1);
 if(c!=0&&c!=0x4000){stop("OPENFILE MODE",c);}
 FILE *f=fopen(p,"rb");pl_file(p,"OpenFile",f?0:2,0);if(f){if(c==0x4000){fclose(f);v=1;last_error=0;}else{for(unsigned i=0;i<128;i++)if(!files[i]){files[i]=f;v=0x61000000u+i;last_error=0;break;}if(v==~0u){fclose(f);last_error=4;}}}MEM16(b+2)=last_error;break;}
 case 0x62b620:n=1;v=~0u;if(a-0x61000000u<128&&files[a-0x61000000u]){v=fclose(files[a-0x61000000u])?~0u:0;files[a-0x61000000u]=NULL;}break;
 case 0x62b5c8:{n=7;char p[1024];v=~0u;last_error=2;if(map_path(a,p,sizeof p)){int writable=!strncmp(p,temp_root,strlen(temp_root))&&p[strlen(temp_root)]=='/';writable |= !strncmp(p,config_root,strlen(config_root)) && (!strcmp(p+strlen(config_root),"/COPTER.CFG")||!strcmp(p+strlen(config_root),"/INPUT.CFG"));unsigned mode=ARG(5);int flags=(b&0x40000000u)?((b&0x80000000u)?O_RDWR:O_WRONLY):O_RDONLY;if(!writable&&((b&0x40000000u)||mode!=3)){last_error=5;break;}switch(mode){case 1:flags|=O_CREAT|O_EXCL;break;case 2:flags|=O_CREAT|O_TRUNC;break;case 3:break;case 4:flags|=O_CREAT;break;case 5:flags|=O_TRUNC;break;default:last_error=87;break;}if(last_error==87)break;int fd=open(p,flags,0600);FILE *f=fd<0?NULL:fdopen(fd,(flags&O_RDWR)?"r+b":(flags&O_WRONLY)?"wb":"rb");if(fd>=0&&!f)close(fd);pl_file(p,"open",f?0:2,0);if(f){for(unsigned i=0;i<128;i++)if(!files[i]){files[i]=f;v=0x61000000+i;last_error=0;break;}if(v==~0u)fclose(f);}}break;}
 case 0x62b758:n=5;if(ARG(5))stop("overlapped write",a);if(ARG(4))MEM32(ARG(4))=0;if(a-0x61000000u<128&&files[a-0x61000000u]){size_t got=fwrite(hle_bounded_ptr(b,c),1,c,files[a-0x61000000u]);if(ARG(4))MEM32(ARG(4))=got;v=got==c;}break;
 case 0x62b66c:case 0x62b64c:{n=imports[api].addr==0x62b66c?1:2;char p[1024];last_error=5;if(map_path(a,p,sizeof p)&&!strncmp(p,temp_root,strlen(temp_root))&&p[strlen(temp_root)]=='/'){v=!(n==1?unlink(p):mkdir(p,0700));last_error=v?0:5;}break;}
 case 0x62b5c4:n=1;if(a-0x61000000u<128&&files[a-0x61000000u]){v=!fclose(files[a-0x61000000u]);files[a-0x61000000u]=NULL;}break;
 case 0x62b610:n=2;v=~0u;if(a-0x61000000u<128&&files[a-0x61000000u]){FILE *f=files[a-0x61000000u];long pos=ftell(f);if(pos>=0&&!fseek(f,0,SEEK_END)){long len=ftell(f);fseek(f,pos,SEEK_SET);if(len>=0){v=(uint32_t)len;if(b)MEM32(b)=0;}}}break;
 case 0x62b754:n=5;if(ARG(5))stop("overlapped read",a);if(ARG(4))MEM32(ARG(4))=0;if(a-0x61000000u<128&&files[a-0x61000000u]){FILE *f=files[a-0x61000000u];size_t got=fread(hle_bounded_ptr(b,c),1,c,f);if(ARG(4))MEM32(ARG(4))=got;v=!ferror(f);}break;
 case 0x62b750:n=4;v=~0u;if(c)stop("64-bit seek",a);if(a-0x61000000u<128&&files[a-0x61000000u]&&ARG(4)<=2){FILE *f=files[a-0x61000000u];if(!fseek(f,(int32_t)b,ARG(4)))v=ftell(f);}break;
 case 0x62b554:n=3;v=(!a&&!c)?ddcreate(b):DDINVAL;break;
 case 0x62b5e0:{n=5;
 if(drive_letter(a)=='d'){if(cd_ready()){MEM32(b)=4;MEM32(c)=512;MEM32(ARG(4))=0;MEM32(ARG(5))=300000;v=1;}break;}
uint64_t unit=0,freeblocks=0,total=0;
#ifdef HOST_TEST
 struct statvfs st;if(!statvfs(".",&st)){unit=st.f_frsize;freeblocks=st.f_bavail;total=st.f_blocks;}
#else
 uint64_t bytes=0,avail=0;if(!disk_space(&bytes,&avail)){unit=4096;freeblocks=avail/unit;total=bytes/unit;}
#endif
 if(unit>=512&&unit%512==0){MEM32(b)=unit/512;MEM32(c)=512;uint64_t limit=0x7fffffffu/unit;MEM32(ARG(4))=freeblocks>limit?limit:freeblocks;MEM32(ARG(5))=total>limit?limit:total;v=1;}break;}
 case 0x62b5e8:{n=2;static const char drives[]="C:\\\0D:\\\0";if(a<sizeof drives)v=sizeof drives;else{memcpy(hle_bounded_ptr(b,sizeof drives),drives,sizeof drives);v=sizeof drives-1;}break;}
 case 0x62b5f8:n=1;v=a?(MEM8(a)=='D'||MEM8(a)=='d'?5:MEM8(a)=='C'||MEM8(a)=='c'?3:1):3;break;
 case 0x62b828:{n=4;char msg[256],title[128];unsigned i=0;for(;b&&i<sizeof msg-1;i++){msg[i]=MEM8(b+i);if(!msg[i])break;}msg[i]=0;i=0;for(;c&&i<sizeof title-1;i++){title[i]=MEM8(c+i);if(!title[i])break;}title[i]=0;pl_event(PL_ERROR,"DIALOG","%s: %s flags=%08x",title,msg,ARG(4));stop("GAME DIALOG",g_cur_func);break;}
 case 0x62b7ac:n=4;v=load_string(b,c,ARG(4));break;
 case 0x62b7a8: n=1; if(!a||window_slot(a)>=0)v=0x60020001;break;
 case 0x62b7a4: n=2;v=(!a||window_slot(a)>=0)&&b==0x60020001;break;
 case 0x62b570: n=2;if(a!=0x60020001)stop("GetDeviceCaps invalid DC",a);switch(b){case 12:v=32;break;case 14:v=1;break;case 8:v=640;break;case 10:v=480;break;default:stop("GetDeviceCaps unsupported index",b);}break;
 /* Report the bounded guest arena, not host physical RAM. */
 case 0x62b5ec:{n=1;hle_bounded_ptr(a,32);uint32_t total=sizeof mem-0x900000u,avail=sizeof mem-top-(top<=0xa00000?0x200000:0);
 MEM32(a)=32;MEM32(a+4)=100u-(uint32_t)((uint64_t)avail*100u/total);
 MEM32(a+8)=total;MEM32(a+12)=avail;MEM32(a+16)=total;MEM32(a+20)=avail;MEM32(a+24)=total;MEM32(a+28)=avail;break;}
 case 0x62b7a0: n=1;switch(a){case 0:v=640;break;case 1:v=480;break;default:stop("GetSystemMetrics unsupported index",a);}break;

 case 0x62b698:case 0x62b69c:{n=1;unsigned i=findblock(a);if(i==32768)last_error=6;v=imp==0x62b698?(i==32768?0x8000:0):(i==32768?0:blocks[i].size);break;}
 /* GlobalAlloc here supports fixed blocks only. */
 case 0x62b6a0:pl_event(PL_INFO,"EXIT","ExitProcess code=%u",a);stop(a?"GAME EXIT ERROR":"USER EXIT",a);break;
 case 0x62b608:case 0x62b6cc:n=1;if(findblock(a)==32768)last_error=6;else {last_error=0;v=imp==0x62b608?a:1;}break;
 case 0x62b768:case 0x62b6b4:n=2;if(a&2)stop("MOVABLE ALLOC",a);v=allocate(b,(a&64)?8:0);break;
 case 0x62b720:case 0x62b6a4:{n=1;unsigned i=findblock(a);if(i<32768)blocks[i].base=0;else v=a;break;}
 case 0x62b5a4:n=2;v=select_font(gdi_dc(a),b);break;
 case 0x62b57c:n=2;v=text_metrics(gdi_dc(a),b);break;
 case 0x62b59c:{n=2;GdiDC *p=gdi_dc(a);v=~0u;if(p){v=p->color;p->color=b;}break;}
 case 0x62b5a0:{n=2;GdiDC *p=gdi_dc(a);if(p&&(b==1||b==2)){v=p->mode;p->mode=b;}break;}
 case 0x62b814:n=5;v=gdi_draw(a,b,c,ARG(4),ARG(5));break;
 case 0x62b5b4:n=14;for(unsigned i=0;i<128;i++)if(!fonts[i].live){for(unsigned j=0;j<14;j++)fonts[i].param[j]=ARG(j+1);fonts[i].live=1;v=0x60010000+i;break;}break;
 case 0x62b588:n=4;v=system_palette(a,b,c,ARG(4));break;
 case 0x62b568:n=1;v=a-0x60030000u<32&&palettes[a-0x60030000u].count;break;
 case 0x62b5b8:{n=4;unsigned j=a-0x60030000u;if(j<32&&b<palettes[j].count&&c<=palettes[j].count-b&&ARG(4)){memcpy(palettes[j].entries+4*b,hle_bounded_ptr(ARG(4),4*c),4*c);v=1;}break;}
 case 0x62b580:{n=1;unsigned count=MEM16(a+2);if(MEM16(a)!=0x300||!count||count>256)break;for(unsigned i=0;i<32;i++)if(!palettes[i].count){memcpy(palettes[i].entries,hle_bounded_ptr(a+4,count*4),count*4);palettes[i].count=count;v=0x60030000+i;break;}break;}
 case 0x62b584:n=3;if(a==0x60020001&&(b==0x600300ff||(b-0x60030000u<32&&palettes[b-0x60030000u].count))){v=selected_palette;selected_palette=b;}break;
 case 0x62b578:n=1;if(a==0x60020001&&selected_palette-0x60030000u<32)v=palettes[selected_palette-0x60030000u].count;break;
 case 0x62b574:n=1;if(a-0x60030000u<32&&a!=selected_palette){v=!!palettes[a-0x60030000u].count;palettes[a-0x60030000u].count=0;break;}if(a-0x60010000u<128&&!font_selected(a)){v=fonts[a-0x60010000u].live;fonts[a-0x60010000u].live=0;}break;
 case 0x62b788:n=3;v=8;break; /* no ACM driver */
 case 0x62b704:{static uint32_t filter;n=1;v=filter;filter=a;break;}
 case 0x62b6ac:v=last_error;break;
 case 0x62b6a8:n=1;last_error=a;break;
 case 0x62b684:case 0x62b6b0:{
 n=1;time_t now=time(NULL);struct tm t;if(!gmtime_r(&now,&t))stop("CLOCK",a);
 MEM16(a)=1900+t.tm_year;MEM16(a+2)=1+t.tm_mon;MEM16(a+4)=t.tm_wday;
 MEM16(a+6)=t.tm_mday;MEM16(a+8)=t.tm_hour;MEM16(a+10)=t.tm_min;MEM16(a+12)=t.tm_sec;MEM16(a+14)=0;break;}
 case 0x62b5fc:case 0x62b71c:{
 n=1;uint64_t value=imports[api].addr==0x62b5fc?1000000:usec();
 MEM32(a)=value;MEM32(a+4)=value>>32;v=1;break;}
 case 0x62b8a4:n=1;v=97;if(a>=1&&a<=16&&timers[a-1].proc){timers[a-1].proc=0;v=0;}break;
 case 0x62b8a8:n=5;v=0;if(a&&c&&!(ARG(5)&0x30))for(unsigned i=0;i<16;i++)if(!timers[i].proc){timers[i].proc=c;timers[i].user=ARG(4);timers[i].repeat=ARG(5)&1;timers[i].period=1000ull*a;timers[i].due=usec()+timers[i].period;v=i+1;break;}break;
 case 0x62b8ac:case 0x62b8b0:{static unsigned periods[1001];n=1;v=97;if(a>=1&&a<=1000){if(imports[api].addr==0x62b8ac){if(periods[a]!=~0u){periods[a]++;v=0;}}else if(periods[a]){periods[a]--;v=0;}}break;}
 case 0x62b5c0:case 0x62b8a0:v=usec()/1000;
#ifdef PROBE_PS3
 if(g_cur_func==0x449cd0){static uint32_t prev_tick;if(v==prev_tick)usleep(300);prev_tick=v;}
#endif
 break;
 case 0x62b694:n=1;memset(hle_bounded_ptr(a,172),0,172);MEM16(a+4)=85;MEM16(a+6)=84;MEM16(a+8)=67;break;
 case 0x62b6c4:n=1;v=a?0:0x400000;break;
 case 0x62b6f4:v=0;break; /* Win9x ANSI path */
 case 0x62b6e8:v=0x22000;strcpy((char*)mem+v,"TEMP=C:\\TEMP");break;
 case 0x62b6e4:n=1;v=a==0x22000;break;
 case 0x62b748:n=3;if(!a&&c>=14){strcpy(hle_bounded_ptr(b,14),"SIMCOPTER.EXE");v=13;}break;
 case 0x62b760:case 0x62b65c:case 0x62b664:{
 unsigned i=findblock(c);n=3;
 if(imports[api].addr==0x62b65c){v=i<32768?blocks[i].size:~0u;break;}
 if(imports[api].addr==0x62b664){
 n=4;if(i<32768&&a==0x680000){
 unsigned size=ARG(4),old=blocks[i].size;
 if(size<=old){blocks[i].size=size;v=c;}
 else if(!(b&16)&&(v=allocate(size,b))){memcpy(mem+v,mem+c,old);blocks[i].base=0;}}
 }else if(i<32768&&a==0x680000){blocks[i].base=0;v=1;}
 break;}
 case 0x62b634:n=1;MEM32(a+4)++;MEM32(a+8)++;MEM32(a+12)=1;break;
 case 0x62b644:n=1;if(!MEM32(a+8))stop("LOCK UNDERFLOW",a);
 MEM32(a+4)--;if(!--MEM32(a+8))MEM32(a+12)=0;break;
 case 0x62b734:n=1;v=a<ntls?tls[a]:0;break;
 case 0x62b728:v=1252;break;
 case 0x62b6c0:v=437;break;
 case 0x62b72c:n=2;memset(hle_bounded_ptr(b,20),0,20);MEM32(b)=1;MEM8(b+4)=63;v=1;break;
 case 0x62b660:v=0x21000;strcpy((char*)mem+v,"SIMCOPTER.EXE");break;
 case 0x62b6c8:v=0x80000a04;break; /* Win98 version */
 case 0x62b6f8:n=3;v=0x680000;break;
 case 0x62b6bc:n=3;v=a==0x680000&&(!c||findblock(c)<32768);break;
 case 0x62b764:n=2;v=sizeof mem-(top<=0xa00000?0xc00000:top);break; /* largest available arena */
 case 0x62b638:n=1;memset(hle_bounded_ptr(a,24),0,24);break;
 case 0x62b63c:n=1;memset(hle_bounded_ptr(a,24),0,24);MEM32(a+4)=~0u;break;
 case 0x62b738:v=ntls<64?ntls++:~0u;break;
 case 0x62b674:n=2;if(a<ntls){tls[a]=b;v=1;}break;
 /* Logical priority only; no native scheduler change. */
 case 0x62b61c:case 0x62b630:{static int32_t priority;n=imports[api].addr==0x62b630?2:1;if(a!=0xfffffffeu){last_error=6;v=n==1?0x7fffffffu:0;break;}if(n==1){v=priority;break;}if((int32_t)b < -15 || (int32_t)b > 15){last_error=87;break;}priority=(int32_t)b;v=1;break;}
 case 0x62b62c:v=0xfffffffeu;break; /* current-thread pseudo handle */
 case 0x62b628:v=loading?2:1;break;
 case 0x62b678:n=6;if(c!=0x4dbe20||ARG(5)!=4||loader_ctx||!ARG(4)||MEM32(ARG(4)+0x48)!=0x4112f0)stop("UNSUPPORTED THREAD",c);loader_ctx=ARG(4);if(ARG(6))MEM32(ARG(6))=2;v=LOADER_HANDLE;break;
 case 0x62b688:n=1;if(a!=LOADER_HANDLE||!loader_ctx||loading)stop("UNSUPPORTED RESUME",a);run_loader();v=1;break;
 case 0x62b6b8:n=3;
 if(a==0x680000)v=allocate(c,b);
 break;
 case 0x62b670:n=1;memset(hle_bounded_ptr(a,68),0,68);MEM32(a)=68;break;
 case 0x62b740:n=1;v=0xffffffff;break; /* no console handles */
 case 0x62b744:n=1;v=(a-0x61000000u<128&&files[a-0x61000000u])?1:0;break;
 case 0x62b74c:n=1;v=a;break;
 default:pl_missing(name,g_cur_func);stop(name,imports[api].addr);
 }
 if(trace_import)pl_record(3,g_cur_func,imp,v);
 g_eax=v;g_esp+=4*(1+n);import_count++;
#ifndef SC_FULL_TRACE
 if(trace_import&&((import_count-1)&4095u)==0)
#endif
   pl_api(name,g_cur_func,v);
}
recomp_func_t recomp_lookup_import(uint32_t va){
 if(va>=0x60000000u)pl_record(5,g_cur_func,va,g_esp);
 if(va>=SB_CALL&&va<SB_CALL+21){buffer_slot=va-SB_CALL;return buffer_com;}
 if(va>=DS_CALL&&va<DS_CALL+11){sound_slot=va-DS_CALL;return sound_com;}
 if(va>=DDCALL&&va<DDCALL+0x400){ddkind=(va-DDCALL)/256;ddslot=(va-DDCALL)%256;return ddcom;}
 /* Classics IAT. Slot zero means unresolved, including padding holes. */
 static uint16_t slots[320];
 static int indexed;
 if(!indexed){
  for(unsigned i=0;i<sizeof imports/sizeof *imports;i++){
   uint32_t off=imports[i].addr-0x62b500u;
   if((off&3)||off/4>=320||slots[off/4])stop("IMPORT TABLE",imports[i].addr);
   slots[off/4]=i+1;
  }
  indexed=1;
 }
 uint32_t off=va-0x62b500u;
 if(!(off&3)&&off/4<320&&slots[off/4]){api=slots[off/4]-1;return bridge;}
 pl_event(PL_WARN,"IAT","CreateFile=%08x GetLastError=%08x GetFileType=%08x",MEM32(0x62b5c8),MEM32(0x62b6ac),MEM32(0x62b744));stop("UNKNOWN CALL",va);return NULL;
}
int check_calls(int *result){
 const uint32_t base=0x101, sp=0x601;
 calls=0;memset(mem,0,sizeof mem);
 pl_stage("generated unaligned read");
 g_ecx=base;g_esp=sp;memcpy(mem+base+8,"\x78\x56\x34\x12",4);
 sub_004011A0();
 result[0]=g_eax==0x12345678u&&g_esp==sp+4&&g_cur_func==0x4011a0u;
 pl_event(result[0]?PL_INFO:PL_ERROR,"READ","eax=%08x esp=%08x",g_eax,g_esp);
 pl_stage("generated stack argument and write");
 g_ecx=base;g_esp=sp;memcpy(mem+sp+4,"\xef\xcd\xab\x89",4);
 sub_004011B0();
 result[1]=!memcmp(mem+base+20,"\xef\xcd\xab\x89",4)&&g_esp==sp+8&&g_eax==0x89abcdefu&&g_cur_func==0x4011b0u;
 pl_event(result[1]?PL_INFO:PL_ERROR,"WRITE","eax=%08x esp=%08x",g_eax,g_esp);
 pl_stage("generated integer carry");
 g_ecx=base;g_esp=sp;memcpy(mem+base+4,"\xff\xff\x00\x00",4);
 sub_00403470();
 result[2]=!memcmp(mem+base+4,"\x00\x00\x01\x00",4)&&g_esp==sp+4&&g_eax==65536u&&g_cur_func==0x403470u&&calls==3;
 pl_event(result[2]?PL_INFO:PL_ERROR,"INCREMENT","eax=%08x esp=%08x calls=%u",g_eax,g_esp,calls);
 pl_flush(); return result[0]+result[1]+result[2];
}
int boot(const char *path){
 scx_begin();
 geom_profile_on();
 if(setjmp(unwind))return winmain&&import_count>=8&&allocs&&MEM32(0x50fa08)==0x8000&&MEM32(0x629254)==0x680000;
 const char *slash=strrchr(path,'/');size_t prefix=slash?(size_t)(slash-path+1):0;
 if(prefix+12>sizeof string_path)stop("RESOURCE PATH",0);
 sc_in_world=0;
 sc_wide=1;
 pl_event(PL_INFO,"VIDEO","game width=%d height=480",sc_wide?848:640);
 memcpy(version_path,path,prefix);strcpy(version_path+prefix,"VERSION.DAT");
 memcpy(string_path,path,prefix);strcpy(string_path+prefix,"STRINGS.DAT");
 if(prefix+20>=sizeof game_root)stop("GAME ROOT PATH",0);memcpy(game_root,path,prefix);strcpy(game_root+prefix,"game/SIMCOPTER");
 
#ifdef HOST_TEST
 memcpy(config_root,path,prefix);strcpy(config_root+prefix,"CONFIG");
#else
 strcpy(config_root,"/dev_hdd0/game/SCPJ00410/USRDIR/CONFIG");
#endif
 pl_event(PL_INFO,"CONFIG","root=%s",config_root);
 if(mkdir(config_root,0700)&&errno!=EEXIST)stop("CONFIG DIRECTORY",errno);
 struct stat st;
 if(stat(config_root,&st)||!S_ISDIR(st.st_mode))stop("CONFIG PATH",0);
 
#ifdef HOST_TEST
 memcpy(temp_root,path,prefix);strcpy(temp_root+prefix,"TEMP");
#else
 strcpy(temp_root,"/dev_hdd0/game/SCPJ00410/USRDIR/TEMP");
#endif
 if(mkdir(temp_root,0700)&&errno!=EEXIST)stop("TEMP DIRECTORY",errno);
 if(stat(temp_root,&st)||!S_ISDIR(st.st_mode))stop("TEMP PATH",0);
 g_mem_base=(ptrdiff_t)(uintptr_t)mem;
 pl_stage("Validate function table");
 for(unsigned i=0;i<recomp_dispatch_count;i++){
 const recomp_dispatch_entry_t *t=&recomp_dispatch_table[i];
 if(!t->func||recomp_lookup(t->address)!=t->func)stop("TABLE ERROR",t->address);}
 int r[3];if(check_calls(r)!=3)stop("CPU TEST",0);
 memset(mem,0,sizeof mem);calls=0;
 pl_stage("Map Classics initialized data");
 FILE *f=fopen(path,"rb");if(!f)stop("INIT DAT MISSING",0);
 size_t n=fread(mem+0x401000,1,0x22c000,f);int extra=fgetc(f);fclose(f);
 pl_file(path,"load",0,n);uint32_t h=2166136261u;
 for(size_t i=0;i<n;i++)h=(h^mem[0x401000+i])*16777619u;
 if(n!=0x22c000||h!=DATA_HASH||extra!=EOF)stop("INIT DAT INVALID",h);
 g_eax=g_ebx=g_ecx=g_edx=g_ebp=g_esi=g_edi=g_cur_func=0;g_esp=0xbffff0;
 MEM32(g_fs_base)=~0u;MEM32(g_fs_base+4)=0xc00000;MEM32(g_fs_base+8)=0xa00000;
 juliet_stage(6);pl_stage("Classics CRT entry 004DCF20");pl_flush();
 recomp_func_t start=recomp_lookup(0x4dcf20);if(!start)stop("ENTRY MISSING",0);
 start();stop("ENTRY RETURNED",g_eax);return 0;
}
#ifdef HOST_TEST
static uint32_t invoke(uint32_t va,unsigned n,const uint32_t *args){g_esp=0xbff000;MEM32(g_esp)=0;for(unsigned i=0;i<n;i++)MEM32(g_esp+4+i*4)=args[i];recomp_lookup_import(va)();if(g_esp!=0xbff000+4*(n+1))abort();return g_eax;}
#define INV(va,...) invoke(va,sizeof((uint32_t[]){__VA_ARGS__})/4,(uint32_t[]){__VA_ARGS__})
#define METHOD(obj,slot) MEM32(MEM32(obj)+4*(slot))
static int graphics_dispatch_test(void){g_mem_base=(ptrdiff_t)(uintptr_t)mem;if(setjmp(unwind))return 1;
 if(INV(0x62b554,0,0x1000,0))return 2;uint32_t dd=MEM32(0x1000);
 if(INV(METHOD(dd,21),dd,640,480,8))return 3;
 MEM32(0x1100)=108;MEM32(0x1100+104)=0x200;
 if(INV(METHOD(dd,6),dd,0x1100,0x1004,0))return 4;uint32_t surf=MEM32(0x1004);
 MEM32(0x1200)=108;if(INV(METHOD(surf,25),surf,0,0x1200,0,0))return 5;
 uint32_t pix=MEM32(0x1200+36);MEM8(pix)=7;
 if(INV(METHOD(surf,32),surf,pix)||ddframes!=1)return 6;
 MEM8(0x1400+28)=255;if(INV(METHOD(dd,5),dd,4,0x1400,0x1008,0))return 7;
 uint32_t pal=MEM32(0x1008);if(INV(METHOD(surf,31),surf,pal))return 8;
 if(INV(METHOD(surf,11),surf,0,0)||ds[0].s.palette[7]!=0xff0000||ddframes!=2)return 9;
 /* FLAPBTN1.BMP carries 38 visible pixels in a 40-byte scanline. */
 MEM32(0x1100+104)=0;MEM32(0x1100+12)=38;MEM32(0x1100+8)=24;
 if(INV(METHOD(dd,6),dd,0x1100,0x100c,0))return 10;
 uint32_t aux=MEM32(0x100c);MEM32(0x1200)=108;
 if(INV(METHOD(aux,25),aux,0,0x1200,0,0))return 11;
 uint32_t row=MEM32(0x1200+16),start=MEM32(0x1200+36);
 if(row!=40||MEM32(0x1200+12)!=38||start+24*row>top)return 12;
 sco_figure_pixels(start+23*row+36,0x78563412,4);
 if(MEM8(start+956)!=0x12||MEM8(start+959)!=0x78)return 13;
 if(INV(METHOD(aux,32),aux,start))return 14;
 puts("PASS aligned 38x24 surface and packed figure pixels");
 puts("PASS: import -> guest vtable -> surface lock/write/unlock -> palette -> flip; stack cleanup verified");return 0;}
static int version_dispatch_test(void){
 g_mem_base=(ptrdiff_t)(uintptr_t)mem;if(setjmp(unwind))return 1;
 strcpy(version_path,"full/pkg/USRDIR/VERSION.DAT");strcpy(game_root,".");
 strcpy((char*)mem+0x1000,"SIMCOPTER.EXE");strcpy((char*)mem+0x1100,"\\");
 uint32_t n=INV(0x62b85c,0x1000,0x1200);if(n!=1152||MEM32(0x1200))return 2;
 if(INV(0x62b860,0x1000,0,n-1,0x2000))return 3;
 if(!INV(0x62b860,0x1000,0,n,0x2000))return 4;
 if(!INV(0x62b864,0x2000,0x1100,0x1204,0x1208))return 5;
 if(MEM32(0x1208)!=52||MEM32(MEM32(0x1204))!=0xfeef04bd)return 6;
 strcpy((char*)mem+0x1100,"\\VarFileInfo\\Translation");if(!INV(0x62b864,0x2000,0x1100,0x1204,0x1208)||MEM32(0x1208)<4)return 8;
 strcpy((char*)mem+0x1100,"missing");if(INV(0x62b864,0x2000,0x1100,0x1204,0x1208))return 7;
 const char *keys[]={"CompanyName","LegalCopyright","FileDescription","OriginalFilename","FileVersion"};
 const char *expected[]={"Maxis","Copyright \251 1996 Maxis, Inc. All Rights Reserved","SimCopter","SimCopter.exe","1.0.1.4"};
 for(unsigned round=0;round<2;round++)for(unsigned i=0;i<5;i++){
 snprintf((char*)mem+0x1100,256,"\\StringFileInfo\\040904B0\\%s",keys[i]);
 if(!INV(0x62b864,0x2000,0x1100,0x1204,0x1208))return 10+i;
 if(MEM32(0x1208)!=strlen(expected[i])+1||strcmp((char*)mem+MEM32(0x1204),expected[i]))return 20+i;
 }
 strcpy((char*)mem+0x1100,"\\StringFileInfo\\040904B0\\Missing");if(INV(0x62b864,0x2000,0x1100,0x1204,0x1208))return 30;
 puts("PASS: all five ANSI strings, CP1252 copyright, repeated queries, missing key");
 puts("PASS: original version resource size, copy, short buffer, root query, missing query, stack cleanup");return 0;
}
static int ws_test(void){
 g_mem_base=(ptrdiff_t)(uintptr_t)mem;if(setjmp(unwind))return 1;
 const char *fmt[]={"Windows %u.%u","%s %08X %d %%","%-5s %.3s %#x %hd","%p","%f"};
 const char *exp[]={"Windows 4.10","Maxis 000000AB -2147483648 %","Maxis Max 0x2a -1","00001234",""};
 uint32_t args[][4]={{4,10},{0x1300,0xab,0x80000000},{0x1300,0x1300,42,65535},{0x1234},{0}};
 strcpy((char*)mem+0x1300,"Maxis");
 for(unsigned i=0;i<5;i++){strcpy((char*)mem+0x1100,fmt[i]);g_esp=0xbff000;MEM32(g_esp)=0;MEM32(g_esp+4)=0x1000;MEM32(g_esp+8)=0x1100;for(unsigned j=0;j<4;j++)MEM32(g_esp+12+j*4)=args[i][j];recomp_lookup_import(0x62b794)();if(g_esp!=0xbff004||strcmp((char*)mem+0x1000,exp[i])||g_eax!=(i==4?~0u:strlen(exp[i])))return 2+i;}
 puts("PASS: wsprintfA guest arguments, cdecl stack, strings, integers, width, precision, pointer, unsupported format");return 0;
}
static int find_test(void){
 g_mem_base=(ptrdiff_t)(uintptr_t)mem;if(setjmp(unwind))return 1;
 strcpy(game_root,"full/pkg/USRDIR/game/SIMCOPTER");
 strcpy((char*)mem+0x1000,"D:\\SimCopter\\smk\\city?_b.smk");
 uint32_t h=INV(0x62b5dc,0x1000,0x2000);if(h==~0u)return 2;
 unsigned count=0;do{if(!winmatch("CITY?_B.SMK",(char*)mem+0x202c)||!MEM32(0x2020)||mem[0x2000]!=32)return 3;count++;}while(INV(0x62b5d8,h,0x2000));
 if(count!=10||invoke(0x62b6ac,0,NULL)!=18)return 4;
 /* GetLastError takes no arguments; use direct call instead of INV for it. */
 if(!INV(0x62b650,h)||INV(0x62b650,h))return 5;
 strcpy((char*)mem+0x1000,"D:\\SimCopter\\smk\\NO_SUCH_FILE");if(INV(0x62b5dc,0x1000,0x2000)!=~0u)return 6;
 if(!winmatch("*.*","README")||!winmatch("README.*","readme")||winmatch("A?","A"))return 7;
 puts("PASS: ten original city files, wildcard case folding, guest layout, end of enumeration, close and missing file");return 0;
}
static int smack_test(void){g_mem_base=(ptrdiff_t)(uintptr_t)mem;if(setjmp(unwind))return 1;strcpy(game_root,"full/pkg/USRDIR/game/SIMCOPTER");strcpy((char*)mem+0x1000,"D:\\SIMCOPTER\\SMK\\INTRO1.SMK");uint32_t h=INV(0x62b964,0x1000,0x200,~0u);if(!h||MEM32(h+4)!=640||MEM32(h+8)!=280)return 2;INV(0x62b95c,h,0,0,640,280,0x30000,0);INV(0x62b978,h);if(!sm.decoded||memcmp(mem+0x30000,sm.m.pixels,640*280))return 3;INV(0x62b96c,h);if(MEM32(h+0x374)!=1)return 4;INV(0x62b978,h);if(sm.m.index!=2)return 5;INV(0x62b950,h);if(sm.guest)return 6;puts("PASS: original INTRO1 prepared frames via six-import bridge (wait not tested), guest pixels and stack cleanup");return 0;}
#include "test_messages.inc"
#include "test_menu_audio.inc"
#include "test_gdi.inc"
int main(int argc,char **argv){if(argc<2)return 2;if(!strcmp(argv[1],"--gdi"))return gdi_test();if(argc>1&&(!strcmp(argv[1],"--window")||!strcmp(argv[1],"--window-test"))){
 if(!desktop_open())return 2;
 if(!strcmp(argv[1],"--window-test"))return menu_audio_reference();
 pl_open("full/hostlogs","interactive menu");boot("full/pkg/USRDIR/INIT.DAT");pl_close();
 printf("Window stop %s %08x frames=%u\n",reason,stop_va,desktop_frames);
 return strcmp(reason,"WINDOW CLOSED")!=0;
 }
 if(argc>1&&(!strcmp(argv[1],"--menu-audio")||!strcmp(argv[1],"--menu")))return menu_audio_reference();if(argc>1&&!strcmp(argv[1],"--controls"))return test_controls();if(argc>1&&!strcmp(argv[1],"--messages"))return test_messages();if(argc>1&&!strcmp(argv[1],"--smack"))return smack_test();if(argc>1&&!strcmp(argv[1],"--find"))return find_test();if(argc>1&&!strcmp(argv[1],"--wsprintf"))return ws_test();if(argc>1&&!strcmp(argv[1],"--version-dispatch"))return version_dispatch_test();if(argc>1&&!strcmp(argv[1],"--graphics-dispatch"))return graphics_dispatch_test();pl_open("full/hostlogs","startup");int ok=boot(argv[1]);printf("WinMain checkpoint=%d stop=%s %08x imports=%u calls=%u\n",ok,reason,stop_va,import_count,calls);pl_close();return !ok;}
#endif
