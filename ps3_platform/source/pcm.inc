/* DirectSound PCM voices. The PS3 backend pumps audio on the guest thread. */
#include <math.h>
#define VOICE_BASE 0x32400u
#define VOICES 32
#define DS_INVALID 0x80070057u
typedef struct {
 uint32_t refs,addr,cap,size,channels,bits,rate,step,align;
 uint32_t locked,off,first,second,playing,loop;
 uint64_t phase;
 int volume,pan;
 double gain[2];
} Voice;
static Voice voices[VOICES];
static void pcm_gains(Voice *s){
 for(int i=0;i<2;i++){
  int pan=i?s->pan:-s->pan;
  int db=s->volume+(pan<0?pan:0);
  s->gain[i]=db<=-10000?0:pow(10.,db/2000.);
 }
}
static uint32_t pcm_create(uint32_t desc,uint32_t out){
 hle_bounded_ptr(desc,20);
 uint32_t size=MEM32(desc+8),fmt=MEM32(desc+16);
 if(MEM32(desc)!=20||!size||!fmt)return DS_INVALID;
 hle_bounded_ptr(fmt,16);
 unsigned ch=MEM16(fmt+2),rate=MEM32(fmt+4),bits=MEM16(fmt+14),align=MEM16(fmt+12);
 if(MEM16(fmt)!=1||(ch!=1&&ch!=2)||(bits!=8&&bits!=16)||align!=ch*bits/8||
    size%align||rate<100||rate>200000)return DS_INVALID;
 for(unsigned i=0;i<VOICES;i++){
  Voice *s=&voices[i];if(s->refs)continue;
  uint32_t addr=s->addr,cap=s->cap;
  if(cap<size){addr=allocate(size,0);cap=size;if(!addr)return 0x8007000eu;}
  memset(mem+addr,bits==8?128:0,size);
  *s=(Voice){.refs=1,.addr=addr,.cap=cap,.size=size,.channels=ch,.bits=bits,.rate=rate,.step=rate,.align=align};
  pcm_gains(s);
  for(unsigned m=0;m<21;m++)MEM32(SB_VT+4*m)=SB_CALL+m;
  MEM32(VOICE_BASE+4*i)=SB_VT;MEM32(out)=VOICE_BASE+4*i;
  pl_event(PL_INFO,"PCM","created voice %u bytes=%u rate=%u bits=%u channels=%u",i,size,rate,bits,ch);
  return 0;
 }
 return 0x8007000eu;
}
void sc_pcm_mix(int16_t *out,int frames){
 for(int j=0;j<frames;j++){
  int mix[2]={out[2*j],out[2*j+1]};
  for(unsigned i=0;i<VOICES;i++){
   Voice *s=&voices[i];if(!s->playing||!s->refs||s->locked)continue;
   uint32_t base=s->addr+(uint32_t)(s->phase/44100)*s->align;
   for(unsigned c=0;c<2;c++){
    uint32_t p=base+(c%s->channels)*(s->bits/8);
    int sample=s->bits==8?((int)mem[p]-128)*256:(int16_t)(mem[p]|mem[p+1]<<8);
    mix[c]+=(int)(sample*s->gain[c]);
   }
   s->phase+=s->step;
   uint64_t end=(uint64_t)(s->size/s->align)*44100;
   if(s->phase>=end){if(s->loop)s->phase%=end;else{s->playing=0;s->phase=0;}}
  }
  for(unsigned c=0;c<2;c++)out[2*j+c]=mix[c]>32767?32767:mix[c]<-32768?-32768:mix[c];
 }
}
#ifndef HOST_TEST
extern int lite_audio_start(void);
#endif
static void pcm_com(uint32_t obj,unsigned m){
 unsigned i=(obj-VOICE_BASE)/4;
 if(i>=VOICES||obj!=VOICE_BASE+4*i||!voices[i].refs)stop("PCM invalid object",obj);
 Voice *s=&voices[i];uint32_t b=ARG(2),c=ARG(3),v=0,n=1;
 switch(m){
 case 1:v=++s->refs;break;
 case 2:v=--s->refs;if(!v)s->playing=s->locked=0;break;
 case 4:n=3;if(b)MEM32(b)=(s->phase/44100)*s->align;if(c)MEM32(c)=((s->phase/44100+256)*s->align)%s->size;break;
 case 6:case 7:case 8:case 9:n=2;if(!b)v=DS_INVALID;
  else MEM32(b)=m==6?(uint32_t)s->volume:m==7?(uint32_t)s->pan:m==8?s->step:s->playing|(s->loop&&s->playing?4:0);
  break;
 case 11:{
  n=8;uint32_t p=ARG(4),len=ARG(5),q=ARG(6),len2=ARG(7),flags=ARG(8);
  if(flags&2){b=0;c=s->size;}
  if((flags&~2u)||s->locked||!p||!len||b>=s->size||!c||c>s->size||
    (c>s->size-b&&(!q||!len2))){v=DS_INVALID;break;}
  s->off=b;s->first=c>s->size-b?s->size-b:c;s->second=c-s->first;
  MEM32(p)=s->addr+b;MEM32(len)=s->first;
  if(q)MEM32(q)=s->second?s->addr:0;
  if(len2)MEM32(len2)=s->second;
  s->locked=1;break;
 }
 case 12:n=4;
#ifndef HOST_TEST
  if(lite_audio_start()){v=0x88780078u;break;}
#endif
  s->loop=ARG(4)&1;s->playing=1;break;
 case 13:n=2;if(b>=s->size||b%s->align)v=DS_INVALID;else s->phase=(uint64_t)(b/s->align)*44100;break;
 case 15:case 16:n=2;if((int32_t)b< -10000||(int32_t)b>(m==15?0:10000))v=DS_INVALID;
  else{if(m==15)s->volume=(int32_t)b;else s->pan=(int32_t)b;pcm_gains(s);}break;
 case 17:n=2;if(b&&(b<100||b>200000))v=DS_INVALID;else s->step=b?b:s->rate;break;
 case 18:s->playing=0;break;
 case 19:n=5;if(!s->locked||b!=s->addr+s->off||c>s->first||ARG(5)>s->second||(ARG(5)&&ARG(4)!=s->addr))v=DS_INVALID;
  else s->locked=0;break;
 case 20:break; /* RAM buffers cannot be lost */
 default:stop("PCM unsupported method",SB_CALL+m);
 }
 g_eax=v;g_esp+=4*(1+n);
 pl_event(PL_INFO,"PCM","voice=%u slot=%u result=%08x",i,m,v);
}
