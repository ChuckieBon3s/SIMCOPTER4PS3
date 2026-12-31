/* ANSI version APIs: preserve UTF-16 resource and reserve an ANSI shadow in the caller buffer. */
static int version_filename(uint32_t a){
 char p[512]; if(!a||!map_path(a,p,sizeof p))return 0;
 const char *leaf=strrchr(p,'/');return leaf&&!strcmp(leaf+1,"SIMCOPTER.EXE");
}
static uint32_t version_size(uint32_t a){
 if(!version_filename(a))return 0;
 FILE *f=fopen(version_path,"rb");if(!f)return 0;
 long n=-1;if(!fseek(f,0,SEEK_END))n=ftell(f);fclose(f);
 return n>=6&&n<=65535?(uint32_t)n*2:0;
}
static uint32_t version_copy(uint32_t a,uint32_t cap,uint32_t dst){
 uint32_t n=version_size(a);if(!n||cap<n||!dst)return 0;
 FILE *f=fopen(version_path,"rb");if(!f)return 0;
 unsigned char *buf=hle_bounded_ptr(dst,n);
 size_t got=fread(buf,1,n/2,f);fclose(f);memset(buf+n/2,0,n/2);return got==n/2;
}
static int version_key(uint32_t p,uint32_t end,const char *key,uint32_t *after){
 while(p+2<=end){unsigned ch=MEM16(p);p+=2;if(ch>127 || ((ch>=65&&ch<=90)?ch+32:ch)!=(((*key>=65&&*key<=90)?*key+32:*key)))return 0;if(!*key){*after=p;return 1;}key++;}return 0;
}
/* CP1252, the guest ANSI code page; unsupported Unicode maps to '?'. */
static unsigned version_ansi(unsigned u){
 static const uint16_t ext[32]={0x20ac,0x81,0x201a,0x192,0x201e,0x2026,0x2020,0x2021,0x2c6,0x2030,0x160,0x2039,0x152,0x8d,0x17d,0x8f,0x90,0x2018,0x2019,0x201c,0x201d,0x2022,0x2013,0x2014,0x2dc,0x2122,0x161,0x203a,0x153,0x9d,0x17e,0x178};
 if(u<128||(u>=160&&u<=255))return u;
 for(unsigned i=0;i<32;i++)if(ext[i]==u)return i+128;
 return '?';
}
static uint32_t version_child(uint32_t a,uint32_t p,uint32_t end,const char *key,uint32_t *value){
 while(p+6<=end){uint32_t n=MEM16(p),q;if(n<6||n>end-p)return 0;
  if(version_key(p+6,p+n,key,&q)){q=a+((q-a+3)&~3u);if(q>p+n)return 0;*value=q;return p;}
  p=a+((p+n-a+3)&~3u);
 }return 0;
}
static uint32_t version_query(uint32_t a,uint32_t query,uint32_t out,uint32_t len){
 if(!a||!query||!out||!len)return 0;
 MEM32(out)=0;MEM32(len)=0;
 uint32_t n=MEM16(a);if(n<6)return 0;hle_bounded_ptr(a,n);
 uint32_t end=a+n,p;
 if(!version_key(a+6,end,"VS_VERSION_INFO",&p))return 0;
 p=a+((p-a+3)&~3u);uint32_t vlen=MEM16(a+2);
 if(p>end||vlen>end-p)return 0;
 if(MEM8(query)=='\\'&&!MEM8(query+1)&&vlen>=52&&MEM32(p)==0xfeef04bd){MEM32(out)=p;MEM32(len)=vlen;return 1;}
 char path[256];unsigned j=0;for(;j<sizeof path-1;j++){path[j]=MEM8(query+j);if(!path[j])break;}if(j==sizeof path-1)return 0;
 if(!strncasecmp(path,"\\StringFileInfo\\",16)){
  char *table=path+16,*key=strchr(table,'\\');if(!key||key-table!=8||!key[1]||strchr(key+1,'\\'))return 0;*key++=0;
  uint32_t q,child=a+((p+vlen-a+3)&~3u),sf=version_child(a,child,end,"StringFileInfo",&q);if(!sf)return 0;
  uint32_t st=version_child(a,q,sf+MEM16(sf),table,&q);if(!st)return 0;
  uint32_t item=version_child(a,q,st+MEM16(st),key,&q);if(!item||MEM16(item+4)!=1)return 0;
  uint32_t count=MEM16(item+2);if(!count||count>(item+MEM16(item)-q)/2||MEM16(q+2*(count-1)))return 0;
  uint32_t dst=a+n+(q-a);hle_bounded_ptr(dst,count);
  unsigned written=0;for(unsigned i=0;i<count;i++){unsigned u=MEM16(q+2*i);if(u>=0xd800&&u<=0xdbff&&i+1<count){unsigned lo=MEM16(q+2*(i+1));if(lo>=0xdc00&&lo<=0xdfff){i++;u=0xfffd;}}MEM8(dst+written++)=version_ansi(u);if(!u)break;}
  MEM32(out)=dst;MEM32(len)=written;return 1;
 }
 const char translation[]="\\VarFileInfo\\Translation";
 for(unsigned j=0;j<sizeof translation;j++)if(MEM8(query+j)!=(unsigned char)translation[j])return 0;
 uint32_t child=a+((p+vlen-a+3)&~3u);
 while(child+6<=end){uint32_t size=MEM16(child),k;if(size<6||size>end-child)return 0;
  if(version_key(child+6,child+size,"VarFileInfo",&k)){
   uint32_t item=a+((k-a+3)&~3u);
   while(item+6<=child+size){uint32_t is=MEM16(item),val=MEM16(item+2),q;
    if(is<6||is>child+size-item)return 0;
    if(version_key(item+6,item+is,"Translation",&q)){q=a+((q-a+3)&~3u);if(q>item+is||val>item+is-q||MEM16(item+4)!=0)return 0;MEM32(out)=q;MEM32(len)=val;return 1;}
    item=a+((item+is-a+3)&~3u);
   }
  }
  child=a+((child+size-a+3)&~3u);
 }
 return 0;
}
