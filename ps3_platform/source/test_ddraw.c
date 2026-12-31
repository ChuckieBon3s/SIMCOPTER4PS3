#include "ddraw_port.h"
#include <assert.h>
#include <stdio.h>
int main(void){uint8_t p[12]={0},q[4]={1,2,3,4};DD8 a,b;assert(!dd8_init(&a,p,sizeof p,3,3,4));assert(!dd8_init(&b,q,sizeof q,2,2,2));assert(!dd8_fill(&a,-1,-1,3,3,9));assert(p[0]==9&&p[1]==9&&p[4]==9&&p[5]==9&&p[2]==0);assert(!dd8_blt(&a,0,0,2,2,&b,0,0,2,2,2));assert(p[0]==1&&p[1]==9&&p[4]==3&&p[5]==4);assert(!dd8_blt(&a,1,0,2,2,&a,0,0,2,2,-1));assert(p[1]==1&&p[2]==9&&p[5]==3&&p[6]==4);uint8_t pal[]={255,128,1,0};assert(!dd8_palette(&a,1,1,pal));uint32_t out[36];assert(!dd8_rgb(&a,out,6,6));assert(out[0]==0xff8001&&out[1]==0xff8001);assert(dd8_palette(&a,255,2,pal)==-1);puts("PASS: fill clipping, keyed blit, overlapping blit, palette, RGB scaling, bounds");}
