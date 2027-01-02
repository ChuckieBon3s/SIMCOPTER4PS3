/* One guest UI thread. Only the thread executing the guest may modify this queue. */
#ifndef HOST_TEST
#include "SDL.h"
#endif
enum { MQ_CAP=256, MQ_QUIT=18, MQ_DOWN=256, MQ_UP=257, MQ_CHAR=258 };
typedef struct { uint32_t hwnd,id,wp,lp,time; } GuestMessage;
static GuestMessage mq[MQ_CAP];
static unsigned mq_count, mq_quitting;
static uint32_t mq_exit;
static unsigned char mq_held[256],mq_pressed[256],mq_state[256];

static int mq_post(uint32_t h,uint32_t id,uint32_t w,uint32_t l){
 if(mq_count==MQ_CAP)return 0;
 mq[mq_count++]=(GuestMessage){h,id,w,l,(uint32_t)(usec()/1000)};
 return 1;
}
static void mq_key(uint32_t h,unsigned key,unsigned scan,int down){
 unsigned flags=down?0:0xc0000000u;
 if(key>=256||!mq_post(h,down?MQ_DOWN:MQ_UP,key,flags|(scan<<16)|1))return;
 mq_held[key]=down;
 if(down)mq_pressed[key]=1;
}
#include "controls.inc"
static void mq_pump(void){
 timer_pump();
#ifndef HOST_TEST
 SDL_Event e;
 uint32_t h=window_slot(focus)>=0?focus:windows[0].handle;
 for(unsigned i=0;i<32 && mq_count<MQ_CAP && SDL_PollEvent(&e);i++){
  if(e.type==SDL_QUIT)stop("USER EXIT",0);
 }
 if(sc_pad.select&&sc_pad.start)stop("USER EXIT",0);
 extern void pilot_open(void);
 static int triangle;
 if(gdi_drawn>=5&&!flight_mode&&!sc_in_world&&sc_pad.triangle&&!triangle)pilot_open();
 triangle=sc_pad.triangle;
 if(gdi_drawn>=5)pad_apply(h,&sc_pad);
#endif
}
static int mq_matches(uint32_t h,uint32_t filter){
 if(!filter)return 1;
 if(filter==~0u)return !h;
 for(unsigned i=0;i<16&&h;i++){
  if(h==filter)return 1;
  int slot=window_slot(h);
  if(slot<0 || !(windows[slot].style&0x40000000u))break;
  h=windows[slot].parent;
 }
 return 0;
}
static int mq_peek(uint32_t dst,uint32_t filter,uint32_t lo,uint32_t hi,uint32_t flags){
 mq_pump();
 unsigned i;
 for(i=0;i<mq_count;i++){
  if(mq[i].id==MQ_QUIT)break;
  if(!mq_matches(mq[i].hwnd,filter))continue;
  if((lo||hi)&&(mq[i].id<lo||mq[i].id>hi))continue;
  break;
 }
 if(i==mq_count&&!mq_quitting)return 0;
 GuestMessage m=i<mq_count?mq[i]:(GuestMessage){0,MQ_QUIT,mq_exit,0,(uint32_t)(usec()/1000)};
 /* x86 MSG has seven little-endian DWORDs, including the two POINT coordinates. */
 hle_bounded_ptr(dst,28);
 MEM32(dst)=m.hwnd;MEM32(dst+4)=m.id;MEM32(dst+8)=m.wp;MEM32(dst+12)=m.lp;
 MEM32(dst+16)=m.time;MEM32(dst+20)=0;MEM32(dst+24)=0;
 if(flags&1){
  if(i==mq_count)mq_quitting=0;
  else{
   if((m.id==MQ_DOWN||m.id==MQ_UP)&&m.wp<256)mq_state[m.wp]=m.id==MQ_DOWN;
   --mq_count;
   memmove(mq+i,mq+i+1,(mq_count-i)*sizeof *mq);
  }
 }
 return 1;
}
static uint32_t mq_translate(uint32_t p){
 hle_bounded_ptr(p,28);
 uint32_t id=MEM32(p+4),k=MEM32(p+8);
 if(id==MQ_UP)return 1;
 if(id!=MQ_DOWN)return 0;
 if(k>='A'&&k<='Z')k+=mq_state[16]?0:32;
 else if(!((k>='0'&&k<='9')||k==8||k==9||k==13||k==27||k==32))return 1;
 return mq_post(MEM32(p),MQ_CHAR,k,MEM32(p+12));
}
static uint32_t mq_send(uint32_t h,uint32_t id,uint32_t w,uint32_t l){
 int i=window_slot(h);
 if(i<0||!windows[i].proc||id==MQ_QUIT)return 0;
 return window_callback(windows[i].proc,h,id,w,l);
}
