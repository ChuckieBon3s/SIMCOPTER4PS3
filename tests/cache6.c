#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "ddraw_port.h"
static struct { DD8 s; int refs,primary; } ds[32];
#define MEM32(a) 400
#define WORLD_W ORIGINAL_WIDTH
#define EXTRA_W ORIGINAL_EXTRA
#define wide_begin old_begin
#define wide_rect old_rect
#define vent old_vent
#define grey_index old_grey
#include REFERENCE_WIDE
#undef WORLD_W
#undef EXTRA_W
#undef wide_begin
#undef wide_rect
#undef vent
#undef grey_index
static int sc_in_world,sc_wide=1;
#include "wide.inc"
void old_expand(const DD8*,uint32_t*);
static unsigned char a[852*480],b[sizeof a];
static uint32_t x[848*480],y[848*480];
int main(void){
 DD8 s,t;
 assert(!dd8_init(&s,a,sizeof a,848,480,852));
 assert(!dd8_init(&t,b,sizeof b,848,480,852));
 ds[0].refs=ds[0].primary=1;
 for(int i=0;i<100;i++){
  memset(a,i,sizeof a);memset(b,i,sizeof b);
  for(int j=0;j<256;j++)ds[0].s.palette[j]=((j+i/3)%256)*0x010101u;
  old_vent(&s);vent(&t);assert(!memcmp(a,b,sizeof a));
  t.w=848-i%8;
  old_expand(&t,x);dd8_expand(&t,y);assert(!memcmp(x,y,t.w*t.h*4));
  t.w=848;
 }
 puts("PASS 100 palette changes/reuses, padded and odd-width rows");
 for(int mode=0;mode<4;mode++){
  int n=mode<2?2000:500;
  clock_t tick=clock();
  for(int i=0;i<n;i++){
   if(mode==0)old_vent(&s);else if(mode==1)vent(&t);
   else if(mode==2)old_expand(&s,x);else dd8_expand(&t,y);
  }
  printf("%s %s %.2f us/call\n",mode%2?"v6":"v5",mode<2?"vent":"expand",1.e6*(clock()-tick)/CLOCKS_PER_SEC/n);
 }
}
