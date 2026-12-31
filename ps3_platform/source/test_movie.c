#include "movie.h"
#include <inttypes.h>
int main(int argc,char**argv){for(int i=1;i<argc;i++){SCMovie m;if(sc_movie_open(&m,argv[i]))return 1;uint64_t samples=0,nonzero=0;uint32_t hash=2166136261u;int r;while((r=sc_movie_next(&m))>0){samples+=m.pcm_frames;for(unsigned j=0;j<m.pcm_frames*4;j++)nonzero+=m.pcm[j]!=0;for(unsigned j=0;j<m.w*m.h;j++)hash=(hash^m.rgb[j])*16777619u;}printf("%s: %ux%u %u/%u frames=%u samples=%"PRIu64" nonzero PCM bytes=%"PRIu64" RGB hash=%08x\n",argv[i],m.w,m.h,m.num,m.den,m.index,samples,nonzero,hash);sc_movie_close(&m);if(r<0)return 2;}return 0;}
