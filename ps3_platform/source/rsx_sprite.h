#ifndef SC_RSX_SPRITE_H
#define SC_RSX_SPRITE_H
#include <stdint.h>
#include <string.h>
/* 8x8 cells, 37 glyphs, two color banks. Atlas data lives in RSX memory. */
enum { ATLAS_W=304, ATLAS_H=16, ATLAS_STRIDE=1280, SPRITE_MAX=48 };
typedef struct { unsigned x,y,w,h,u,v; } RSXSprite;
static inline void atlas_build(uint32_t *p,const unsigned char font[37][7]){
 memset(p,0,ATLAS_STRIDE*ATLAS_H);
 for(unsigned bank=0;bank<2;bank++)for(unsigned c=0;c<37;c++)
  for(unsigned y=0;y<7;y++)for(unsigned x=0;x<5;x++)
   if(c==36?(y==6&&x==0):(font[c][y]&(16>>x)))
    p[(bank*8+y)*(ATLAS_STRIDE/4)+c*8+x]=bank?0xff000000u:0xff78ff80u;
}
static inline unsigned sprite_text(const char *s,RSXSprite *out,unsigned cap){
 unsigned n=0;
 for(int shadow=1;shadow>=0;shadow--){
  unsigned x=6+shadow;
  for(const char *p=s;*p;p++){
   if(*p==' '){x+=3;continue;}
   unsigned c=*p>='A'&&*p<='Z'?*p-'A':*p=='.'?36:*p>='0'&&*p<='9'?26+*p-'0':37;
   if(c==37){x+=6;continue;}
   if(n==cap)return n;
   out[n++]=(RSXSprite){x,6+shadow,5,7,c*8,(unsigned)shadow*8};
   x+=*p=='.'?2:6;
  }
 }
 return n;
}
#endif
