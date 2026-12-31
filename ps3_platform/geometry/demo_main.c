#include "geometry.h"
#include "SDL.h"
#include "portlog.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <lv2/systime.h>
extern int geometry_upload(const GeoMesh*,const uint32_t*);
extern int geometry_present(const GeoMatrix*);
extern unsigned lite_audio_submitted(void);
void frame_stage(unsigned a,unsigned b,const char *name){(void)a;(void)b;(void)name;}
void sc_pcm_mix(int16_t *p,int n){(void)p;(void)n;}
void sc_fps_overlay(uint32_t *p,unsigned w,unsigned h){(void)p;(void)w;(void)h;}
void sc_rgba_overlay(uint32_t *p,unsigned w,unsigned h){(void)p;(void)w;(void)h;}
int sc_overlay_label(char label[24]){label[0]=0;return 0;}
int sc_wide,sc_in_world;
#define ROOT "/dev_hdd0/game/RSXG00013/USRDIR/"
int main(void){
 mkdir(ROOT "logs",0755);pl_open(ROOT "logs","RSX geometry test 13");
 int w,h;
 if(lite_video_init(&w,&h)){pl_event(PL_ERROR,"GEOMETRY","video init failed");pl_close();return 1;}
 unsigned side=32;
 GeoMesh mesh={.cap=(side*side+1)*36};
 mesh.v=malloc(mesh.cap*sizeof *mesh.v);
 uint32_t pixels[GEOM_TEX_W*GEOM_TEX_H];
 geo_texture(pixels);
 if(!mesh.v||!geo_demo(&mesh,side)||!geometry_upload(&mesh,pixels)){
  pl_event(PL_ERROR,"GEOMETRY","initial mesh failed");free(mesh.v);pl_close();return 1;
 }
 unsigned triangles=mesh.count/3;free(mesh.v);
 uint64_t start=sysGetSystemTime(),window=start;unsigned frames=0;int quitting=0;
 while(!quitting){
  SDL_Event e;while(SDL_PollEvent(&e)){
   if(e.type==SDL_QUIT||(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_START))quitting=1;
  }
  if(quitting)break;
  float angle=(float)((sysGetSystemTime()-start)%30000000ull)*6.28318531f/30000000.f;
  GeoMatrix m;geo_camera(&m,cosf(angle)*105,72,sinf(angle)*105,0,0,0,(float)w/h,.5f,500);
  if(!geometry_present(&m)){pl_event(PL_ERROR,"GEOMETRY","frame failed");break;}
  frames++;uint64_t now=sysGetSystemTime(),dt=now-window;
  if(dt>=1000000ull){pl_event(PL_INFO,"GEOMETRY","frames=%u fps_tenths=%u tris=%u",frames,(unsigned)(frames*10000000ull/dt),triangles);frames=0;window=now;}
 }
 pl_close();return 0;
}
