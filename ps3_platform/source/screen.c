#include "SDL.h"
#include "ddraw_port.h"
#include "portlog.h"
#include "font.inc"
#include <ppu-lv2.h>
#include <ctype.h>
#include <sys/stat.h>
#define ROOT "/dev_hdd0/game/SCPJ00410/USRDIR/"
#include "assets.inc"
#include <sys/thread.h>
#include <lv2/systime.h>
#include <sys/systime.h>
#include <unistd.h>
static unsigned last_ms;
static unsigned now_ms(void){return (unsigned)(sysGetSystemTime()/1000ull);}
static void progress(void){__atomic_store_n(&last_ms,now_ms(),__ATOMIC_RELEASE);}
static void guard(void *unused){
 (void)unused;
 for(;;){
  sysUsleep(250000);
  unsigned then=__atomic_load_n(&last_ms,__ATOMIC_ACQUIRE);
  if(now_ms()-then>=120000u){
   breadcrumb("Alpha 4 Juliet 120 seconds without video progress, exiting\n");
   _exit(124);
  }
 }
}
extern char reason[80];
extern unsigned stop_va,import_count;
extern const uint32_t recomp_dispatch_count;
int boot(const char *);
/* Memory query and watchdog stages adapted from theheroGAC 2ship2harkinian,
   ps3/ps3_hw.c, d7af11c559c5f78569cb0d863535a7bfb6ecc3e7 */
typedef struct {
    u32 total_user_memory;
    u32 available_user_memory;
} ps3_mem_info_t;

static int ps3GetUserMemory(ps3_mem_info_t* info) {
    lv2syscall1(352, (u64)(uintptr_t)info);
    return_to_user_prog(int);
}
typedef struct {
    uint32_t seq;
    uint32_t frame;
    uint32_t stage;
    uint32_t a;
    uint32_t b;
    char name[48];
} Ps3WdEntry;

static volatile uint32_t g_wdFrame = 0;
static volatile uint32_t g_wdSeq = 0;
static Ps3WdEntry g_wdRing[8];
void ps3WdBeat(uint32_t frame) {
    progress();g_wdFrame = frame;
    __asm__ __volatile__("lwsync" ::: "memory");
}

