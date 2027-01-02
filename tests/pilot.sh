#!/bin/bash
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cd "$d"
cat >mock.c <<'C'
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint16_t u16;
typedef uint64_t u64;
typedef int sys_mem_container_t;
typedef struct{int allowedPanels,firstViewPanel,prohibitFlags;} oskParam;
typedef struct{u16 *message,*startText;int maxLength;} oskInputFieldInfo;
typedef struct{int res,len;u16 *str;} oskCallbackReturnParam;
enum {OSK_OK,OSK_CANCELED,SYSUTIL_OSK_LOADED,SYSUTIL_OSK_DONE,SYSUTIL_OSK_UNLOADED,OSK_PANEL_TYPE_ENGLISH,OSK_PROHIBIT_RETURN};
static int fail,alive;
#define sysMemContainerCreate(m,n) (++alive,0)
#define sysMemContainerDestroy(m) (--alive,0)
#define oskLoadAsync(m,p,f) fail
#define oskUnloadAsync(r) 0
#define oskAbort() ((void)0)
#define pl_event(...) ((void)0)
C
sed -e '/^#include </d' -e 's|/dev_hdd0/game/SCPJ00410/USRDIR/||' "$root/ps3_platform/source/pilot.inc" >>mock.c
cat >>mock.c <<'C'
int main(void){
 SCPad neutral={0},press={.cross=1};
 for(int i=0;i<4;i++){
  fail=i==3;
  pilot_open();pilot_open();
  assert(pilot_block(&press));
  if(!fail){
   assert(alive==1);
   if(i)assert(initial[0]=='A'&&initial[15]=='P');
   pilot_event(SYSUTIL_OSK_LOADED);
   pilot_event(SYSUTIL_OSK_DONE);
   reply.res=i==1?OSK_CANCELED:OSK_OK;
   for(int j=0;j<16;j++)entered[j]=i==0?'A'+j:i==1?'Q':' ';
   pilot_event(SYSUTIL_OSK_UNLOADED);
  }
  assert(!alive&&pilot_block(&press)&&pilot_block(&neutral)&&!pilot_block(&press));
 }
 puts("PASS mock keyboard save, prefill, cancel, blank, load failure and button isolation");
}
C
gcc -I"$root/ps3_platform/source" mock.c -o mock
./mock
