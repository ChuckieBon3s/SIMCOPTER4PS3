#include <lv2/sysfs.h>
static void breadcrumb(const char *msg){
 static int first=1;
 const char *paths[]={ROOT "boot.log","/dev_hdd0/tmp/SCPC00403.log","/dev_usb000/SCPC00403.log","/dev_usb001/SCPC00403.log"};
 for(int i=0;i<4;i++){
  s32 fd;u64 n=0;
  if(!sysFsOpen(paths[i],SYS_O_CREAT|SYS_O_WRONLY|(first?SYS_O_TRUNC:SYS_O_APPEND),&fd,NULL,0)){
   sysFsWrite(fd,msg,strlen(msg),&n);sysFsClose(fd);
  }
 }
 first=0;
}
static char asset_base[160];
static int select_data(void){
 const char *bases[]={ROOT "SC_DATA/","/dev_usb000/SC_DATA/","/dev_usb001/SC_DATA/"};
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
  if(ok){strcpy(asset_base,bases[j]);pl_event(PL_INFO,"DATA","selected %s",asset_base);return 1;}
 }
 return 0;
}
