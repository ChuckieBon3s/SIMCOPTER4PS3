#include <sys/file.h>
#include <string.h>
#include <stdio.h>
#define STATUS ROOT "STATUS.TXT"
#define TEMP_LOG "/dev_hdd0/tmp/SCPJ00410.TXT"
#define U0 "/dev_usb000/SCPJ00410.TXT"
#define U1 "/dev_usb001/SCPJ00410.TXT"
static unsigned boot_ok;
static int boot_open_error;
static const char *paths[]={STATUS,TEMP_LOG,U0,U1};
static int record(const char *path,const char *s,int flags){
    s32 fd=-1;
    u64 n=0,len=0;
    while(s[len])++len;
    int rc=sysLv2FsOpen(path,SYS_O_WRONLY|flags,&fd,0644,0,0);
    if(rc)return rc;
    rc=sysLv2FsWrite(fd,s,len,&n);
    int end=sysLv2FsClose(fd);
    if(rc)return rc;
    if(end)return end;
    return n==len?0:-1;
}
static void hex(char *s,unsigned v){
    for(int i=7;i>=0;i--){s[i]="0123456789ABCDEF"[v&15];v>>=4;}
}
static void breadcrumb(const char *msg){
 for(unsigned i=0;i<4;i++)if(boot_ok&(1u<<i))
   record(paths[i],msg,SYS_O_APPEND);
}
/* Avoid stdio, malloc, threads, and PS3 imports until the C runtime is ready. */
static unsigned early_mask;
__attribute__((constructor(103),used,noinline))
static void juliet_pre_main(void){
 static const char msg[]="SCPJ00410 ALPHA 4 JULIET PRE MAIN\r\n";
 for(unsigned i=0;i<4;i++){
  s32 fd=-1;
  u64 written=0;
  if(sysLv2FsOpen(paths[i],SYS_O_WRONLY|SYS_O_CREAT|SYS_O_TRUNC,&fd,0644,0,0))continue;
  int rc=sysLv2FsWrite(fd,msg,sizeof(msg)-1,&written);
  int close_rc=sysLv2FsClose(fd);
  if(!rc&&!close_rc&&written==sizeof(msg)-1)early_mask|=1u<<i;
 }
}
static void first_write(void){
 int result[4];
 const char *mark="SCPJ00410 ALPHA 4 JULIET MAIN ENTERED\r\n";
 result[0]=record(STATUS,mark,(early_mask&1)?SYS_O_APPEND:SYS_O_TRUNC);
 int dir=sysLv2FsMkdir(ROOT "ENTERED",0755);
 if(result[0])result[0]=record(STATUS,mark,SYS_O_CREAT|SYS_O_APPEND);
 boot_open_error=result[0];
 for(int i=1;i<4;i++)result[i]=record(paths[i],mark,SYS_O_CREAT|((early_mask&(1u<<i))?SYS_O_APPEND:SYS_O_TRUNC));
 for(unsigned i=0;i<4;i++)if(!result[i])boot_ok|=1u<<i;
 char line[]="HDD=00000000 TMP=00000000 USB0=00000000 USB1=00000000 DIR=00000000\r\n";
 hex(line+4,result[0]);hex(line+17,result[1]);hex(line+31,result[2]);hex(line+45,result[3]);hex(line+58,dir);
 breadcrumb(line);
}
/* Empty directories give a second signal even when regular files fail. */
#define MARK(tag) sysLv2FsMkdir(ROOT "steps/" tag,0755)
static void begin_steps(void){
 sysLv2FsMkdir(ROOT "steps",0755);
 const char *tags[]={"01_MAIN","02_LOG","03_RSX","04_VIDEO","05_DATA","06_CRT","07_WINMAIN","08_MENU","09_EXIT","ERROR"};
 for(unsigned i=0;i<sizeof tags/sizeof *tags;i++){
  char path[128];snprintf(path,sizeof path,ROOT "steps/%s",tags[i]);sysLv2FsRmdir(path);
 }
 MARK("01_MAIN");
}
static char asset_base[160];
static int select_data(void){
 const char *bases[]={ROOT "SC_DATA/","/dev_usb000/SC_DATA/","/dev_usb001/SC_DATA/","/dev_hdd0/game/SCPF00406/USRDIR/SC_DATA/","/dev_hdd0/game/SCPC00404/USRDIR/SC_DATA/"};
 const char *required[]={"INIT.DAT","STRINGS.DAT","VERSION.DAT","game/SIMCOPTER/BMP/CATALOG.BMP","game/SIMCOPTER/SMK/INTRO1.scv","game/SIMCOPTER/SMK/INTRO2.scv","game/SIMCOPTER/SMK/MENUSKY.scv","game/SIMCOPTER/CITIES/CAREER/CITY0.SC2"};
 for(unsigned j=0;j<sizeof bases/sizeof *bases;j++){
  int ok=1;
  for(unsigned i=0;i<sizeof required/sizeof *required;i++){
   char path[320];struct stat st;
   snprintf(path,sizeof path,"%s%s",bases[j],required[i]);
   pl_event(PL_INFO,"CHECK","%s",path);
   if(stat(path,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||(!i&&st.st_size!=0x22c000)){
    pl_event(PL_WARN,"DATA","missing or invalid %s",path);ok=0;break;
   }
  }
  if(ok){strcpy(asset_base,bases[j]);breadcrumb(bases[j]);breadcrumb("\n");pl_event(PL_INFO,"DATA","selected %s",asset_base);return 1;}
 }
 return 0;
}
