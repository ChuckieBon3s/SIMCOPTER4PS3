#include "portlog.h"
void frame_stage(unsigned,unsigned,const char *);
/*
 * sdl2lite backend: PlayStation 3 (PSL1GHT). The RSX display buffers are
 * CPU-writable XRGB8888, the game draws at the display's size (720p, or
 * 960x540 doubled at 1080p). Audio: 48 kHz float blocks, filled from the
 * 44.1 kHz mixer on the main thread. Pad 1 routes through the menu input bridge.
 * The rsx setup is the one in linksawakening-portable's platform_psl1ght.c.
 */
#include "SDL.h"
#include "ddraw_port.h"
#include <stdio.h>
#include <malloc.h>
#include <unistd.h>
#include <ppu-types.h>
#include <sys/process.h>
#include <lv2/systime.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <io/pad.h>
#include <audio/audio.h>

SYS_PROCESS_PARAM(1001, 0x100000)

#define CB_SIZE 0x100000
#define HOST_SIZE (4 * 1024 * 1024)
#define LABEL 255

static gcmContextData *context;
static u32 width, height, pitch, offset[2], depth_offset, depth_pitch, cur, first = 1, label = 1;
static u32 *buffer[2];
/* Display mode is fixed for the lifetime of these two video buffers. */
static unsigned borders_clean[2],last_dw[2],last_dh[2];
/* One 2 MiB slot per flip index. Only the PPU writes these mapped slots.
 * A previous flip must retire before that slot can be reused. */
enum { SLOT_BYTES=2*1024*1024, WORLD_WIDTH=848, WORLD_HEIGHT=480 };
static u32 *upload;
static u32 upload_off;
static void init_indexed(void);
static void init_scaler(void){
    FILE *flag=fopen("/dev_hdd0/game/SCPJ00410/USRDIR/CPU_SCALE","rb");
    if(flag){fclose(flag);pl_event(PL_INFO,"VIDEO","CPU_SCALE override");return;}
    if(height<480||width<848||width>1920||height>1080)return;
    void *p=memalign(1024*1024,2*SLOT_BYTES);
    if(!p||gcmMapMainMemory(p,2*SLOT_BYTES,&upload_off)!=0){
        free(p);pl_event(PL_WARN,"VIDEO","RSX mapping unavailable, using CPU");return;
    }
    upload=p;
    pl_event(PL_INFO,"VIDEO","RSX transfer scaler enabled, output %ux%u",width,height);
}

static void set_target(u32 i) {
    gcmSurface sf;
    memset(&sf, 0, sizeof sf);
    sf.colorFormat = GCM_SURFACE_X8R8G8B8;
    sf.colorTarget = GCM_SURFACE_TARGET_0;
    sf.colorLocation[0] = sf.colorLocation[1] = sf.colorLocation[2] = sf.colorLocation[3] = GCM_LOCATION_RSX;
    sf.colorOffset[0] = offset[i];
    sf.colorPitch[0] = pitch;
    sf.colorPitch[1] = sf.colorPitch[2] = sf.colorPitch[3] = 64;
    sf.depthFormat = GCM_SURFACE_ZETA_Z16;
    sf.depthLocation = GCM_LOCATION_RSX;
    sf.depthOffset = depth_offset;
    sf.depthPitch = depth_pitch;
    sf.type = GCM_SURFACE_TYPE_LINEAR;
    sf.antiAlias = GCM_SURFACE_CENTER_1;
    sf.width = width;
    sf.height = height;
    rsxSetSurface(context, &sf);
}

#include "pilot.inc"
static void sysutil_cb(u64 status, u64 param, void *ud) {
    (void)param; (void)ud;
    pilot_event(status);
    if (status == SYSUTIL_EXIT_GAME) {
        SDL_Event e;
        memset(&e, 0, sizeof e);
        e.type = SDL_QUIT;
        lite_push_event(&e);
    }
}

