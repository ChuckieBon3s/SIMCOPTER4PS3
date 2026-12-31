/* Indexed movie surface. Offsets follow the lifted reader at 00449EC4. */
static struct {uint32_t handle,storage,capacity,frame; DD8 surface; int changed;} buffers[8];
#define moviebuf (buffers[active_movie])
static void select_buffer(uint32_t handle){
 for(unsigned i=0;i<8;i++)if(buffers[i].handle==handle){active_movie=i;return;}
}
static uint32_t movie_open_buffer(uint32_t w,uint32_t h){
 if(moviebuf.handle||!w||!h||w>2048||h>2048)return 0;
 uint32_t pitch=(w+3)&~3u,size=pitch*h;
 if(size>moviebuf.capacity){
  uint32_t p=allocate(0x450+size,8);
  if(!p)return 0;
  moviebuf.storage=p;moviebuf.capacity=size;
 }
 uint32_t p=moviebuf.storage;
 memset(mem+p,0,0x450+size);
 if(dd8_init(&moviebuf.surface,mem+p+0x450,size,w,h,pitch))return 0;
 MEM32(p+4)=pitch;MEM32(p+16)=pitch;MEM32(p+20)=h;
 MEM32(p+0x30)=256;MEM32(p+0x448)=p+0x450;
 moviebuf.frame=0;moviebuf.changed=0;
 pl_event(PL_INFO,"MOVIE","opened %ux%u pitch=%u",w,h,pitch);
 return moviebuf.handle=p;
}
static void movie_palette(uint32_t p){
 const uint8_t *rgb=hle_bounded_ptr(p,768);
 for(unsigned i=0;i<256;i++,rgb+=3)
  moviebuf.surface.palette[i]=(rgb[0]<<16)|(rgb[1]<<8)|rgb[2];
 moviebuf.changed=1;
}
static uint32_t movie_rect(uint32_t p){
 if(!p||p!=sm.guest||!moviebuf.handle||!sm.decoded)return 0;
 if(moviebuf.frame==sm.m.index)return 0;
 moviebuf.frame=sm.m.index;
 MEM32(p+0x378)=MEM32(p+0x37c)=0;
 MEM32(p+0x380)=sm.m.w;MEM32(p+0x384)=sm.m.h;
 return 1;
}
static uint32_t movie_blit(uint32_t p,int x,int y,int sx,int sy,int w,int h){
 if(!p||p!=moviebuf.handle)return 1;
 DD8 *src=&moviebuf.surface;
 if(sm.guest&&sm.decoded)movie_palette(sm.guest+0x6c);
 /* Both streams advance together. Keep the first video visible while the
    second carries audio over its black leader. Never change palette entry 0. */
 if(sm.intro && !sx && !sy && w==(int)src->w && h==(int)src->h){
  if(sm.intro==2 && sm.m.index<=202){
   for(unsigned i=0;i<8;i++)if(streams[i].guest && streams[i].intro==1){
    sm.hidden++;return 0;
   }
  }
  sm.shown++;
#ifdef HOST_TEST
  if(getenv("SC_CHECK_INTRO")){
   static uint32_t pixels[1280*720];
   if(dd8_rgb(src,pixels,1280,720))stop("INTRO RGB",sm.m.index);
   static FILE *capture;
   const char *dest=getenv("SC_INTRO_RAW");
   if(dest&&*dest){
    if(!capture)capture=fopen(dest,"wb");
    if(!capture||fwrite(pixels,sizeof pixels,1,capture)!=1)stop("INTRO WRITE",0);
    if(sm.intro==2&&sm.m.index==sm.m.count){fclose(capture);capture=NULL;}
   }
   unsigned rows=1280*src->h/src->w,top=(720-rows)/2;
   for(unsigned y=0;y<720;y++)if(y<top||y>=top+rows)
    for(unsigned x0=0;x0<1280;x0++)if(pixels[y*1280+x0])stop("INTRO BARS",sm.m.index);
   if((sm.intro==1&&sm.m.index==100)||(sm.intro==2&&(sm.m.index==230||sm.m.index==700))){
    char filename[96];snprintf(filename,sizeof filename,"full/hostlogs/intro%d-%u.ppm",sm.intro,sm.m.index);
    FILE *file=fopen(filename,"wb");if(!file)stop("INTRO SNAPSHOT",0);
    fprintf(file,"P6\n1280 720\n255\n");
    for(unsigned i=0;i<1280*720;i++){fputc(pixels[i]>>16,file);fputc(pixels[i]>>8,file);fputc(pixels[i],file);}
    fclose(file);
   }
  }
#endif
  /* dd8_rgb aspect-fits the original pixels and clears the RGB bands. */
  ddshow(src);
  return 0;
 }
 static uint8_t canvas[640*480];
 DD8 dst;
 if(dd8_init(&dst,canvas,sizeof canvas,640,480,640))return 1;
 memset(canvas,0,sizeof canvas);
 memcpy(dst.palette,src->palette,sizeof dst.palette);
 if(dd8_blt(&dst,x,y,w,h,src,sx,sy,w,h,-1))return 1;
 ddshow(&dst);
 if(sm.m.index==1||sm.m.index%100==0||sm.m.index==sm.m.count)
  pl_event(PL_INFO,"MOVIE","frame %u/%u at %d,%d size %dx%d",sm.m.index,sm.m.count,x,y,w,h);
 return 0;
}
