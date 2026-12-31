#ifndef SC_MOVIE_QUEUE_H
#define SC_MOVIE_QUEUE_H
#include <stdint.h>
#include <string.h>
/* SDL2lite pumps audio on the same thread as SmackDoFrame. Keep partial
   blocks between calls. Discard oldest samples if decoding outruns playback. */
enum { MQ_FRAMES=8192 };
typedef struct { uint8_t data[4*MQ_FRAMES]; unsigned pos,count; } MovieQueue;
static inline void movie_enqueue(MovieQueue *q,const uint8_t *src,unsigned n){
 if(n>MQ_FRAMES){src+=(n-MQ_FRAMES)*4;n=MQ_FRAMES;}
 if(n+q->count>MQ_FRAMES){
  unsigned drop=n+q->count-MQ_FRAMES;
  q->pos=(q->pos+drop)%MQ_FRAMES;q->count-=drop;
 }
 unsigned tail=(q->pos+q->count)%MQ_FRAMES;
 unsigned first=n<MQ_FRAMES-tail?n:MQ_FRAMES-tail;
 memcpy(q->data+tail*4,src,first*4);
 memcpy(q->data,src+first*4,(n-first)*4);
 q->count+=n;
}
static inline void movie_pull(MovieQueue *q,uint8_t *out,unsigned bytes,unsigned gain,unsigned pan){
 memset(out,0,bytes);
 int gl=(int)gain*(int)(pan>32768?65536-pan:32768);
 int gr=(int)gain*(int)(pan<32768?pan:32768);
 for(unsigned i=0;i+4<=bytes&&q->count;i+=4){
  uint8_t *p=q->data+4*q->pos;
  int16_t l=(int16_t)(p[0]|p[1]<<8),r=(int16_t)(p[2]|p[3]<<8);
  if(gl!=(1<<30))l=(int64_t)l*gl/(1LL<<30);
  if(gr!=(1<<30))r=(int64_t)r*gr/(1LL<<30);
  memcpy(out+i,&l,2);memcpy(out+i+2,&r,2);
  q->pos=(q->pos+1)%MQ_FRAMES;q->count--;
 }
}
#endif
