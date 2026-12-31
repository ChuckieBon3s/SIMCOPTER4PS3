#include "ddraw_port.h"
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
int old_blt(DD8*,int,int,int,int,const DD8*,int,int,int,int,int);
int old_rgb(const DD8*,uint32_t*,unsigned,unsigned);
static uint8_t pa[848*480],pb[sizeof pa],src[sizeof pa];
static uint32_t out[1920*1080],ref[1920*1080];
int main(void){
 DD8 a,b,s;
 dd8_init(&a,pa,sizeof pa,848,480,848);
 dd8_init(&b,pb,sizeof pb,848,480,848);
 dd8_init(&s,src,sizeof src,848,480,848);
 for(int i=0;i<sizeof src;i++)src[i]=rand();
 for(int k=0;k<500;k++){
  int x=rand()%950-80,y=rand()%540-50,sw=rand()%220+1,sh=rand()%170+1;
  int w=k%2?sw:rand()%350+1,h=k%2?sh:rand()%270+1;
  int sx=rand()%(848-sw),sy=rand()%(480-sh),key=k%3?-1:9;
  int same=k%5==0;
  assert(!dd8_blt(&a,x,y,w,h,same?&a:&s,sx,sy,sw,sh,key));
  assert(!old_blt(&b,x,y,w,h,same?&b:&s,sx,sy,sw,sh,key));
  assert(!memcmp(pa,pb,sizeof pa));
 }
 unsigned dims[][2]={{848,480},{1280,720},{1920,1080},{720,480},{513,377}};
 for(int i=0;i<5;i++){
  unsigned w=dims[i][0],h=dims[i][1];
  assert(!old_rgb(&a,ref,w,h)&&!dd8_rgb(&a,out,w,h));
  assert(!memcmp(out,ref,w*h*4));
 }
 puts("PASS 500 differential blits and five CPU output sizes");
 for(int mode=0;mode<3;mode++){
  clock_t t=clock();
  for(int j=0;j<100;j++){
   if(!mode){old_blt(&a,0,0,848,480,&s,0,0,848,480,-1);old_rgb(&a,out,1280,720);}
   else {dd8_blt(&a,0,0,848,480,&s,0,0,848,480,-1);
    if(mode==1)dd8_rgb(&a,out,1280,720);else dd8_expand(&a,out);}
  }
  printf("%s %.3f ms CPU/frame, host only, no GPU or flip\n",mode==0?"old CPU":mode==1?"new CPU":"new before RSX",1000.*(clock()-t)/CLOCKS_PER_SEC/100);
 }
}
