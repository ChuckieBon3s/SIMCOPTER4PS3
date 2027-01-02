/* Optional host-only SDL2 window. Keep the console SDL2lite ABI separate. */
#include <dlfcn.h>
static int test_menu,desktop,first_ok,second_ok;
static unsigned polls,desktop_frames;
static void *win,*renderer,*texture;
static struct {
 int (*Init)(uint32_t);
 void (*Quit)(void);
 const char *(*GetError)(void);
 void *(*CreateWindow)(const char*,int,int,int,int,uint32_t);
 void *(*CreateRenderer)(void*,int,uint32_t);
 void *(*CreateTexture)(void*,uint32_t,int,int,int);
 int (*UpdateTexture)(void*,const void*,const void*,int);
 int (*RenderCopy)(void*,void*,const void*,const void*);
 void (*RenderPresent)(void*);
 int (*PollEvent)(void*);
 const uint8_t *(*GetKeyboardState)(int*);
} video;
static int desktop_open(void){
 void *lib=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);
 if(!lib){fprintf(stderr,"%s\n",dlerror());return 0;}
#define LOAD(name) if(!(video.name=dlsym(lib,"SDL_" #name)))return 0
 LOAD(Init);LOAD(Quit);LOAD(GetError);LOAD(CreateWindow);LOAD(CreateRenderer);
 LOAD(CreateTexture);LOAD(UpdateTexture);LOAD(RenderCopy);LOAD(RenderPresent);
 LOAD(PollEvent);LOAD(GetKeyboardState);
#undef LOAD
 if(video.Init(0x20))goto fail;
 atexit(video.Quit);
 win=video.CreateWindow("SimCopter | Widescreen",0x2fff0000,0x2fff0000,1280,720,4);
 if(!win||!(renderer=video.CreateRenderer(win,-1,0)))goto fail;
 texture=video.CreateTexture(renderer,0x16161804,1,1280,720); /* SDL_PIXELFORMAT_RGB888 */
 if(!texture)goto fail;
 return desktop=1;
