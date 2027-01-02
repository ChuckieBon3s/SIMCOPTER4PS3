#ifndef SC_MOVIE_H
#define SC_MOVIE_H
#include <stdint.h>
#include <stdio.h>
typedef struct {FILE *f;struct SCReadAhead *ahead;uint32_t w,h,num,den,count,index,pcm_frames;uint8_t *pixels,*pcm;uint32_t *rgb;} SCMovie;
int sc_movie_open(SCMovie *m,const char *path);
int sc_movie_indexed(SCMovie *m);
int sc_movie_next(SCMovie *m);
void sc_movie_close(SCMovie *m);
int sc_movie_play(const char *path,int display_w,int display_h);
#endif
