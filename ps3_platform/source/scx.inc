/* Classics experiment. Runtime settings are read once before entering WinMain. */
static unsigned scx_mask,scx_polls,scx_messages,scx_palettes,scx_changed;
static uint64_t scx_start,scx_slept;
static void scx_report(const char *tag){
 pl_event(PL_INFO,"SCX","%s mask=%u polls=%u messages=%u sleep_us=%llu palette_hits=%u palette_overrides=%u elapsed_ms=%llu",
 tag,scx_mask,scx_polls,scx_messages,(unsigned long long)scx_slept,scx_palettes,scx_changed,
 (unsigned long long)((usec()-scx_start)/1000));
 pl_flush();
}
static void scx_begin(void){
 scx_mask=0;
#ifdef HOST_TEST
 const char *setting=getenv("SCX_MASK");
 if(setting&&setting[0]>='0'&&setting[0]<='3'&&!setting[1])scx_mask=setting[0]-'0';
#else
 FILE *f=fopen("/dev_hdd0/game/SCPC00403/USRDIR/SCX_MODE.TXT","rb");
 if(f){int c=fgetc(f);fclose(f);if(c>='0'&&c<='3')scx_mask=c-'0';}
#endif
 scx_start=usec();
 scx_report("boot");
}
void scx_after_poll(unsigned result){
 ++scx_polls;scx_messages+=result!=0;
 if(scx_mask&1){
  uint64_t t=usec();
  usleep(1000);
  scx_slept+=usec()-t;
 }
 if(scx_polls==1||!(scx_polls%600))scx_report("004309CE");
}
int scx_palette(int original){
 ++scx_palettes;
 if((scx_mask&2)&&original)++scx_changed;
 if(scx_palettes==1||scx_changed==1&&original&&(scx_mask&2))scx_report("0041CD7F");
 return (scx_mask&2)?0:original;
}
