#include "rsx_sprite.h"
#include "rsx_indexed.h"
#include "../ps3_platform/src/font.inc"
#include <assert.h>
#include <stdio.h>
static uint32_t atlas[ATLAS_STRIDE*ATLAS_H/4],ref[256*64],got[256*64];
static uint8_t pixels[848*480],slot[2*1024*1024] __attribute__((aligned(128)));
static void compare(const char *s){
 memset(ref,0,sizeof ref);memset(got,0,sizeof got);
 for(int shadow=1;shadow>=0;shadow--){
  unsigned x=6+shadow;
  for(const char *p=s;*p;p++){
   if(*p==' '){x+=3;continue;}
   unsigned c=*p>='A'?*p-'A':*p=='.'?36:26+*p-'0';
   for(unsigned y=0;y<7;y++)for(unsigned j=0;j<5;j++)
    if(c==36?(y==6&&j==0):(font[c][y]&(16>>j)))ref[(y+6+shadow)*256+x+j]=shadow?0xff000000u:0xff78ff80u;
   x+=*p=='.'?2:6;
  }
 }
 RSXSprite r[SPRITE_MAX];unsigned n=sprite_text(s,r,SPRITE_MAX);
 for(unsigned i=0;i<n;i++)for(unsigned y=0;y<r[i].h;y++)for(unsigned x=0;x<r[i].w;x++){
  uint32_t a=atlas[(r[i].v+y)*ATLAS_STRIDE/4+r[i].u+x];
  if(a>>24)got[(r[i].y+y)*256+r[i].x+x]=a;
 }
 assert(!memcmp(ref,got,sizeof got));
}
int main(void){
 atlas_build(atlas,font);
 compare("");compare("FPS 60.0");compare("FPS 240.2");compare("WIDE ON");compare("WIDE OFF");compare("ABCDEFGHIJKLMNOPQRSTUVW"); /* bounded batch, see below */
 DD8 s={.pixels=pixels,.w=848,.h=480,.pitch=848};
 memset(slot,0xa5,sizeof slot);assert(indexed_pack_frame(&s,slot,0)==896);
 for(unsigned i=IDX_HUD;i<IDX_BYTES;i++)assert(slot[i]==0xa5);
 puts("PASS atlas raster comparison and skipped overlay plane writes");
}
