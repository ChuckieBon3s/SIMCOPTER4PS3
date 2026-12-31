#include "SDL.h"
#include "ddraw_port.h"
#include "portlog.h"
#include "font.inc"
#include <ppu-lv2.h>
#include <ctype.h>
#include <sys/stat.h>
#define ROOT "/dev_hdd0/game/SCPC00004/USRDIR/"
#include "assets.inc"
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
    g_wdFrame = frame;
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
 pl_heartbeat();
 if(g_wdFrame<=3)pl_event(PL_INFO,"RSX","frame=%u buffer=%u",g_wdFrame,buf);
}
static unsigned ram(const char *tag){
 ps3_mem_info_t m __attribute__((aligned(8)))={0};
 int rc=ps3GetUserMemory(&m);
 pl_event(PL_INFO,"RAM","%s rc=%d available=%u KiB total=%u KiB",tag,rc,m.available_user_memory/1024,m.total_user_memory/1024);
 return m.available_user_memory/1024;
}
static uint32_t rgb[480][640],pal[256];
static unsigned char indexed[480][640];
static int load_bmp(void){
 unsigned char hdr[1078];
 char path[256];snprintf(path,sizeof path,"%sgame/SIMCOPTER/BMP/CATALOG.BMP",asset_base);FILE *f=fopen(path,"rb");if(!f)return 0;
 int ok=fread(hdr,1,sizeof hdr,f)==sizeof hdr&&!memcmp(hdr,"BM",2)&&
 !memcmp(hdr+10,"\x36\x04\0\0",4)&&!memcmp(hdr+18,"\x80\x02\0\0\xe0\x01\0\0\1\0\10\0\0\0\0\0",16)&&
 fread(indexed,1,sizeof indexed,f)==sizeof indexed;
 fclose(f);if(!ok)return 0;
 for(int i=0;i<256;i++){unsigned char *p=hdr+54+4*i;pal[i]=p[0]|p[1]<<8|p[2]<<16;}
 return 1;
}
static void label(int x,int y,int s,const char *str,uint32_t c){
 for(;*str&&x+5*s<640;str++,x+=6*s){
 int a=toupper((unsigned char)*str),i=a>='A'&&a<='Z'?a-'A':a>='0'&&a<='9'?26+a-'0':36;
 for(int j=0;j<7*s;j++)for(int k=0;k<5*s;k++)if(font[i][j/s]&(16>>(k/s)))rgb[y+j][x+k]=c;}
}
int dd8_display_w,dd8_display_h;
static int w,h;
uint32_t *sc_video_output;
#define out sc_video_output
static void scale_frame(void){
 int dw=w<h*4/3?w:h*4/3,dh=dw*3/4;
 for(int y=0;y<dh;y++)for(int x=0;x<dw;x++)
 out[(y+(h-dh)/2)*w+x+(w-dw)/2]=rgb[y*480/dh][x*640/dw];
}
int main(void){
 breadcrumb("01 main entered v0.1.0-alpha.4\n");
 mkdir(ROOT "logs",0755);
 FILE *f=fopen(ROOT "logs/boot.txt","w");if(f){fputs("SCPC00004 entered main\n",f);fclose(f);}
 breadcrumb("02 logger init\n");
 int log=pl_open(ROOT "logs","SCPC00004");
 if(log)pl_event(PL_INFO,"BUILD","SimCopter-PS3-v0.1.0-alpha.4");
 if(log&&!pl_watchdog_start(10000))pl_event(PL_WARN,"WATCHDOG","start failed");
 breadcrumb("03 before video\n");
 ram("before graphics");pl_stage("RSX init");
 if(lite_video_init(&w,&h)||w<320||h<240||w>1920||h>1080||!(out=calloc(w*h,4))){
 pl_event(PL_ERROR,"RSX","init failed %dx%d",w,h);pl_close();return 1;}
 dd8_display_w=w;dd8_display_h=h;
 ram("after graphics");
 breadcrumb("04 video ready\n");
 if(!select_data()){
  breadcrumb("05 no prepared data\n");
  label(52,112,4,"SIMCOPTER  V0.1.0-ALPHA.4",0x70e0cb);
  label(52,210,2,"GAME DATA NEEDED",0xffffff);
  label(52,252,2,"COPY SC_DATA TO USB ROOT",0xffffff);
  label(52,292,2,"RELAUNCH WITH USB CONNECTED",0xffffff);
  label(52,352,2,"AUTO EXIT IN 10 SECONDS",0x70e0cb);
  scale_frame();lite_video_present(out,w,h);
  for(int i=0;i<500;i++){
   SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT||e.type==SDL_CONTROLLERBUTTONDOWN)i=500;
   pl_heartbeat();lite_sleep(20);
  }
  breadcrumb("06 setup exit\n");pl_close();return 0;
 }
 breadcrumb("05 prepared data found\n");
 label(48,180,3,"SIMCOPTER  V0.1.0-ALPHA.4",0x70e0cb);
 label(48,236,2,"STARTING CLASSICS RUNTIME",0xffffff);
 scale_frame();lite_video_present(out,w,h);
 char init[256];snprintf(init,sizeof init,"%sINIT.DAT",asset_base);breadcrumb("06 entering game\n");int crt=boot(init);
 if(!strcmp(reason,"USER EXIT")){pl_event(PL_INFO,"EXIT","requested from guest");lite_audio_stop();pl_close();return 0;}
 int bmp=load_bmp();pl_file("CATALOG.BMP","palette decode",!bmp,bmp?308278:0);
 int audio=lite_audio_start()==0;pl_event(PL_INFO,"AUDIO","48k device open %d",audio);
 unsigned kb=ram("results");
 pl_stage("results and pad");int page=0,quit=0,dirty=1;
 while(!quit){
 pl_heartbeat();SDL_Event e;
 while(SDL_PollEvent(&e)){
 if(e.type==SDL_QUIT)quit=1;
 if(e.type==SDL_CONTROLLERBUTTONDOWN){
 pl_event(PL_INFO,"PAD","button %u",e.cbutton.button);
 if(e.cbutton.button==SDL_CONTROLLER_BUTTON_START)quit=1;
 if(e.cbutton.button==SDL_CONTROLLER_BUTTON_A&&bmp){page^=1;dirty=1;}
 if(e.cbutton.button==SDL_CONTROLLER_BUTTON_X)pl_flush();
 }}
 if(dirty){
 if(page){static uint8_t topdown[480][640]; DD8 surface; for(int y=0;y<480;y++)memcpy(topdown[y],indexed[479-y],640); dd8_init(&surface,&topdown[0][0],sizeof topdown,640,480,640); memcpy(surface.palette,pal,sizeof pal); dd8_rgb(&surface,&rgb[0][0],640,480);}
 else{
 char line[96];
 for(int i=0;i<480;i++)for(int j=0;j<640;j++)rgb[i][j]=i<98?0x133957:0x0a1928;
 label(42,36,4,"SIMCOPTER",0xffffff);label(350,44,2,"PS3  V0.1.0-ALPHA.4",0x81dded);
 snprintf(line,sizeof line,"%u FUNCTIONS   %u API CALLS",recomp_dispatch_count,import_count);
 label(42,124,2,line,0xc4dbef);
 label(42,166,3,crt?"STOP AFTER WINMAIN":"STARTUP STOP",0xff9058);
 snprintf(line,sizeof line,"STOP   %08X   %.29s",stop_va,reason);
 label(42,211,2,line,0xffba71);
 snprintf(line,sizeof line,"FREE %u KB   AUDIO %s   BMP %s",kb,audio?"OPEN":"FAIL",bmp?"OK":"FAIL");
 label(42,258,2,line,0xc4dbef);
 label(42,301,2,log?"LOGS   SCPC00004   USRDIR   LOGS":"LOG UNAVAILABLE",0x86d6ed);
 label(42,374,2,"CROSS   TOGGLE CATALOG PREVIEW",0xffffff);
 label(42,408,2,"SQUARE   SAVE TRACE     START   EXIT",0xffffff);}
 scale_frame();dirty=0;}
 if(!quit)lite_video_present(out,w,h);lite_sleep(10);
 }
 pl_event(PL_INFO,"EXIT","frames=%u audio blocks=%u",g_wdFrame,lite_audio_submitted());
 for(unsigned i=0;i<8;i++){Ps3WdEntry *e=&g_wdRing[(g_wdSeq+1+i)&7];if(e->seq)pl_event(PL_INFO,"FLIP","%s frame=%u buffer=%u",e->name,e->frame,e->b);}
 lite_audio_stop();pl_close();return 0;
}
