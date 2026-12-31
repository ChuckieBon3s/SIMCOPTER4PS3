/* Read-only WinMM file handles and guest MMIOINFO buffers. */
#define MM_BASE 0x62000000u
#define MM_PAGE 4096u
typedef struct {FILE *fp;uint32_t size,pos,buf,base,len;} MMFile;
static MMFile mmfiles[32];
static uint32_t mm_open(uint32_t path,uint32_t flags){
 char name[1024];
 if(!path||(flags&3)||!map_path(path,name,sizeof name))return 0;
 for(unsigned i=0;i<32;i++){
  MMFile *f=&mmfiles[i];if(f->fp)continue;
  FILE *fp=fopen(name,"rb");if(!fp)return 0;
  long end;
  if(fseek(fp,0,SEEK_END)||(end=ftell(fp))<0||end>0x7fffffff){fclose(fp);return 0;}
  uint32_t buf=f->buf?f->buf:allocate(MM_PAGE,0);
  if(!buf){fclose(fp);return 0;}
  *f=(MMFile){fp,end,0,buf,0,0};
  pl_file(name,"mmioOpenA",0,end);
  return MM_BASE+i;
 }
 return 0;
}
static uint32_t mm32(const unsigned char *b){
 return b[0]|b[1]<<8|b[2]<<16|(uint32_t)b[3]<<24;
}
static uint32_t mm_descend(MMFile *f,uint32_t out,uint32_t parent,uint32_t flags){
 if(!out)return 257;
 hle_bounded_ptr(out,20);
 uint32_t limit=f->size,at=f->pos,want=MEM32(out),type=MEM32(out+8);
 if(parent){
  hle_bounded_ptr(parent,20);
  uint64_t end=(uint64_t)MEM32(parent+12)+MEM32(parent+4);
  if(end>limit||at<MEM32(parent+12))return 265;
  limit=end;
 }
 while(at<=limit&&limit-at>=8){
  unsigned char b[8];
  if(fseek(f->fp,at,SEEK_SET)||fread(b,1,8,f->fp)!=8)return 261;
  uint32_t id=mm32(b),len=mm32(b+4),off=at+8,kind=0;
  if(len>limit-off)return 265;
  int group=id==0x46464952||id==0x5453494c;
  if(group){if(len<4||fread(b,1,4,f->fp)!=4)return 265;kind=mm32(b);}
  if(!flags||(flags==16&&id==want)||(flags==32&&id==0x46464952&&type==kind)||
     (flags==64&&id==0x5453494c&&type==kind)){
   MEM32(out)=id;MEM32(out+4)=len;MEM32(out+8)=kind;MEM32(out+12)=off;MEM32(out+16)=0;
   f->pos=off+(group?4:0);return 0;
  }
  at=off+len+(len&1);
 }
 return 265;
}
static int mm_commit(MMFile *f,uint32_t p){
 uint32_t next=MEM32(p+28);
 if(MEM32(p+24)!=f->buf||next-f->buf>f->len||MEM32(p+40)!=f->base)return 257;
 f->pos=f->base+(next-f->buf);return 0;
}
static uint32_t mm_call(uint32_t imp,uint32_t a,uint32_t b,uint32_t c,uint32_t d){
 if(imp==0x62b8b4)return mm_open(a,c);
 unsigned slot=a-MM_BASE;
 if(slot>=32||!mmfiles[slot].fp)return imp==0x62b894||imp==0x62b88c?~0u:257;
 MMFile *f=&mmfiles[slot];
 switch(imp){
 case 0x62b89c:fclose(f->fp);f->fp=NULL;return 0;
 case 0x62b898:return mm_descend(f,b,c,d);
 case 0x62b890:{
  if(!b)return 257;
  hle_bounded_ptr(b,20);
  uint64_t end=(uint64_t)MEM32(b+12)+MEM32(b+4);
  if(end>f->size)return 263;
  f->pos=end+(end&1u && end<f->size);return 0;
 }
 case 0x62b894:{
  int64_t pos=c==0?0:c==1?f->pos:f->size;pos+=(int32_t)b;
  if(c>2||pos<0||pos>f->size)return ~0u;
  return f->pos=pos;
 }
 case 0x62b88c:{
  if((int32_t)c<0||!b||fseek(f->fp,f->pos,SEEK_SET))return ~0u;
  if(c>f->size-f->pos)c=f->size-f->pos;
  uint32_t got=fread(hle_bounded_ptr(b,c),1,c,f->fp);f->pos+=got;return got;
 }
 case 0x62b880:case 0x62b884:case 0x62b888:
  if(!b||c)return 257;
  hle_bounded_ptr(b,72);
  if(imp!=0x62b880){
   int err=mm_commit(f,b);if(err||imp==0x62b888)return err;
  }
  if(fseek(f->fp,f->pos,SEEK_SET))return 263;
  f->base=f->pos;f->len=fread(mem+f->buf,1,MM_PAGE,f->fp);
  if(ferror(f->fp))return 261;
  memset(mem+b,0,72);
  MEM32(b)=0x10000;MEM32(b+20)=MM_PAGE;MEM32(b+24)=f->buf;MEM32(b+28)=f->buf;
  MEM32(b+32)=f->buf+f->len;MEM32(b+36)=f->buf+MM_PAGE;MEM32(b+40)=f->base;MEM32(b+44)=f->base+f->len;
  MEM32(b+68)=a;return 0;
 }
 return 257;
}
