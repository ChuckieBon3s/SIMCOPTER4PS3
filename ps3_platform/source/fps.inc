/* Count a completed world render once, on its first primary presentation.
   The guest 8-bit surface never contains the counter. */
static struct {uint64_t epoch;unsigned count,tenths,pending;int valid;} meter;
static void fps_sample(uint64_t now){
 if(!meter.pending)return;
 meter.pending=0;
 /* Use only the first present of each new world render. Log long gaps too. */
 static uint64_t last,total,peak;
 static unsigned intervals,late;
 if(last && now>=last){
  uint64_t delta=now-last;
  total+=delta;
  if(delta>peak)peak=delta;
  late+=delta>16667;
  if(++intervals==300){
   pl_event(PL_INFO,"PACE","300 world intervals mean_us=%u max_us=%u over_16667=%u",
            (unsigned)(total/intervals),(unsigned)peak,late);
   total=peak=intervals=late=0;
  }
 }else total=peak=intervals=late=0;
 last=now;
 if(!meter.epoch||now<meter.epoch){
  meter.epoch=now;meter.count=0;meter.valid=0;return;
 }
 uint64_t elapsed=now-meter.epoch;
 meter.count++;
 if(elapsed>=500000){
  meter.tenths=(meter.count*10000000ull+elapsed/2)/elapsed;
  meter.valid=1;meter.count=0;meter.epoch=now;
 }
}
/* Shared text formatting for CPU and RSX presentation. */
int sc_overlay_label(char label[24]){
 label[0]=0;
 if(sc_in_world&&meter.valid)snprintf(label,24,"FPS %u.%u",meter.tenths/10,meter.tenths%10);
 else if(!sc_in_world&&sc_wide_notice>usec())snprintf(label,24,"WIDE %s",sc_wide?"ON":"OFF");
 return label[0]!=0;
}
static void draw_overlay(uint32_t *out,unsigned w,unsigned h,unsigned scale,int alpha){
 if(!out||w<128||h<24)return;
 unsigned margin=6*scale;
 char label[24];if(!sc_overlay_label(label))return;
 for(int shadow=1;shadow>=0;shadow--){
  unsigned x=margin+shadow;
  for(const char *p=label;*p;p++){
   if(*p==' '){x+=3*scale;continue;}
   unsigned glyph=*p>='A'?*p-'A':*p=='.'?36:26+*p-'0';
   for(unsigned j=0;j<7*scale;j++)for(unsigned i=0;i<5*scale;i++){
    unsigned yy=margin+shadow+j,xx=x+i;
    if(xx<w&&yy<h&&(*p=='.'?(j/scale==6&&i/scale==0):(font[glyph][j/scale]&(16>>(i/scale)))))
     out[yy*w+xx]=(alpha?0xff000000u:0)|(shadow?0:0x78ff80);
   }
   x+=(*p=='.'?2:6)*scale;
  }
 }
}
void sc_fps_overlay(uint32_t *out,unsigned w,unsigned h){
 draw_overlay(out,w,h,h>=1000?3:h>=650?2:1,0);
}
void sc_rgba_overlay(uint32_t *out,unsigned w,unsigned h){
 draw_overlay(out,w,h,1,1);
}