extern void fox_checkpoint(const char *,int);
static int pad_ok;
int fox_pad_start(void){
 int rc=ioPadInit(7);
 pad_ok=(rc==0);
 return rc;
}
int lite_video_init(int *w, int *h) {
    videoState state;
    videoResolution res;
    videoConfiguration vcfg;
    int i;
    void *host = memalign(1024 * 1024, HOST_SIZE);
    fox_checkpoint("03 RSX host allocation",host?0:-1);
    if (!host) return -1;
    int rc=rsxInit(&context, CB_SIZE, HOST_SIZE, host);
    fox_checkpoint("03 rsxInit",rc);
    if(rc || !context)return -2;
    if (videoGetState(0, 0, &state) != 0) return -1;
    if (videoGetResolution(state.displayMode.resolution, &res) != 0) return -1;
    memset(&vcfg, 0, sizeof vcfg);
    vcfg.resolution = state.displayMode.resolution;
    vcfg.format = VIDEO_BUFFER_FORMAT_XRGB;
    vcfg.pitch = res.width * 4;
    /* wait for the RSX to go idle before reconfiguring */
    rsxSetWriteBackendLabel(context, LABEL, label);
    rsxSetWaitLabel(context, LABEL, label);
    label++;
    rsxSetWriteBackendLabel(context, LABEL, label);
    rsxFlushBuffer(context);
    u64 deadline = sysGetSystemTime() + 3000000ull;
    while (*(vu32 *)gcmGetLabelAddress(LABEL) != label) {
        if (sysGetSystemTime() >= deadline) return -1;
        usleep(30);
    }
    label++;
    fox_checkpoint("03 videoConfigure begin",0);
    rc=videoConfigure(0,&vcfg,NULL,0);
    fox_checkpoint("03 videoConfigure result",rc);
    if(rc)return -3;
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    width = res.width; height = res.height; pitch = width * 4;
    for (i = 0; i < 2; i++) {
        borders_clean[i]=0;
        buffer[i] = rsxMemalign(64, height * pitch);
        if (!buffer[i] || rsxAddressToOffset(buffer[i], &offset[i]) != 0) return -1;
        if (gcmSetDisplayBuffer(i, offset[i], pitch, width, height) != 0) return -1;
    }
    depth_pitch = width * 4;
    void *depth = rsxMemalign(64, height * depth_pitch * 2);
    if (!depth || rsxAddressToOffset(depth, &depth_offset) != 0) return -1;
    set_target(cur);
    fox_checkpoint("03 scaler",0);
    init_scaler();
    /* Plain 4:3 transfer, without indexed shaders. */
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, sysutil_cb, NULL);

    *w = 640; *h = 480;
    return 0;
}

static int ready_for_frame(void){
    if (!first) {
        u64 deadline = sysGetSystemTime() + 2000000ull;
        while (gcmGetFlipStatus() != 0) {
            sysUtilCheckCallback();
            if (sysGetSystemTime() >= deadline) {
                pl_event(PL_ERROR,"RSX","flip timeout buffer %u",cur);
                SDL_Event event; memset(&event, 0, sizeof event);
                event.type = SDL_QUIT; lite_push_event(&event); return 0;
            }
            usleep(200);
        }
    }
    return 1;
}
static void send_flip(void){
    gcmResetFlipStatus();

    if(gcmSetFlip(context,cur)!=0){pl_event(PL_ERROR,"RSX","flip rejected");SDL_Event e={0};e.type=SDL_QUIT;lite_push_event(&e);return;}
    rsxFlushBuffer(context);
    frame_stage(42,cur,"RSX flip");
    gcmSetWaitFlip(context);
    cur ^= 1;
    set_target(cur);
    first = 0;
}

void lite_video_present(const Uint32 *px,int w,int h){
    if(!px||w!=640||h!=480||!ready_for_frame())return;
    unsigned dw=width<height*4/3?width:height*4/3, dh=dw*3/4;
    unsigned left=(width-dw)/2, top=(height-dh)/2;
    borders_clean[cur]=0;
    memset(buffer[cur],0,(size_t)height*pitch);
    for(unsigned y=0;y<dh;y++){
        u32 *dst=buffer[cur]+(top+y)*width+left;
        const u32 *src=px+(y*480/dh)*640;
        for(unsigned x=0;x<dw;x++)dst[x]=src[x*640/dw];
    }
    send_flip();
}

