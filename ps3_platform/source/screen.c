#include "SDL.h"
#include "ddraw_port.h"
#include "portlog.h"
#include "font.inc"
#include <ppu-lv2.h>
#include <ctype.h>
#include <sys/stat.h>
#define ROOT "/dev_hdd0/game/SCPC00403/USRDIR/"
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
   breadcrumb("Alpha 4 Charlie 120 seconds without video progress, exiting\n");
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
int main(void){
 breadcrumb("01 main entered v0.1.0-alpha.4c SCPC00403 Alpha 4 Charlie\n");
 progress();
 sys_ppu_thread_t worker;
 if(sysThreadCreate(&worker,guard,NULL,1000,65536,0,"CharlieGuard")){
  breadcrumb("Charlie watchdog start failed\n");return 1;
 }
 mkdir(ROOT "logs",0755);
 FILE *f=fopen(ROOT "logs/boot.txt","w");if(f){fputs("SCPC00403 Alpha 4 Charlie entered main\n",f);fclose(f);}
 breadcrumb("02 logger init\n");
 int log=pl_open(ROOT "logs","SCPC00403 Alpha 4 Charlie");
 if(!log){
  breadcrumb("Charlie trying fallback logs\n");
  log=pl_open("/dev_hdd0/tmp/SCPC00403-logs","SCPC00403 Alpha 4 Charlie");
 }
 if(log)pl_event(PL_INFO,"BUILD","SimCopter-PS3-v0.1.0-alpha.4c");
 if(log&&!pl_watchdog_start(10000))pl_event(PL_WARN,"WATCHDOG","start failed");
 breadcrumb("03 before video\n");
 ram("before graphics");pl_stage("RSX init");
 if(lite_video_init(&w,&h)||w<320||h<240||w>1920||h>1080){
 pl_event(PL_ERROR,"RSX","init failed %dx%d",w,h);pl_close();return 1;}
 out=&rgb[0][0];
 dd8_display_w=w;dd8_display_h=h;
 ram("after graphics");
 breadcrumb("04 video ready\n");
 if(!select_data()){
  breadcrumb("05 no prepared data\n");
  label(52,112,4,"SIMCOPTER ALPHA 4 CHARLIE",0x70e0cb);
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
 breadcrumb("05 prepared data found\n");
 label(48,180,3,"SIMCOPTER ALPHA 4 CHARLIE",0x70e0cb);
 label(48,236,2,"STARTING CLASSICS RUNTIME",0xffffff);
 lite_video_present(out,w,h);
 char init[256];snprintf(init,sizeof init,"%sINIT.DAT",asset_base);breadcrumb("06 entering game\n");boot(init);
 int failed=strcmp(reason,"USER EXIT")!=0;
 breadcrumb(failed?"07 Charlie runtime stopped\n":"07 Charlie normal exit\n");
 pl_event(failed?PL_ERROR:PL_INFO,"EXIT","%s target=%08x imports=%u frames=%u",reason,stop_va,import_count,g_wdFrame);
 pl_flush();lite_audio_stop();pl_close();return failed;
}
