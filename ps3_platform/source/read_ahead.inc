/* Each stream owns a bounded FIFO. Only the producer reads its FILE.
 * Keep slot ownership until the whole chunk has been consumed. */
#if defined(PROBE_PS3) || defined(SC_TEST_AHEAD)
#include <pthread.h>
enum { CHUNK=256*1024, SLOTS=4 };
struct SCReadAhead {
 FILE *fp;
 pthread_t worker;
 pthread_mutex_t lock;
 pthread_cond_t changed;
 unsigned head,used,pos,length[SLOTS];
 int done,stop;
 unsigned char bytes[SLOTS][CHUNK];
};
static void *fill_movie(void *arg){
 struct SCReadAhead *q=arg;
 pthread_mutex_lock(&q->lock);
 for(;;){
  while(!q->stop&&q->used==SLOTS)pthread_cond_wait(&q->changed,&q->lock);
  if(q->stop)break;
  unsigned i=(q->head+q->used)%SLOTS;
  pthread_mutex_unlock(&q->lock);
  size_t got=fread(q->bytes[i],1,CHUNK,q->fp);
  pthread_mutex_lock(&q->lock);
  if(got){q->length[i]=got;q->used++;}
  if(got<CHUNK)q->done=1;
  pthread_cond_signal(&q->changed);
  if(q->done)break;
 }
 pthread_mutex_unlock(&q->lock);
 return NULL;
}
static void prefetch(SCMovie *m){
 struct SCReadAhead *q=malloc(sizeof *q);
 if(!q)return;
 q->fp=m->f;q->head=q->pos=q->used=q->stop=q->done=0;
 if(pthread_mutex_init(&q->lock,NULL))goto release;
 if(pthread_cond_init(&q->changed,NULL))goto mutex;
 if(pthread_create(&q->worker,NULL,fill_movie,q))goto cond;
 m->ahead=q;return;
cond:pthread_cond_destroy(&q->changed);
mutex:pthread_mutex_destroy(&q->lock);
release:free(q);
}
static void end_prefetch(SCMovie *m){
 struct SCReadAhead *q=m->ahead;if(!q)return;
 pthread_mutex_lock(&q->lock);q->stop=1;pthread_cond_signal(&q->changed);pthread_mutex_unlock(&q->lock);
 pthread_join(q->worker,NULL);
 pthread_cond_destroy(&q->changed);pthread_mutex_destroy(&q->lock);free(q);m->ahead=NULL;
}
static int read_movie(SCMovie *m,unsigned char *dst,size_t n){
 struct SCReadAhead *q=m->ahead;
 if(!q)return fread(dst,1,n,m->f)==n;
 while(n){
  pthread_mutex_lock(&q->lock);
  while(!q->used&&!q->done)pthread_cond_wait(&q->changed,&q->lock);
  if(!q->used){pthread_mutex_unlock(&q->lock);return 0;}
  unsigned i=q->head,take=q->length[i]-q->pos;
  if(take>n)take=n;
  pthread_mutex_unlock(&q->lock);
  memcpy(dst,q->bytes[i]+q->pos,take);
  dst+=take;n-=take;q->pos+=take;
  if(q->pos==q->length[i]){
   pthread_mutex_lock(&q->lock);
   q->pos=0;q->head=(i+1)%SLOTS;q->used--;
   pthread_cond_signal(&q->changed);pthread_mutex_unlock(&q->lock);
  }
 }
 return 1;
}
#else
#define prefetch(m) ((void)0)
#define end_prefetch(m) ((void)0)
#define read_movie(m,p,n) (fread(p,1,n,(m)->f)==(n))
#endif