extern void sc_fps_overlay(uint32_t *,unsigned,unsigned);
#include "rsx_indexed.inc"
int sc_rsx_world(const DD8 *s){
    extern int sc_wide,sc_in_world;
    if(!upload)return 0;
    int shader_result=indexed_present(s);
    if(shader_result)return shader_result;
    /* Transfer fallback also scales menus and movies at source resolution. */
    if(!s||!s->w||!s->h||s->w>1024||s->h>1024||(uint64_t)s->w*s->h*4>SLOT_BYTES||(s->w&1)||(s->h&1))return 0;
    u32 *pixels=upload+cur*(SLOT_BYTES/4);
    /* The other slot is in flight while the CPU prepares this one. */
    u64 start=sysGetSystemTime();
    dd8_expand(s,pixels);
    if(s->w==640&&s->h==480&&!sc_in_world)sc_fps_overlay(pixels,s->w,s->h);

    u64 expanded=sysGetSystemTime();
    if(!ready_for_frame())return -1;
    u64 ready=sysGetSystemTime();
    unsigned dw=width,dh=width*s->h/s->w;
    if(dh>height){dh=height;dw=height*s->w/s->h;}
    unsigned left=(width-dw)/2,top=(height-dh)/2;
    /* Remove any stale menu pixels only in the uncovered bands. */
    if(last_dw[cur]!=dw||last_dh[cur]!=dh)borders_clean[cur]=0;
    last_dw[cur]=dw;last_dh[cur]=dh;
    if(!borders_clean[cur] && (left||top||dw!=width||dh!=height)){
        borders_clean[cur]=1;
        if(dh<height){
            memset(buffer[cur],0,top*pitch);
            memset(buffer[cur]+(top+dh)*width,0,(height-top-dh)*pitch);
        }
        if(dw<width)for(unsigned y=top;y<top+dh;y++){
            u32 *line=buffer[cur]+y*width;
            memset(line,0,left*4);
            memset(line+left+dw,0,(width-left-dw)*4);
        }
    }
    gcmTransferScale scale={0};
    gcmTransferSurface surface={0};
    scale.conversion=GCM_TRANSFER_CONVERSION_TRUNCATE;
    scale.format=GCM_TRANSFER_SCALE_FORMAT_X8R8G8B8;
    scale.operation=GCM_TRANSFER_OPERATION_SRCCOPY;
    scale.clipX=scale.outX=left; scale.clipY=scale.outY=top;
    scale.clipW=scale.outW=dw; scale.clipH=scale.outH=dh;
    scale.ratioX=rsxGetFixedSint32((float)s->w/dw);
    scale.ratioY=rsxGetFixedSint32((float)s->h/dh);
    scale.inW=s->w; scale.inH=s->h; scale.pitch=s->w*4;
    scale.origin=GCM_TRANSFER_ORIGIN_CORNER;
    scale.interp=GCM_TRANSFER_INTERPOLATOR_NEAREST;
    scale.offset=upload_off+cur*SLOT_BYTES;
    surface.format=GCM_TRANSFER_SURFACE_FORMAT_A8R8G8B8;
    surface.pitch=pitch; surface.offset=offset[cur];
    __asm__ volatile("sync" ::: "memory");
    rsxSetTransferScaleMode(context,GCM_TRANSFER_MAIN_TO_LOCAL,GCM_TRANSFER_SURFACE);
    rsxSetTransferScaleSurface(context,&scale,&surface);
    send_flip();
    static u64 convert,wait,submit;
    static unsigned samples;
    convert+=expanded-start; wait+=ready-expanded; submit+=sysGetSystemTime()-ready;
    if(++samples==300){
        pl_event(PL_INFO,"RSX","300 presents avg us expand=%u wait=%u submit=%u",
            (unsigned)(convert/samples),(unsigned)(wait/samples),(unsigned)(submit/samples));
        samples=0;convert=wait=submit=0;
    }
    return 1;
}


static int audio_ok;
static u32 port;
static audioPortConfig acfg;
static u64 block = 1, made;
static unsigned submitted;   /* made: 48 kHz frames written so far */

static int start_audio_port(void) {
    audioPortParam p;
    if(audio_ok)return 0;
    memset(&p,0,sizeof p);
    if (audioInit() != 0) return -1;
    p.numChannels = AUDIO_PORT_2CH;
    p.numBlocks = AUDIO_BLOCK_8;
    p.attrib = AUDIO_PORT_INITLEVEL;
    p.level = 1.0f;
    if (audioPortOpen(&p, &port) != 0) {audioQuit();return -1;}
    if (audioGetPortConfig(port, &acfg) != 0 || acfg.numBlocks!=AUDIO_BLOCK_8 || acfg.channelCount!=2||!acfg.readIndex||!acfg.audioDataStart) {audioPortClose(port);audioQuit();return -1;}
    memset((void*)(u64)acfg.audioDataStart,0,2*AUDIO_BLOCK_SAMPLES*AUDIO_BLOCK_8*sizeof(float));
    block=1;made=0;submitted=0;
    if(audioPortStart(port)!=0){audioPortClose(port);audioQuit();return -1;}
    audio_ok = 1;
    return 0;
}

int lite_audio_start(void){
 if(audio_ok)return 0;
 fox_checkpoint("audio begin",0);
 int rc=start_audio_port();
 fox_checkpoint("audio result",rc);
 return rc;
}

