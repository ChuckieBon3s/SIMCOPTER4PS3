#include "ddraw_port.h"
#include "SDL.h"
extern int dd8_display_w,dd8_display_h;
extern uint32_t *sc_video_output;
extern void sc_fps_overlay(uint32_t *,unsigned,unsigned);
extern int sc_rsx_world(const DD8*);
int dd8_present(const DD8 *s){
 int w=dd8_display_w,h=dd8_display_h;
 if(!sc_video_output||w<=0||h<=0||w>1920||h>1080)return -1;
 int rsx=sc_rsx_world(s);
 if(rsx)return rsx<0?-1:0;
 if(dd8_rgb(s,sc_video_output,w,h))return -1;
 extern int sc_in_world;
 sc_fps_overlay(sc_video_output,w,h);
 lite_video_present(sc_video_output,w,h);
 return 0;
}
