#include "ddraw_port.h"
#include <stdlib.h>
#include <string.h>
int dd8_init(DD8*s,uint8_t*p,size_t n,unsigned w,unsigned h,unsigned pitch){if(!s||!p||!w||!h||w>4096||h>4096||pitch<w||pitch>n/h)return -1;memset(s,0,sizeof *s);s->pixels=p;s->w=w;s->h=h;s->pitch=pitch;for(unsigned i=0;i<256;i++)s->palette[i]=i*0x10101u;return 0;}
int dd8_palette(DD8*s,unsigned first,unsigned n,const uint8_t*p){if(!s||!p||first>256||n>256-first)return -1;for(unsigned i=0;i<n;i++,p+=4)s->palette[first+i]=((uint32_t)p[0]<<16)|((uint32_t)p[1]<<8)|p[2];return 0;}
/* Intersect a destination axis in 64 bits before computing any pointers. */
static int clip(int start,int count,unsigned limit,int *lo,int *hi){
    int64_t a=start,b=a+count;
    if(a<0)a=0;
    if(b>limit)b=limit;
    if(b<=a)return 0;
    *lo=(int)a; *hi=(int)b;
    return 1;
}
int dd8_fill(DD8*s,int x,int y,int w,int h,uint8_t c){
    int l,r,t,b;
    if(!s||w<0||h<0||w>4096||h>4096)return -1;
    if(!clip(x,w,s->w,&l,&r)||!clip(y,h,s->h,&t,&b))return 0;
    for(int row=t;row<b;row++)memset(s->pixels+(size_t)row*s->pitch+l,c,r-l);
    return 0;
}
int dd8_blt(DD8*d,int x,int y,int w,int h,const DD8*s,int sx,int sy,int sw,int sh,int key){
    if(!d||!s||w<=0||h<=0||sw<=0||sh<=0||w>4096||h>4096||sx<0||sy<0||
       (uint64_t)sx+sw>s->w||(uint64_t)sy+sh>s->h||key>255||key< -1)return -1;
    int l,r,t,b;
    if(!clip(x,w,d->w,&l,&r)||!clip(y,h,d->h,&t,&b))return 0;
    unsigned stride=s->pitch;
    const uint8_t *src=s->pixels+(size_t)sy*stride+sx;
    uint8_t *dst=d->pixels+(size_t)t*d->pitch+l,*copy=NULL;
    /* Preserve snapshot semantics for overlapping scaled/keyed rectangles. */
    if((uintptr_t)src<(uintptr_t)(dst+(size_t)(b-t-1)*d->pitch+(r-l)) &&
       (uintptr_t)dst<(uintptr_t)(src+(size_t)(sh-1)*stride+sw)){
        if(src==dst&&stride==d->pitch&&x==l&&y==t&&sw==w&&sh==h)return 0;
        copy=malloc((size_t)sw*sh);
        if(!copy)return -1;
        for(int j=0;j<sh;j++)memcpy(copy+(size_t)j*sw,src+(size_t)j*stride,sw);
        stride=sw;src=copy;
    }
    /* Unscaled opaque rectangles need no per-row division. The alias
       check above has already snapshotted any overlapping source. */
    if(w==sw && h==sh && key<0){
        const uint8_t *in=src+(size_t)(t-y)*stride+(l-x);
        size_t bytes=r-l;
        if(bytes==stride && bytes==d->pitch)
            memcpy(dst,in,bytes*(b-t));
        else for(int i=0;i<b-t;i++)
            memcpy(dst+(size_t)i*d->pitch,in+(size_t)i*stride,bytes);
        free(copy);
        return 0;
    }
    uint16_t column[4096];
    if(w!=sw)for(int j=l;j<r;j++)column[j-l]=(j-x)*sw/w;
    for(int i=t;i<b;i++){
        const uint8_t *row=src+(size_t)((i-y)*sh/h)*stride;
        uint8_t *out=dst+(size_t)(i-t)*d->pitch;
        if(w==sw&&key<0){memcpy(out,row+(l-x),r-l);continue;}
        for(int j=0;j<r-l;j++){
            uint8_t v=row[w==sw?j+(l-x):column[j]];
            if(v!=key)out[j]=v;
        }
    }
    free(copy);return 0;
}
/* Expand at game resolution. The RSX does all display-size resampling. */
void dd8_expand(const DD8*s,uint32_t*out){
    for(unsigned y=0;y<s->h;y++){
        const uint8_t *row=s->pixels+(size_t)y*s->pitch;
        unsigned x=0;
        for(;x+4<=s->w;x+=4){
            uint32_t a=s->palette[row[x]],b=s->palette[row[x+1]];
            uint32_t c=s->palette[row[x+2]],d=s->palette[row[x+3]];
            out[0]=a;out[1]=b;out[2]=c;out[3]=d;out+=4;
        }
        for(;x<s->w;x++)*out++=s->palette[row[x]];
    }
}
int dd8_rgb(const DD8*s,uint32_t*out,unsigned w,unsigned h){
    if(!s||!out||!w||!h||w>4096||h>4096)return -1;
    if(w==s->w&&h==s->h){dd8_expand(s,out);return 0;}
    unsigned dw=w,dh=w*s->h/s->w;
    if(dh>h){dh=h;dw=h*s->w/s->h;}
    if(!dw||!dh)return -1;
    unsigned left=(w-dw)/2,top=(h-dh)/2;
    uint16_t column[4096];
    for(unsigned x=0;x<dw;x++)column[x]=x*s->w/dw;
    memset(out,0,(size_t)top*w*4);
    for(unsigned y=0;y<dh;y++){
        uint32_t *dst=out+(size_t)(top+y)*w;
        unsigned sy=y*s->h/dh;
        if(y&&sy==(y-1)*s->h/dh){memcpy(dst,dst-w,w*4);continue;}
        const uint8_t *row=s->pixels+(size_t)sy*s->pitch;
        memset(dst,0,left*4);
        for(unsigned x=0;x<dw;x++)dst[left+x]=s->palette[row[column[x]]];
        memset(dst+left+dw,0,(w-dw-left)*4);
    }
    memset(out+(size_t)(top+dh)*w,0,(size_t)(h-top-dh)*w*4);
    return 0;
}
