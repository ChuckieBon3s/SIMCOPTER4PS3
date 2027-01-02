#include <ctype.h>
static char *profile_trim(char *s){while(isspace((unsigned char)*s))s++;size_t n=strlen(s);while(n&&isspace((unsigned char)s[n-1]))s[--n]=0;return s;}
static int profile_guest(uint32_t a,char *s,size_t n){if(!a)return 0;for(size_t i=0;i<n;i++){s[i]=MEM8(a+i);if(!s[i])return 1;}return 0;}
static uint32_t profile_int(uint32_t a,uint32_t b,uint32_t def,uint32_t filename){
 char section[256],key[256],path[1024],line[2048];if(!profile_guest(a,section,sizeof section)||!profile_guest(b,key,sizeof key)||!filename||!map_path(filename,path,sizeof path))return def;
 FILE *f=fopen(path,"rb");pl_event(PL_INFO,"PROFILE","%s [%s] %s %s",path,section,key,f?"opened":"using default");if(!f)return def;int active=0;uint32_t result=def;
 while(fgets(line,sizeof line,f)){if(!strchr(line,'\n')&&!feof(f)){int ch;while((ch=fgetc(f))!=EOF&&ch!='\n');continue;}char *p=profile_trim(line);if(*p=='['){char *e=strchr(p+1,']');active=0;if(e){*e=0;active=!strcasecmp(profile_trim(p+1),section);}continue;}if(!active||*p==';'||*p=='#')continue;char *e=strchr(p,'=');if(!e)continue;*e=0;if(strcasecmp(profile_trim(p),key))continue;p=profile_trim(e+1);char *end;errno=0;long long v=strtoll(p,&end,10);if(end!=p&&!errno)result=(uint32_t)v;else result=0;break;}
 fclose(f);return result;
}
static uint32_t profile_string(uint32_t a,uint32_t b,uint32_t def,uint32_t dst,uint32_t cap,uint32_t filename){
 char section[256],key[256],path[1024],line[2048],value[2048]={0};if(!cap)return 0;if(!a||!b)stop("PROFILE ENUMERATION UNSUPPORTED",a);
 if(def&&!profile_guest(def,value,sizeof value))stop("PROFILE DEFAULT TOO LONG",def);
 if(profile_guest(a,section,sizeof section)&&profile_guest(b,key,sizeof key)&&filename&&map_path(filename,path,sizeof path)){
 FILE *f=fopen(path,"rb");pl_event(PL_INFO,"PROFILE","%s [%s] %s %s",path,section,key,f?"opened":"using default");if(f){int active=0;while(fgets(line,sizeof line,f)){if(!strchr(line,'\n')&&!feof(f)){int ch;while((ch=fgetc(f))!=EOF&&ch!='\n');continue;}char *p=profile_trim(line);if(*p=='['){char *e=strchr(p+1,']');active=0;if(e){*e=0;active=!strcasecmp(profile_trim(p+1),section);}continue;}if(!active||*p==';'||*p=='#')continue;char *e=strchr(p,'=');if(!e)continue;*e=0;if(strcasecmp(profile_trim(p),key))continue;p=profile_trim(e+1);size_t len=strlen(p);if(len>=2&&(*p=='\''||*p=='"')&&p[len-1]==*p){p[len-1]=0;p++;}snprintf(value,sizeof value,"%s",p);break;}fclose(f);}}
 size_t n=strlen(value);if(n>=cap)n=cap-1;char *out=hle_bounded_ptr(dst,n+1);memcpy(out,value,n);out[n]=0;return n;
}
