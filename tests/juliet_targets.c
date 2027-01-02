#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "portlog.h"
#include "../ps3_platform/source/log_targets.inc"
int main(void){
 const char *paths[]={"usb0","usb1","internal","temp"};
 for(int i=0;i<4;i++){
  assert(juliet_logs(paths));
  pl_event(PL_INFO,"PACE","target test %d",i);
  pl_close();
  char file[80],line[1024];snprintf(file,sizeof file,"%s/runtime.log",paths[i]);
  FILE *f=fopen(file,"r");assert(f);int saved=0;
  while(fgets(line,sizeof line,f))if(strstr(line,"target test"))saved++;
  assert(saved==1);fclose(f);
  if(i==0){
   assert(juliet_logs(paths));pl_close();
   f=fopen("usb0/runtime.log.previous","r");assert(f);fclose(f);
  }
  paths[i]="missing-parent/not-writable";
 }
 assert(!juliet_logs(paths));
 puts("PASS USB000 first, previous run retained, USB001, HDD, tmp and no storage");
}