/* fill every block up to the hardware's read position */
extern void sc_pcm_mix(int16_t *,int);
static void audio_pump(void) {
    static Sint16 in[2 * (AUDIO_BLOCK_SAMPLES + 2)];
    u64 hw;
    if (!audio_ok) return;
    hw = (*(volatile u64 *)(u64)acfg.readIndex) % AUDIO_BLOCK_8;
    unsigned limit=AUDIO_BLOCK_8;
    while (block != hw && limit--) {
        float *blk = (float *)(u64)acfg.audioDataStart + 2 * AUDIO_BLOCK_SAMPLES * block;
        u64 from = made * 44100 / 48000, to = (made + AUDIO_BLOCK_SAMPLES) * 44100 / 48000;
        int n = (int)(to - from), i;
        lite_audio_mix(in, n);
        sc_pcm_mix(in,n);
        for (i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
            int s = (int)((made + i) * 44100 / 48000 - from);
            if (s >= n) s = n - 1;
            blk[i * 2] = in[s * 2] / 32768.0f;
            blk[i * 2 + 1] = in[s * 2 + 1] / 32768.0f;
        }
        made += AUDIO_BLOCK_SAMPLES; submitted++;
        block = (block + 1) % AUDIO_BLOCK_8;
    }
}

Uint32 lite_ticks(void) { return (Uint32)(sysGetSystemTime() / 1000); }
void lite_sleep(Uint32 ms) { audio_pump(); usleep(ms * 1000); audio_pump(); }
unsigned lite_audio_submitted(void){return submitted;}
void lite_audio_stop(void){if(audio_ok){audioPortStop(port);audioPortClose(port);audioQuit();audio_ok=0;}}

#include "pad_state.h"
SCPad sc_pad;
void lite_poll(void) {
    static Uint32 buttons;
    static SCPad raw;
    sc_pad=raw;
    static Sint16 lx, ly;
    padInfo2 pi={0};
    padData pd={0};
    sysUtilCheckCallback();
    audio_pump();
    memset(&pi, 0, sizeof pi);
    if (!pad_ok || ioPadGetInfo2(&pi) != 0 || !(pi.port_status[0]&1)) { buttons = 0; lx = ly = 0; sc_pad=(SCPad){0}; }
    if ((pi.port_status[0]&1) && ioPadGetData(0, &pd) == 0 && pd.len >= 8) {   /* len 0: nothing changed */
        sc_pad=(SCPad){
          .lx=(int)pd.ANA_L_H-128,.ly=(int)pd.ANA_L_V-128,
          .rx=(int)pd.ANA_R_H-128,.ry=(int)pd.ANA_R_V-128,
          .cross=!!pd.BTN_CROSS,
          .circle=!!pd.BTN_CIRCLE,
          .square=!!pd.BTN_SQUARE,
          .triangle=!!pd.BTN_TRIANGLE,
          .up=!!pd.BTN_UP,
          .right=!!pd.BTN_RIGHT,
          .down=!!pd.BTN_DOWN,
          .left=!!pd.BTN_LEFT,
          .l1=!!pd.BTN_L1,
          .r1=!!pd.BTN_R1,
          .l2=!!pd.BTN_L2,
          .r2=!!pd.BTN_R2,
          .l3=!!pd.BTN_L3,
          .r3=!!pd.BTN_R3,
          .start=!!pd.BTN_START,
          .select=!!pd.BTN_SELECT,
        };
        buttons = (pd.BTN_CROSS ? 1u << SDL_CONTROLLER_BUTTON_A : 0) |
                  (pd.BTN_CIRCLE ? 1u << SDL_CONTROLLER_BUTTON_B : 0) |
                  (pd.BTN_SQUARE ? 1u << SDL_CONTROLLER_BUTTON_X : 0) |
                  (pd.BTN_TRIANGLE ? 1u << SDL_CONTROLLER_BUTTON_Y : 0) |
                  (pd.BTN_SELECT ? 1u << SDL_CONTROLLER_BUTTON_BACK : 0) |
                  (pd.BTN_START ? 1u << SDL_CONTROLLER_BUTTON_START : 0) |
                  (pd.BTN_L1 ? 1u << SDL_CONTROLLER_BUTTON_LEFTSHOULDER : 0) |
                  (pd.BTN_R1 ? 1u << SDL_CONTROLLER_BUTTON_RIGHTSHOULDER : 0) |
                  (pd.BTN_UP ? 1u << SDL_CONTROLLER_BUTTON_DPAD_UP : 0) |
                  (pd.BTN_DOWN ? 1u << SDL_CONTROLLER_BUTTON_DPAD_DOWN : 0) |
                  (pd.BTN_LEFT ? 1u << SDL_CONTROLLER_BUTTON_DPAD_LEFT : 0) |
                  (pd.BTN_RIGHT ? 1u << SDL_CONTROLLER_BUTTON_DPAD_RIGHT : 0);
        lx = (Sint16)(((int)pd.ANA_L_H - 128) * 256);
        ly = (Sint16)(((int)pd.ANA_L_V - 128) * 256);
    }
    raw=sc_pad;
    if(pilot_block(&sc_pad)){sc_pad=(SCPad){0};buttons=0;lx=ly=0;}
    lite_pad(buttons, lx, ly);
}
