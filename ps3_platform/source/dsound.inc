static uint32_t primary_status;
/* Guest DirectSound primary and secondary buffers. */
#define DS_CALL 0x6f001000u
#define DS_VT 0x32000u
#define DS_OBJ 0x32100u
static unsigned sound_refs, primary_refs;
static uint32_t primary_format[5];
#define SB_OBJ 0x32104u
#define SB_VT 0x32200u
#define SB_CALL 0x6f001100u
static unsigned buffer_slot;
#include "pcm.inc"
static void buffer_com(void){unsigned m=buffer_slot,n=0;uint32_t v=0,a=ARG(1),b=ARG(2);if(a!=SB_OBJ){pcm_com(a,m);return;}if(!primary_refs)stop("DSOUND invalid buffer",a);switch(m){
case 1:n=1;v=++primary_refs;break;case 2:n=1;v=--primary_refs;break;
case 14:n=2;if(!b||MEM16(b)!=1||(MEM16(b+2)!=1&&MEM16(b+2)!=2)||(MEM16(b+14)!=8&&MEM16(b+14)!=16)){v=0x80070057u;break;}hle_bounded_ptr(b,16);for(unsigned i=0;i<4;i++)primary_format[i]=MEM32(b+4*i);break;
case 13:n=2;v=0x88780032u;break; /* DSERR_INVALIDCALL on primary */
case 9:n=2;if(b)MEM32(b)=primary_status;else v=0x80070057u;break;
case 12:n=4;primary_status=1|((ARG(4)&1)?4:0);v=0;break; /* primary mixer clock only; no PCM submitted */
case 18:n=1;primary_status=0;break;
default:stop("DSOUND buffer unsupported method",SB_CALL+m);}
g_eax=v;g_esp+=4*(1+n);pl_event(PL_INFO,"DSOUND_BUFFER","slot=%u result=%08x",m,v);}

static unsigned sound_slot;
static uint32_t sound_create(uint32_t guid,uint32_t out,uint32_t outer){
 if(!out)return 0x80070057u; MEM32(out)=0;
 if(guid||outer)return 0x80070057u;
 for(unsigned i=0;i<11;i++)MEM32(DS_VT+4*i)=DS_CALL+i;
 MEM32(DS_OBJ)=DS_VT;MEM32(out)=DS_OBJ;sound_refs++;return 0;
}
static void sound_com(void){
 unsigned m=sound_slot,n=0;uint32_t v=0x80004001u,a=ARG(1),b=ARG(2),c=ARG(3);
 if(a!=DS_OBJ||!sound_refs)stop("DSOUND invalid object",a);
 switch(m){
 case 0:n=3;if(c)MEM32(c)=0;v=0x80004002u;break;
 case 1:n=1;v=++sound_refs;break;
 case 2:n=1;v=--sound_refs;break;
 case 3:n=4;if(c)MEM32(c)=0;if(b&&c&&!ARG(4)&&!(MEM32(b+4)&1))v=pcm_create(b,c);else if(b&&c&&!ARG(4)&&MEM32(b)==20&&(MEM32(b+4)&1)&&!MEM32(b+8)&&!MEM32(b+16)){for(unsigned i=0;i<21;i++)MEM32(SB_VT+i*4)=SB_CALL+i;MEM32(SB_OBJ)=SB_VT;primary_refs++;MEM32(c)=SB_OBJ;v=0;}else v=0x80070057u;break;
 case 4:n=2;if(b&&MEM32(b)==96){memset(hle_bounded_ptr(b,96),0,96);MEM32(b)=96;MEM32(b+4)=0x20;MEM32(b+8)=11025;MEM32(b+12)=48000;v=0;}else v=0x80070057u;break;
 case 6:n=3;v=(window_slot(b)>=0&&c>=1&&c<=4)?0:0x80070057u;break;
 default:stop("DSOUND unsupported method",DS_CALL+m);
 }
 g_eax=v;g_esp+=4*(1+n);pl_event(PL_INFO,"DSOUND","slot=%u result=%08x",m,v);
}