void ps3WdSet(uint32_t stage, uint32_t a, uint32_t b, const char* name) {
    uint32_t seq = g_wdSeq + 1u;
    if (seq == 0u) {
        seq = 1u;
    }
    uint32_t slot = seq & 7u;
    Ps3WdEntry* e = &g_wdRing[slot];
    e->frame = g_wdFrame;
    e->stage = stage;
    e->a = a;
    e->b = b;
    if (name && name[0]) {
        size_t i = 0;
        for (; i + 1u < sizeof(e->name) && name[i] != '\0'; ++i) {
            e->name[i] = name[i];
        }
        e->name[i] = '\0';
    } else {
        e->name[0] = '\0';
    }
    e->seq = seq;
    __asm__ __volatile__("lwsync" ::: "memory");
    g_wdSeq = seq;
}
void frame_stage(unsigned stage,unsigned buf,const char *tag){
 static u64 prev,sum,worst;
 static unsigned n,slow;
 u64 t=sysGetSystemTime();
 if(prev){
  u64 dt=t-prev;sum+=dt;if(dt>worst)worst=dt;
  slow+=dt>55000;
  if(++n==60){
   pl_event(PL_INFO,"PACE","frame=%u mean_us=%llu max_us=%llu over55ms=%u",g_wdFrame+1,(unsigned long long)(sum/n),(unsigned long long)worst,slow);
   sum=worst=n=slow=0;
  }
 }
 prev=t;
 ps3WdBeat(g_wdFrame+1);ps3WdSet(stage,g_wdFrame,buf,tag);
 pl_record(4,g_wdFrame,stage,buf);pl_heartbeat();
 if(g_wdFrame<=3||g_wdFrame%300==0)pl_event(PL_INFO,"RSX","frame=%u buffer=%u",g_wdFrame,buf);
}
static unsigned ram(const char *tag){
 ps3_mem_info_t m __attribute__((aligned(8)))={0};
 int rc=ps3GetUserMemory(&m);
 pl_event(PL_INFO,"RAM","%s rc=%d available=%u KiB total=%u KiB",tag,rc,m.available_user_memory/1024,m.total_user_memory/1024);
 return m.available_user_memory/1024;
}
static uint32_t rgb[480][640];
static void label(int x,int y,int s,const char *str,uint32_t c){
 for(;*str&&x+5*s<640;str++,x+=6*s){
 int a=toupper((unsigned char)*str),i=a>='A'&&a<='Z'?a-'A':a>='0'&&a<='9'?26+a-'0':36;
 for(int j=0;j<7*s;j++)for(int k=0;k<5*s;k++)if(font[i][j/s]&(16>>(k/s)))rgb[y+j][x+k]=c;}
}
int dd8_display_w,dd8_display_h;
static int w,h;
uint32_t *sc_video_output;
#define out sc_video_output
#include "log_targets.inc"
static int detailed;
static void panel(const char *status,unsigned ms){
 char buf[80];
 memset(rgb,0,sizeof rgb);
 label(42,74,4,"SIMCOPTER ALPHA 4 JULIET",0x70e0cb);
 label(42,165,3,status,0xffffff);
 unsigned mask=__atomic_load_n(&boot_ok,__ATOMIC_RELAXED);
 snprintf(buf,sizeof buf,"HDD %u TMP %u USB0 %u USB1 %u LOG %u",mask&1,(mask>>1)&1,(mask>>2)&1,(mask>>3)&1,!!detailed);
 label(42,260,2,buf,0x70e0cb);
 snprintf(buf,sizeof buf,"FREE %u KIB   HDD RC %08X",ram(status),(unsigned)__atomic_load_n(&boot_open_error,__ATOMIC_RELAXED));
 label(42,300,2,buf,0xffffff);
 label(42,335,2,log_label,0x70e0cb);
 label(42,370,2,"MENU  CROSS OK   CIRCLE BACK",0x70e0cb);
 label(42,400,2,"TRIANGLE NAME   L2 R2 CROSS TOGGLE WIDE",0xffffff);
 FILE *profile=fopen(ROOT "PILOT.TXT","rb");
 if(profile){char name[17]={0};size_t n=fread(name,1,16,profile);fclose(profile);
 if(n){snprintf(buf,sizeof buf,"PILOT  %s",name);label(42,435,2,buf,0x70e0cb);}}
 lite_video_present(out,640,480);
 for(unsigned i=0;i<ms;i+=20){sysUsleep(20000);}
}
void fox_checkpoint(const char *,int);
void juliet_stage(unsigned step){
 if(step==10)fox_checkpoint("10 city load",0);
 if(step==11)fox_checkpoint("11 city returned",0);
 if(step==6){MARK("06_CRT");fox_checkpoint("06 Classics entry",0);panel("06 CLASSICS ENTRY",700);}
 if(step==7){MARK("07_WINMAIN");fox_checkpoint("07 WinMain",0);panel("07 WINMAIN",900);}
 if(step==8){MARK("08_MENU");fox_checkpoint("08 menu frame",0);}
}
void fox_checkpoint(const char *stage,int rc){
 char line[144];
 ps3_mem_info_t m __attribute__((aligned(8)))={0};
 int mrc=ps3GetUserMemory(&m);
 snprintf(line,sizeof line,"%s rc=%08X freeKiB=%u ram_rc=%08X\n",stage,(unsigned)rc,m.available_user_memory/1024,(unsigned)mrc);
 breadcrumb(line);
}
extern int fox_pad_start(void);
int main(void){
 first_write();
 begin_steps();
 fox_checkpoint("01 before logger",0);
 const char *targets[]={"/dev_usb000/JULIET_LOGS","/dev_usb001/JULIET_LOGS",ROOT "logs","/dev_hdd0/tmp/SCPJ00410-logs"};
 int log=juliet_logs(targets);
 breadcrumb(log_label);breadcrumb("\n");
 detailed=log;MARK("02_LOG");
 fox_checkpoint(log?"02 logger opened":"02 logger unavailable",log?0:-1);
 if(!boot_ok&&!log)return 1;
 progress();
 sys_ppu_thread_t worker;
 breadcrumb("02 creating guard\n");
 int trc=sysThreadCreate(&worker,guard,NULL,1000,65536,0,"JulietGuard");
 fox_checkpoint("02 guard created",trc);
 if(log)pl_event(PL_INFO,"BUILD","SimCopter-PS3-v0.1.0-alpha.4j");
 if(log&&!pl_watchdog_start(10000))pl_event(PL_WARN,"WATCHDOG","start failed");
 MARK("03_RSX");breadcrumb("03 before video\n");
 ram("before graphics");pl_stage("RSX init");
 int vrc=lite_video_init(&w,&h);
 fox_checkpoint("03 video result",vrc);
 if(vrc||w<320||h<240||w>1920||h>1080){
 MARK("ERROR");breadcrumb("RSX init failed\n");pl_event(PL_ERROR,"RSX","init failed %dx%d",w,h);pl_close();return 1;}
 out=&rgb[0][0];
 dd8_display_w=w;dd8_display_h=h;
 ram("after graphics");
 MARK("04_VIDEO");panel("04 VIDEO READY",1800);memset(rgb,0,sizeof rgb);
 breadcrumb("04 video ready\n");
 fox_checkpoint("04 before pad",0);
 int prc=fox_pad_start();
 fox_checkpoint("04 pad result",prc);
 fox_checkpoint("05 before data",0);
 if(!select_data()){
  MARK("ERROR");breadcrumb("05 no prepared data\n");
  label(52,112,4,"SIMCOPTER ALPHA 4 JULIET",0x70e0cb);
  label(52,210,2,"GAME DATA NEEDED",0xffffff);
  label(52,252,2,"COPY SC_DATA TO USB ROOT",0xffffff);
  label(52,292,2,"RELAUNCH WITH USB CONNECTED",0xffffff);
  label(52,352,2,"AUTO EXIT IN 10 SECONDS",0x70e0cb);
  lite_video_present(out,w,h);
  for(int i=0;i<500;i++){
   SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT||e.type==SDL_CONTROLLERBUTTONDOWN)i=500;
   pl_heartbeat();lite_sleep(20);
  }
  breadcrumb("06 setup exit\n");pl_close();return 0;
 }
 fox_checkpoint("05 data ready",0);
 MARK("05_DATA");
 panel("05 DATA FOUND",900);
 char init[256];snprintf(init,sizeof init,"%sINIT.DAT",asset_base);fox_checkpoint("05 entering game",0);boot(init);fox_checkpoint("09 game returned",0);
 int failed=strcmp(reason,"USER EXIT")!=0;
 MARK("09_EXIT");
 if(failed){
  MARK("ERROR");
  char failure[160];snprintf(failure,sizeof failure,"09 %s %08X\n",reason,stop_va);
  breadcrumb(failure);panel(reason,8500);
 }else breadcrumb("09 normal exit\n");
 pl_event(failed?PL_ERROR:PL_INFO,"EXIT","%s target=%08x imports=%u frames=%u",reason,stop_va,import_count,g_wdFrame);
 pl_flush();lite_audio_stop();pl_close();return failed;
}
