/* Win32 ANSI directory enumeration, guest layout independent of host ABI. */
#include <dirent.h>
static struct { DIR *dir; char path[1024], pattern[512]; uint32_t token; } searches[64];
static uint32_t search_seq;
static unsigned fold(unsigned c){return c>='a'&&c<='z'?c-32:c;}
static int wildcard(const char *p,const char *s){
 const char *star=NULL,*retry=NULL;
 while(*s){if(*p=='*'){star=++p;retry=s;}else if(*p=='?'||fold((unsigned char)*p)==fold((unsigned char)*s)){p++;s++;}else if(star){p=star;s=++retry;}else return 0;}
 while(*p=='*')p++;return !*p;
}
static int winmatch(const char *p,const char *s){
 if(!strcmp(p,"*.*"))return 1;
 if(wildcard(p,s))return 1;
 size_t n=strlen(p);if(n>=2&&!strcmp(p+n-2,".*")&&!strchr(s,'.')){char q[512];if(n>=sizeof q)return 0;memcpy(q,p,n-2);q[n-2]=0;return wildcard(q,s);}return 0;
}
static void find_time(uint32_t a,time_t t){uint64_t x=t< -11644473600LL?0:((uint64_t)((int64_t)t+11644473600LL))*10000000ULL;MEM32(a)=(uint32_t)x;MEM32(a+4)=x>>32;}
static int find_next(unsigned i,uint32_t dst,unsigned *err){
 if(!dst){*err=87;return 0;}hle_bounded_ptr(dst,320);
 for(;;){errno=0;struct dirent *e=readdir(searches[i].dir);if(!e){*err=errno?5:18;return 0;}
 if(!strcmp(e->d_name,".")||!strcmp(e->d_name,"..")||!winmatch(searches[i].pattern,e->d_name)||strlen(e->d_name)>=260)continue;
 char path[1536];int n=snprintf(path,sizeof path,"%s/%s",searches[i].path,e->d_name);struct stat st;if(n<0||(size_t)n>=sizeof path||stat(path,&st))continue;
 memset(hle_bounded_ptr(dst,320),0,320);MEM32(dst)=(S_ISDIR(st.st_mode)?16:32)|((st.st_mode&S_IWUSR)?0:1);find_time(dst+12,st.st_atime);find_time(dst+20,st.st_mtime);uint64_t size=S_ISDIR(st.st_mode)?0:(uint64_t)st.st_size;MEM32(dst+28)=size>>32;MEM32(dst+32)=(uint32_t)size;memcpy(hle_bounded_ptr(dst+44,strlen(e->d_name)+1),e->d_name,strlen(e->d_name)+1);*err=0;return 1;
 }
}
static uint32_t find_first(uint32_t src,uint32_t dst,unsigned *err){
 char path[1024];*err=3;if(!src||!map_path(src,path,sizeof path))return ~0u;char *leaf=strrchr(path,'/');if(!leaf||!leaf[1]||strlen(leaf+1)>=512)return ~0u;*leaf++=0;if(strpbrk(path,"*?"))return ~0u;
 unsigned i;for(i=0;i<64&&searches[i].dir;i++);if(i==64){*err=4;return ~0u;}DIR *d=opendir(path);if(!d){*err=errno==EACCES?5:3;return ~0u;}searches[i].dir=d;strcpy(searches[i].path,path);strcpy(searches[i].pattern,leaf);if(!find_next(i,dst,err)){closedir(d);searches[i].dir=NULL;if(*err==18)*err=2;return ~0u;}searches[i].token=0x62000000u|((++search_seq&0x3ffffu)<<6)|i;return searches[i].token;
}
static int find_slot(uint32_t h){unsigned i=h&63;return searches[i].dir&&searches[i].token==h?(int)i:-1;}