fail:
 fprintf(stderr,"SDL2 video failed %s\n",video.GetError());return 0;
}
static unsigned lamp(DD8 *s,int cy){
 unsigned total=0;
 for(int y=cy-10;y<=cy+10;y++)for(int x=358;x<=378;x++){
  unsigned rgb=s->palette[s->pixels[y*s->pitch+x]];
  total+=(rgb&255)+((rgb>>8)&255)+((rgb>>16)&255);
 }
 return total;
}
static void menu_poll(void){
 const char *probe=getenv("SC_TRY_GAME");
 if(probe&&gdi_drawn>=5){
  uint32_t h_probe=windows[0].handle;
  ++polls;
  if(!strcmp(probe,"back")){if(polls==6||polls==9)pad_apply(h_probe,&(SCPad){.circle=polls==6});if(polls>120)stop("END TEST",0);return;}
  if(getenv("SC_TOGGLE_WIDE")&&(polls==1||polls==2||polls==3))
   pad_apply(h_probe,&(SCPad){.l2=polls!=3,.r2=polls!=3,.cross=polls!=3});
  if(polls==6||polls==9){
   pl_event(PL_INFO,"PROBE","%s poll=%u",probe,polls);
   pad_apply(windows[0].handle,&(SCPad){.cross=polls==6&&!strcmp(probe,"enter"),.square=polls==6&&!strcmp(probe,"space")});
  }
  if(polls==40)dump_primary("full/hostlogs/career.ppm");
  if((polls==45||polls==48)&&getenv("SC_CONFIRM"))pad_apply(windows[0].handle,&(SCPad){.cross=polls==45});
  /* Additional career clips can keep the game in the movie loop for hundreds of polls. */
  if(polls==139 && getenv("SC_WAIT_WORLD") && !sc_in_world){--polls;return;}
  if(polls==140){dump_primary("full/hostlogs/base.ppm");pad_apply(h_probe,&(SCPad){.select=1});}
  if(polls==143)pad_apply(h_probe,&(SCPad){.triangle=1});
  if(polls==148)pad_apply(h_probe,&(SCPad){0});
  static uint64_t lift_time;
  if(polls==180)lift_time=usec();
  if(polls==180){dump_primary("full/hostlogs/board.ppm");pad_apply(h_probe,&(SCPad){.r2=1});}
  if(polls==450)dump_primary("full/hostlogs/rotor.ppm");
  int timed=getenv("SC_TIMED")!=NULL;
  int finish=polls>=760&&(!timed||(lift_time&&usec()-lift_time>=16000000ull));
  if(finish)printf("Probe polls=%u collective_us=%llu\n",polls,(unsigned long long)(usec()-lift_time));
  if(finish){DD8 *s=gdi_surface(SCREEN_DC); static uint32_t frame[1280*720];if(!s||dd8_rgb(s,frame,1280,720))stop("FRAME CAPTURE",0);sc_fps_overlay(frame,1280,720);FILE *out=fopen("full/hostlogs/output.ppm","wb");if(!out)stop("OUTPUT FILE",0);fprintf(out,"P6\n1280 720\n255\n");for(unsigned i=0;i<1280*720;i++){fputc(frame[i]>>16,out);fputc(frame[i]>>8,out);fputc(frame[i],out);}fclose(out);printf("World FPS tenths=%u valid=%d\n",meter.tenths,meter.valid);}
  if(finish){dump_primary("full/hostlogs/air.ppm");stop("GAME PROBE",g_cur_func);}
  return;
 }
 if(!test_menu&&!desktop)return;
 uint32_t h=windows[0].handle;
 if(desktop){
  union {uint32_t type;uint64_t align;unsigned char bytes[128];} event;
  while(video.PollEvent(&event))if(event.type==0x100)stop("WINDOW CLOSED",0);
  if(!test_menu){
   int n=0;const uint8_t *keys=video.GetKeyboardState(&n);
   if(keys&&n>82){
    if(keys[67])stop("WINDOW CLOSED",0); /* F10 */
    if(gdi_drawn>=5)pad_apply(h,&(SCPad){.down=keys[81],.up=keys[82],.left=keys[80],.right=keys[79],.square=keys[44],.cross=keys[40]||keys[8],.circle=keys[41]||keys[23],.start=keys[41],.select=keys[43],.r2=keys[20],.l2=keys[26],.ly=keys[82]?-100:keys[81]?100:0,.rx=keys[80]?-100:keys[79]?100:0,.lx=keys[4]?-100:keys[22]?100:0});
   }
  }
 }
 DD8 *s=gdi_surface(SCREEN_DC);
 if(gdi_drawn<5||!s||(s->w!=640&&s->w!=WORLD_W)||s->h!=480)return;
 if(desktop){
  static uint32_t rgb[1280*720];
  if(dd8_rgb(s,rgb,1280,720))stop("SDL conversion",0);
  sc_fps_overlay(rgb,1280,720);
  if(video.UpdateTexture(texture,NULL,rgb,1280*4)||
     video.RenderCopy(renderer,texture,NULL,NULL))stop("SDL rendering",0);
  video.RenderPresent(renderer);desktop_frames++;
 }
 if(!test_menu)return;
 ++polls;
 if(polls==6||polls==16){
  unsigned a=lamp(s,87),b=lamp(s,151);
  printf("Poll %u lamp brightness %u %u\n",polls,a,b);
  if(polls==6){
   first_ok=a>b+25000&&dump_primary("full/hostlogs/menu.ppm")>64;
   pad_apply(h,&(SCPad){.down=1});
  }else{
   second_ok=b>a+25000&&dump_primary("full/hostlogs/menu-down.ppm")>64;
   stop("MENU CHECK",g_cur_func);
  }
 }
 if(polls==10)pad_apply(h,&(SCPad){0});
}
