#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "font.inc"
static unsigned reports,mean,observed_peak,observed_late;
#define PL_INFO 1
#define pl_event(level,tag,fmt,a,b,c) do{reports++;mean=a;observed_peak=b;observed_late=c;}while(0)
#include "fps.inc"
static uint32_t image[1280*720];
int main(void){
 uint64_t t=100000;
 for(unsigned i=0;i<=300;i++){
  meter.pending=1;
  fps_sample(t);
  for(unsigned j=0;j<5;j++)fps_sample(t+j);
  t+=i==299?33000:16000;
 }
 assert(reports==1 && mean==16056 && observed_peak==33000 && observed_late==1);
 assert(meter.valid);
 sc_fps_overlay(image,1280,720);
 unsigned ink=0;
 for(int y=0;y<720;y++)for(int x=0;x<1280;x++)
  if(image[y*1280+x]){
   assert(x>=12&&x<140&&y>=12&&y<28);
   ink++;
  }
 assert(ink);
 for(unsigned i=0;i<300;i++){
  meter.pending=1;
  fps_sample(t);
  t+=16000;
 }
 assert(reports==2 && observed_peak==16000 && observed_late==0 && mean==16000);
 puts("PASS 600 frame intervals, repeated presents, late frame, reset and 720p overlay");
}
