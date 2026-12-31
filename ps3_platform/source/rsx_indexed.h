#ifndef RSX_INDEXED_H
#define RSX_INDEXED_H
/* Generic 8-bit frame upload layout. No guest memory is mapped directly. */
#include "ddraw_port.h"
#include <string.h>
enum { IDX_LIMIT_W=1024, IDX_LIMIT_H=1024, IDX_PAL=1024*1024,
       IDX_HUD=IDX_PAL+1024, IDX_HUD_W=256, IDX_HUD_H=64,
       IDX_BYTES=IDX_HUD+IDX_HUD_W*IDX_HUD_H*4 };
static inline unsigned indexed_pack_frame(const DD8 *s, uint8_t *out,int clear_hud){
 if(!s||!s->pixels||!out||!s->w||!s->h||s->w>IDX_LIMIT_W||s->h>IDX_LIMIT_H||s->pitch<s->w)return 0;
 unsigned stride=(s->w+127u)&~127u;
 for(unsigned y=0;y<s->h;y++){
  memcpy(out+y*stride,s->pixels+y*s->pitch,s->w);
  memset(out+y*stride+s->w,0,stride-s->w);
 }
 uint32_t *palette=(uint32_t*)(out+IDX_PAL);
 for(unsigned i=0;i<256;i++)palette[i]=0xff000000u|(s->palette[i]&0xffffffu);
 if(clear_hud)memset(out+IDX_HUD,0,IDX_HUD_W*IDX_HUD_H*4);
 return stride;
}
static inline unsigned indexed_pack(const DD8 *s,uint8_t *out){return indexed_pack_frame(s,out,1);}
#endif
