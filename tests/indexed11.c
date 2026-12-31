#include "rsx_indexed.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static uint8_t slot[2*1024*1024+128] __attribute__((aligned(128)));
static uint8_t src[1024*1024];
static uint32_t rgb[1024*1024];
int main(void){
 unsigned widths[]={1,127,128,129,320,460,640,848,1024};
 unsigned heights[]={1,3,240,280,480,1024};
 for(unsigned i=0;i<sizeof widths/sizeof *widths;i++)for(unsigned j=0;j<sizeof heights/sizeof *heights;j++){
  unsigned w=widths[i],h=heights[j],pitch=(w+3)&~3;
  DD8 s={.pixels=src,.w=w,.h=h,.pitch=pitch};
  for(unsigned k=0;k<256;k++)s.palette[k]=(k<<16)|((255-k)<<8)|(k^0x55);
  for(unsigned k=0;k<pitch*h;k++)src[k]=(k*53+13)&255;
  memset(slot,0xa5,sizeof slot);unsigned stride=indexed_pack(&s,slot);
  assert(stride%128==0&&stride>=w&&stride*h<=IDX_PAL);
  dd8_expand(&s,rgb);
  uint32_t *p=(uint32_t*)(slot+IDX_PAL);
  for(unsigned y=0;y<h;y++){
   for(unsigned x=0;x<w;x++)assert((p[slot[y*stride+x]]&0xffffff)==rgb[y*w+x]);
   for(unsigned x=w;x<stride;x++)assert(!slot[y*stride+x]);
  }
  for(unsigned k=IDX_HUD;k<IDX_BYTES;k++)assert(slot[k]==0);
  for(unsigned k=IDX_BYTES;k<sizeof slot;k++)assert(slot[k]==0xa5);
 }
 DD8 bad={.pixels=src,.w=1025,.h=480,.pitch=1025};
 assert(!indexed_pack(&bad,slot));bad.w=640;bad.pitch=639;
 assert(!indexed_pack(&bad,slot));assert(!indexed_pack(NULL,slot));
 puts("PASS indexed packing, all 256 colors, padding, 54 dimension pairs and bounds");
}
