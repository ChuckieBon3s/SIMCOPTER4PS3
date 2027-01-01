#include "portlog.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
int main(void){
 assert(pl_open("testlogs","SCPC00403 Alpha 4 Charlie"));
 pl_stage("before wrap");
 for(unsigned i=1;i<=4096;i++)pl_record(1,i,42,0);
 pl_stage("after wrap");
 assert(pl_watchdog_start(100));
 usleep(400000);
 pl_close();
 FILE *f=fopen("testlogs/recent_trace.log","r");assert(f);
 char line[256];unsigned n=0,i;
 while(fgets(line,sizeof line,f)){
  if(sscanf(line,"%u ",&i)!=1)continue;
  ++n;assert(i==(n<=256?n:n+1792));
 }
 fclose(f);assert(n==2304);
 f=fopen("testlogs/watchdog.log","r");assert(f);
 int seen=0;
 while(fgets(line,sizeof line,f))if(strstr(line,"stage=after wrap"))seen=1;
 fclose(f);assert(seen);puts("PASS Charlie early events, rolling trace and watchdog warning");
}
