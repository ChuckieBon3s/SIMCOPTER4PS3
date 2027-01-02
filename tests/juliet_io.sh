#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
p=ps3_platform/source
cat >"$t/verify.c" <<'C'
#include "movie.h"
#include <assert.h>
#include <string.h>
int main(int argc,char **argv){
 for(int i=1;i<argc;i++){
  SCMovie m;assert(!sc_movie_open(&m,argv[i])&&m.ahead);
  sc_movie_close(&m);
  assert(!sc_movie_open(&m,argv[i])&&m.ahead);
  while(sc_movie_indexed(&m)==1){
   fwrite(m.pixels,1,m.w*m.h+1024,stdout);
   fwrite(m.pcm,4,m.pcm_frames,stdout);
  }
  assert(m.index==m.count);sc_movie_close(&m);
 }
}
C
gcc -O2 -pthread -DSC_TEST_AHEAD -I"$p" "$t/verify.c" "$p/movie.c" -o "$t/verify"
for f in build/full/pkg/USRDIR/game/SIMCOPTER/SMK/{INTRO1,INTRO2,MENUSKY}.scv;do
 timeout 45 "$t/verify" "$f" >"$t/out"
 cmp -i 24:0 "$f" "$t/out"
 echo "PASS $f all indexed frames, palettes and PCM"
done
