#include <sys/memory.h>
#include <sysutil/osk.h>
#include "pad_state.h"
#define PILOT_FILE "/dev_hdd0/game/SCPJ00410/USRDIR/PILOT.TXT"
enum { PILOT_LIMIT=16 };
static sys_mem_container_t pilot_mem;
static oskParam panel_config;
static oskInputFieldInfo field;
static oskCallbackReturnParam reply;
static u16 prompt[64],initial[17],entered[17];
static enum { CLOSED, OPENING, EDITING, UNLOADING, RELEASE_PAD } state;

static void pilot_close(void){
 int rc=sysMemContainerDestroy(pilot_mem);
 if(rc)pl_event(PL_WARN,"PILOT","container cleanup rc=%08x",rc);
 state=RELEASE_PAD;
}
static void pilot_save(void){
 char buf[17]={0};
 int n=0;
 for(int i=0;i<PILOT_LIMIT&&entered[i];i++){
  unsigned c=entered[i];
  if(c<32||c>126){pl_event(PL_WARN,"PILOT","unsupported character, previous profile retained");return;}
  if(n||c!=' ')buf[n++]=(char)c;
 }
 while(n&&buf[n-1]==' ')--n;
 if(!n){pl_event(PL_INFO,"PILOT","empty name ignored");return;}
 FILE *f=fopen(PILOT_FILE ".new","wb");
 int ok=f&&fwrite(buf,1,n,f)==(size_t)n;
 if(f&&fclose(f))ok=0;
 if(ok&&rename(PILOT_FILE ".new",PILOT_FILE)==0)
  pl_event(PL_INFO,"PILOT","saved profile length=%d",n);
 else pl_event(PL_ERROR,"PILOT","profile write failed");
}
static void pilot_event(u64 status){
 if(status==SYSUTIL_OSK_LOADED&&state==OPENING)state=EDITING;
 if(status==SYSUTIL_OSK_DONE&&(state==EDITING||state==OPENING)){
  state=UNLOADING;
  int rc=oskUnloadAsync(&reply);
  pl_event(PL_INFO,"PILOT","unload rc=%08x",rc);
  if(rc){state=EDITING;oskAbort();}
 }
 if(status==SYSUTIL_OSK_UNLOADED&&(state==UNLOADING||state==EDITING)){
  pl_event(PL_INFO,"PILOT","closed result=%d",reply.res);
  if(reply.res==OSK_OK)pilot_save();
  pilot_close();
 }
}
void pilot_open(void){
 if(state!=CLOSED)return;
 int rc=sysMemContainerCreate(&pilot_mem,4*1024*1024);
 if(rc){pl_event(PL_ERROR,"PILOT","container rc=%08x",rc);return;}
 const char *msg="Pilot name (16 English characters)";
 for(int i=0;msg[i];i++)prompt[i]=msg[i];
 memset(initial,0,sizeof initial);memset(entered,0,sizeof entered);
 FILE *f=fopen(PILOT_FILE,"rb");
 if(f){
  for(int i=0;i<PILOT_LIMIT;i++){int c=fgetc(f);if(c<32||c>126)break;initial[i]=c;}
  fclose(f);
 }
 panel_config=(oskParam){.allowedPanels=OSK_PANEL_TYPE_ENGLISH,.firstViewPanel=OSK_PANEL_TYPE_ENGLISH,.prohibitFlags=OSK_PROHIBIT_RETURN};
 field=(oskInputFieldInfo){.message=prompt,.startText=initial,.maxLength=PILOT_LIMIT};
 reply=(oskCallbackReturnParam){.res=OSK_CANCELED,.len=PILOT_LIMIT,.str=entered};
 state=OPENING;
 rc=oskLoadAsync(pilot_mem,&panel_config,&field);
 pl_event(PL_INFO,"PILOT","open rc=%08x",rc);
 if(rc)pilot_close();
}
/* Never forward keyboard acceptance or cancellation to the menu. */
static int pilot_block(const SCPad *p){
 if(state==CLOSED)return 0;
 if(state==RELEASE_PAD&&!p->cross&&!p->start&&!p->triangle&&!p->circle&&!p->square&&!p->select&&!p->up&&!p->down&&!p->left&&!p->right)state=CLOSED;
 return 1;
}
