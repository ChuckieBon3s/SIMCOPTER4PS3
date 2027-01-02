/* Retail Smacker stdcall subset, SCV1 prepared assets. */
#include "movie.h"
#ifndef HOST_TEST
#include "SDL.h"
#endif
static struct {SCMovie m;uint32_t volume,pan,guest,x,y,pitch,height,dst;uint64_t start;int decoded,intro;unsigned shown,hidden;uint64_t wait_sum,wait_peak;} streams[8];
static unsigned active_movie;
#define sm (streams[active_movie])
static void select_movie(uint32_t handle){
 for(unsigned i=0;i<8;i++)if(streams[i].guest==handle){active_movie=i;return;}
}
#ifndef HOST_TEST
#include "movie_queue.h"
static SDL_AudioDeviceID smdev;
static unsigned smaudio;
static MovieQueue smq;
static void sm_audio(void *unused,Uint8 *out,int len){
 (void)unused;
 if(len>0)movie_pull(&smq,out,(unsigned)len,streams[smaudio].volume,streams[smaudio].pan);
}
#endif
static uint32_t sm_open(uint32_t name){char path[1024];select_movie(0);if(sm.guest||!map_path(name,path,sizeof path))return 0;char *ext=strrchr(path,'.');if(!ext||strcasecmp(ext,".SMK"))return 0;strcpy(ext,".scv");if(sc_movie_open(&sm.m,path)){pl_event(PL_ERROR,"SMACK","prepared movie missing %s",path);return 0;}const char *leaf=strrchr(path,'/');
leaf=leaf?leaf+1:path;
sm.intro=!strcasecmp(leaf,"INTRO1.scv")?1:!strcasecmp(leaf,"INTRO2.scv")?2:0;
pl_event(PL_INFO,"STREAM","%s ahead=%u source=%u/%u",leaf,!!sm.m.ahead,sm.m.num,sm.m.den);
sm.volume=sm.pan=32768;sm.guest=allocate(0x400,8);if(!sm.guest){sc_movie_close(&sm.m);return 0;}MEM32(sm.guest+4)=sm.m.w;MEM32(sm.guest+8)=sm.m.h;MEM32(sm.guest+12)=sm.m.count;MEM32(sm.guest+16)=1000ull*sm.m.den/sm.m.num;MEM32(sm.guest+0x374)=0;sm.start=usec();
#ifndef HOST_TEST
#endif
return sm.guest;}
static void sm_copy(void){if(!sm.decoded||!sm.dst)return;uint32_t w=sm.m.w,h=sm.m.h;if(sm.x>sm.pitch||w>sm.pitch-sm.x||sm.y>sm.height||h>sm.height-sm.y)return;uint8_t *dst=hle_bounded_ptr(sm.dst,(uint64_t)sm.pitch*sm.height);for(uint32_t y=0;y<h;y++)memcpy(dst+(size_t)(y+sm.y)*sm.pitch+sm.x,sm.m.pixels+(size_t)y*w,w);}
static void sm_frame(void){if(!sm.decoded){if(!sm.m.index)sm.start=usec();uint64_t begin=usec();
 if(sc_movie_indexed(&sm.m)!=1)return;
 uint64_t cost=usec()-begin;sm.wait_sum+=cost;
 if(cost>sm.wait_peak)sm.wait_peak=cost;
 if(!(sm.m.index%60)){
  pl_event(PL_INFO,"STREAM","intro=%d frame=%u read_mean_us=%llu read_max_us=%llu",sm.intro,sm.m.index,(unsigned long long)(sm.wait_sum/60),(unsigned long long)sm.wait_peak);
  sm.wait_sum=sm.wait_peak=0;
 }
 sm.decoded=1;MEM32(sm.guest+0x68)=1;uint8_t *p=sm.m.pixels+(size_t)sm.m.w*sm.m.h;for(unsigned i=0;i<256;i++){MEM8(sm.guest+0x6c+i*3)=p[i*4+2];MEM8(sm.guest+0x6d+i*3)=p[i*4+1];MEM8(sm.guest+0x6e + i*3)=p[i*4];}
#ifndef HOST_TEST
/* INTRO1 is silent. INTRO2 owns the soundtrack even during its black leader. */
if(sm.intro!=1){
if(!smdev){SDL_AudioSpec spec={0};spec.freq=44100;spec.channels=2;spec.format=AUDIO_S16SYS;spec.samples=512;spec.callback=sm_audio;smdev=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
}
if(smdev){
 if(smaudio!=active_movie)smq.pos=smq.count=0;
 smaudio=active_movie;
 movie_enqueue(&smq,sm.m.pcm,sm.m.pcm_frames);
 SDL_PauseAudioDevice(smdev,0);
}
}
#endif
}sm_copy();}
static void sm_close(void){
 if(sm.intro)pl_event(PL_INFO,"MOVIE","intro=%d decoded=%u presented=%u hidden=%u",
                     sm.intro,sm.m.index,sm.shown,sm.hidden);
#ifndef HOST_TEST
if(smdev&&active_movie==smaudio){SDL_CloseAudioDevice(smdev);smdev=0;smq.pos=smq.count=0;}
#endif
sc_movie_close(&sm.m);memset(&sm,0,sizeof sm);}
