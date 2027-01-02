#include "movie.h"
#include <stdlib.h>
#include <string.h>
#include "read_ahead.inc"
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
void sc_movie_close(SCMovie*m){end_prefetch(m);if(m->f)fclose(m->f);free(m->pixels);free(m->pcm);free(m->rgb);memset(m,0,sizeof *m);}
int sc_movie_open(SCMovie*m,const char*path){uint8_t b[24];memset(m,0,sizeof *m);m->f=fopen(path,"rb");if(!m->f)return -1;if(fread(b,1,24,m->f)!=24||memcmp(b,"SCV1",4))goto fail;m->w=le(b+4);m->h=le(b+8);m->num=le(b+12);m->den=le(b+16);m->count=le(b+20);if(!m->w||!m->h||m->w>2048||m->h>2048||!m->num||!m->den||!m->count||m->count>1000000||m->num>1000000||m->den>1000000||m->num<m->den||m->num>240ull*m->den)goto fail;size_t n=(size_t)m->w*m->h;m->pixels=malloc(n+1024);m->pcm=malloc((44100ull*m->den/m->num+1)*4);if(!m->pixels||!m->pcm)goto fail;prefetch(m);return 0;fail:sc_movie_close(m);return -1;}
int sc_movie_indexed(SCMovie*m){if(!m->f)return -1;if(m->index>=m->count)return 0;size_t n=(size_t)m->w*m->h;uint64_t rate=44100ull*m->den;m->pcm_frames=(uint32_t)(((m->index+1)*rate/m->num)-(m->index*rate/m->num));if(!read_movie(m,m->pixels,n+1024)||!read_movie(m,m->pcm,4*m->pcm_frames))return -1;m->index++;return 1;}
/* The standalone decoder test requests RGB. The runtime consumes indices. */
int sc_movie_next(SCMovie*m){
 int rc=sc_movie_indexed(m);
 if(rc!=1)return rc;
 size_t n=(size_t)m->w*m->h;
 if(!m->rgb)m->rgb=malloc(n*4);
 if(!m->rgb)return -1;
 for(size_t i=0;i<n;i++)m->rgb[i]=le(m->pixels+n+4*m->pixels[i])&0xffffff;return 1;}
