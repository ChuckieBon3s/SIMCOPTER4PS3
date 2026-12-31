#include "movie.h"
#include "movie_queue.h"
#include <stdio.h>
#include <assert.h>
static MovieQueue q;
static uint8_t ref[MQ_FRAMES*4];
static unsigned total;
static void consume(unsigned n){
 int16_t out[512];
 if(n>q.count)n=q.count;
 movie_pull(&q,(uint8_t*)out,4*n,32768,32768);
 for(unsigned i=0;i<2*n;i++)assert(out[i]==(int16_t)(ref[i*2]|ref[i*2+1]<<8));
 memmove(ref,ref+n*4,q.count*4);total+=n;
}
int main(int argc,char**argv){
 assert(argc==3);
 for(int i=1;i<=2;i++){
  SCMovie m;assert(!sc_movie_open(&m,argv[i]));
  unsigned first=0,sound=0;
  while(m.index<m.count){
   assert(sc_movie_indexed(&m)==1&&!m.rgb);
   unsigned n=m.w*m.h;
   if(!first)for(unsigned j=0;j<n;j++){
    uint8_t *p=m.pixels+n+4*m.pixels[j];
    if(p[0]||p[1]||p[2]){first=m.index;break;}
   }
   for(unsigned j=0;j<m.pcm_frames*4;j++)sound|=m.pcm[j];
   if(i==2){
    assert(q.count+m.pcm_frames<=MQ_FRAMES);
    memcpy(ref+q.count*4,m.pcm,m.pcm_frames*4);
    movie_enqueue(&q,m.pcm,m.pcm_frames);
    while(q.count>=235)consume(235);
   }
  }
  printf("INTRO%d frames=%u first visible=%u audio=%d\n",i,m.index,first,!!sound);
  assert(i==1?(!sound&&m.index==202):(sound&&first==204&&m.index==838));
  sc_movie_close(&m);
 }
 consume(q.count);assert(total==838*2205);
 printf("PASS %u stereo PCM frames, including partial pulls and ring wrap\n",total);
}
