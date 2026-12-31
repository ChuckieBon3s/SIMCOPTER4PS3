/* Guest GDI handles, 32-bit ANSI layout and software indexed text. */
#define SCREEN_DC 0x60020001u
#define SURFACE_DC 0x60020100u
#define SYSTEM_FONT 0x6004000du
static struct {uint32_t param[14],live;} fonts[128];
typedef struct {uint32_t face,color,mode;} GdiDC;
static GdiDC contexts[33];
static void gdi_release(unsigned i){contexts[i]=(GdiDC){0};}
static GdiDC *gdi_dc(uint32_t h){
 unsigned i=h-SURFACE_DC;
 if(h==SCREEN_DC)i=32;
 else if(i>=32||!ds[i].refs||!ds[i].hasdc)return NULL;
 GdiDC *p=&contexts[i];
 if(!p->face)*p=(GdiDC){SYSTEM_FONT,0,2};
 return p;
}
static uint32_t select_font(GdiDC *p,uint32_t h){
 unsigned i=h-0x60010000u,k=h-0x60040000u;
 if(!p||!((i<128&&fonts[i].live)||(k>=10&&k<=14)||k==16||k==17))return 0;
 uint32_t old=p->face;p->face=h;return old;
}
static int font_selected(uint32_t h){
 for(unsigned i=0;i<33;i++)if(contexts[i].face==h&&(i==32||ds[i].hasdc))return 1;
 return 0;
}
static int font_size(uint32_t n,int fallback){
 if(!n)return fallback;
 uint32_t mag=(int32_t)n<0?0u-n:n;
 return mag>128?128:(int)mag;
}
static void cell_size(GdiDC *p,int *w,int *h){
 unsigned i=p->face-0x60010000u;
 *h=i<128?font_size(fonts[i].param[0],16):16;
 *w=font_size(i<128?fonts[i].param[1]:0,(*h+1)/2);
}
static uint32_t text_metrics(GdiDC *p,uint32_t out){
 if(!p||!out)return 0;
 int w,h;cell_size(p,&w,&h);
 memset(hle_bounded_ptr(out,56),0,56);
 MEM32(out)=h;MEM32(out+4)=h-h/4;MEM32(out+8)=h/4;
 MEM32(out+20)=w;MEM32(out+24)=w;MEM32(out+28)=400;
 MEM32(out+36)=96;MEM32(out+40)=96;
 MEM8(out+44)=32;MEM8(out+45)=255;MEM8(out+46)='?';MEM8(out+47)=32;
 return 1;
}
static DD8 *gdi_surface(uint32_t h){
 if(h==SCREEN_DC){for(int i=0;i<32;i++)if(ds[i].refs&&ds[i].primary)return &ds[i].s;return NULL;}
 return gdi_dc(h)?&ds[h-SURFACE_DC].s:NULL;
}
static unsigned gdi_index(DD8 *s,uint32_t color){
 if((color>>24)==1)return color&255;
 unsigned best=0,dist=~0u;
 for(unsigned i=0;i<256;i++){
  uint32_t rgb=s->palette[i];
  int r=(int)(color&255)-(int)(rgb>>16&255),g=(int)(color>>8&255)-(int)(rgb>>8&255),b=(int)(color>>16&255)-(int)(rgb&255);
  unsigned d=r*r+g*g+b*b;if(d<dist){best=i;dist=d;if(!d)break;}
 }
 return best;
}
static unsigned gdi_drawn;
static unsigned gdi_draw(uint32_t dcid,uint32_t str,uint32_t count,uint32_t rect,uint32_t flags){
 GdiDC *p=gdi_dc(dcid);
 if(!p||!str||!rect||str>=sizeof mem)return 0;
 hle_bounded_ptr(rect,16);
 if(count==~0u){count=strnlen((char*)mem+str,sizeof mem-str);if(count==sizeof mem-str)return 0;}
 if(count>65535)return 0;
 const unsigned char *text=hle_bounded_ptr(str,count);
 int w,h;cell_size(p,&w,&h);
 int64_t left=(int32_t)MEM32(rect),top_y=(int32_t)MEM32(rect+4),right=(int32_t)MEM32(rect+8),bottom=(int32_t)MEM32(rect+12);
 DD8 *surf=gdi_surface(dcid);
 int measure=flags&0x400,single=flags&32,wrap=!single&&(flags&16)&&right>left;
 unsigned ink=surf?gdi_index(surf,p->color):0,paper=surf?gdi_index(surf,0xffffff):0;
 uint32_t pos=0,lines=0,widest=0;
 while(pos<count&&text[pos]){
  uint32_t start=pos,space=~0u;
  while(pos<count&&text[pos]&&(single||(text[pos]!='\r'&&text[pos]!='\n'))){
   if(text[pos]==' ')space=pos;
   if(wrap&&space>start&&space!=~0u&&(int64_t)(pos-start+1)*w>right-left){pos=space;break;}
   pos++;
  }
  unsigned width=(pos-start)*w;
  if(width>widest)widest=width;
  int64_t x=left,y=top_y+lines*h;
  if(flags&1)x+=(right-left-width)/2;
  else if(flags&2)x=right-width;
  if(single&&(flags&4))y+=(bottom-top_y-h)/2;
  if(single&&(flags&8))y=bottom-h;
  if(!measure&&surf&&y<surf->h&&y+h>0){
   for(unsigned j=start;j<pos;j++,x+=w){
    if(x+w<=0||x>=surf->w)continue;
    unsigned ch=text[j];if(ch>='a'&&ch<='z')ch-=32;
    unsigned glyph=ch>='A'&&ch<='Z'?ch-'A':ch>='0'&&ch<='9'?26+ch-'0':36;
    for(int dy=0;dy<h;dy++)for(int dx=0;dx<w;dx++){
     int64_t xx=x+dx,yy=y+dy;
     if(xx<0||xx>=surf->w||yy<0||yy>=surf->h)continue;
     if(!(flags&0x100)&&(xx<left||xx>=right||yy<top_y||yy>=bottom))continue;
     unsigned gx=dx*6/w,gy=dy*9/h;
     int mark=gx<5&&gy<7&&(font[glyph][gy]&(16>>gx));
     if(mark||p->mode==2)surf->pixels[yy*surf->pitch+xx]=mark?ink:paper;
    }
   }
  }
  lines++;
  if(pos<count&&text[pos]){if(text[pos++]=='\r'&&pos<count&&text[pos]=='\n')pos++;}
 }
 if(measure){MEM32(rect+8)=left+widest;MEM32(rect+12)=top_y+lines*h;}
 if(!measure&&surf)gdi_drawn++;
 static unsigned logs;
 if(logs++<32)pl_event(PL_INFO,"GDI","DrawTextA flags=%x len=%u width=%u height=%u",flags,count,widest,lines*h);
 return lines*h;
}
static unsigned system_palette(uint32_t id,uint32_t first,uint32_t count,uint32_t out){
 if(!gdi_dc(id)||first>=256)return 0;
 if(!out)return 256;
 if(count>256-first)count=256-first;
 DD8 *s=gdi_surface(id);
 static const unsigned reserved[20]={0,0x800000,0x008000,0x808000,0x000080,0x800080,0x008080,0xc0c0c0,0xc0dcc0,0xa6caf0,0xfffbf0,0xa0a0a4,0x808080,0xff0000,0x00ff00,0xffff00,0x0000ff,0xff00ff,0x00ffff,0xffffff};
 uint8_t *dst=hle_bounded_ptr(out,count*4);
 for(unsigned j=0;j<count;j++,dst+=4){
  unsigned i=j+first;
  unsigned rgb=i<10?reserved[i]:i>=246?reserved[i-236]:s?s->palette[i]:i*0x10101;
  dst[0]=rgb>>16;dst[1]=rgb>>8;dst[2]=rgb;dst[3]=0;
 }
 return count;
}
#ifdef HOST_TEST
static int dump_primary(const char *filename){
 DD8 *s=gdi_surface(SCREEN_DC);if(!s)return 0;
 FILE *f=fopen(filename,"wb");if(!f)return 0;
 fprintf(f,"P6\n%u %u\n255\n",s->w,s->h);
 unsigned used[256]={0},colors=0;
 for(unsigned y=0;y<s->h;y++)for(unsigned x=0;x<s->w;x++){
  unsigned idx=s->pixels[y*s->pitch+x],rgb=s->palette[idx];
  if(!used[idx]++)colors++;
  fputc(rgb>>16,f);fputc(rgb>>8,f);fputc(rgb,f);
 }
 if(fclose(f))return 0;printf("Primary %ux%u indices=%u frames=%u\n",s->w,s->h,colors,ddframes);return colors;
}
#endif
