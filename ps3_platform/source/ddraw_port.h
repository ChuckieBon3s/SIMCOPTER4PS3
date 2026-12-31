#ifndef DDRAW_PORT_H
#define DDRAW_PORT_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint8_t *pixels; unsigned w,h,pitch; uint32_t palette[256];} DD8;
int dd8_init(DD8*,uint8_t*,size_t,unsigned,unsigned,unsigned);
int dd8_palette(DD8*,unsigned,unsigned,const uint8_t*);
int dd8_fill(DD8*,int,int,int,int,uint8_t);
int dd8_blt(DD8*,int,int,int,int,const DD8*,int,int,int,int,int);
int dd8_rgb(const DD8*,uint32_t*,unsigned,unsigned);
void dd8_expand(const DD8*,uint32_t*);
int dd8_present(const DD8*);
#endif
