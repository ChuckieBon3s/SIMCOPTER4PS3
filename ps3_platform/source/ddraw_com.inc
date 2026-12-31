/* Guest IDirectDraw v1 ABI. No host pointers in guest memory. */
#define DDERR 0x80004001u
#define DDINVAL 0x80070057u
#define DDVT 0x30000u
#define DDOBJ 0x31000u
#define DDCALL 0x6f000000u
static struct {DD8 s;uint32_t pixels,refs,key,palette,clipper;int locked,primary,hasdc;} ds[32];
static struct {uint8_t entries[1024];unsigned refs;} dp[16];
static struct {unsigned refs;uint32_t hwnd;int changed;} dc[16];
static unsigned ddrefs,ddw=640,ddh=480,ddslot,ddkind,ddframes;
static uint32_t ddobj(unsigned kind,unsigned i){return DDOBJ+kind*0x100+i*4;}
static void ddinit(void){for(unsigned k=0;k<4;k++)for(unsigned i=0;i<40;i++)MEM32(DDVT+k*0x100+i*4)=DDCALL+k*0x100+i;}
static uint32_t ddmake(unsigned k,unsigned i){uint32_t a=ddobj(k,i);MEM32(a)=DDVT+k*0x100;return a;}
static int ddrect(uint32_t p,DD8*s,int*r){if(!p){r[0]=r[1]=0;r[2]=s->w;r[3]=s->h;return 1;}for(int i=0;i<4;i++)r[i]=(int32_t)MEM32(p+i*4);return r[0]>=0&&r[1]>=0&&r[2]>r[0]&&r[3]>r[1]&&(unsigned)r[2]<=s->w&&(unsigned)r[3]<=s->h;}
#include "wide.inc"
static void ddshow(DD8*s){
 if(sc_in_world&&s->w==(sc_wide?WORLD_W:640))fps_sample(usec());
#ifndef HOST_TEST
 if(dd8_present(s))stop("PRESENT FAILED",ddframes);
#endif
 ddframes++;last_progress=calls;}
static uint32_t ddcreate(uint32_t out){if(!out)return DDINVAL;ddinit();ddrefs++;MEM32(out)=ddmake(0,0);return 0;}
static void gdi_release(unsigned i);
static void ddcom(void){uint32_t a=ARG(1),b=ARG(2),c=ARG(3),d=ARG(4),v=DDERR;unsigned n=0,k=ddkind,m=ddslot;unsigned i=(a-ddobj(k,0))/4;static const unsigned counts[4][40]={{3,1,1,1,4,4,4,3,1,1,2,2,3,2,2,1,1,3,4,1,1,1,3,4,2},{3,1,1,2,2,6,4,6,3,3,2,2,3,2,2,3,2,2,2,2,2,2,2,2,5,2,1,2,2,2,3,2,2,2,2,2},{3,1,1,2,5,3,5},{3,1,1,4,2,3,2,3,3}};
 if(m>=40||!(n=counts[k][m]))stop("DDRAW unknown method",DDCALL+k*256+m);
 if(a!=ddobj(k,i)||(k==0?(i!=0||!ddrefs):k==1?(i>=32||!ds[i].refs):k==2?(i>=16||!dp[i].refs):(i>=16||!dc[i].refs)))stop("DDRAW invalid object",a);
 unsigned *refs=k==0?&ddrefs:k==1?&ds[i].refs:k==2?&dp[i].refs:&dc[i].refs;
 if(m==1)v=++*refs;else if(m==2){v=--*refs;if(!v&&k==1&&ds[i].clipper){dc[(ds[i].clipper-ddobj(3,0))/4].refs--;ds[i].clipper=0;}}else if(m==0){if(c)MEM32(c)=0;v=0x80004002u;}else if(k==0){switch(m){
 case 4:if(c&&!d&&!b){for(unsigned j=0;j<16;j++)if(!dc[j].refs){dc[j].refs=1;dc[j].hwnd=0;dc[j].changed=1;MEM32(c)=ddmake(3,j);v=0;break;}}break;
 case 5:n=5;if(d&&!ARG(5)){for(unsigned j=0;j<16;j++)if(!dp[j].refs){dp[j].refs=1;if(c)memcpy(dp[j].entries,hle_bounded_ptr(c,1024),1024);else memset(dp[j].entries,0,1024);MEM32(d)=ddmake(2,j);v=0;break;}}break;
 case 6: n=4;if(b&&c&&!d&&MEM32(b)==108){unsigned caps=MEM32(b+104),w=MEM32(b+12),h=MEM32(b+8);if(caps&0x200){w=ddw;h=ddh;}if(w&&h&&w<=2048&&h<=2048&&!(caps&0x10)){for(unsigned j=0;j<32;j++)if(!ds[j].refs){if(sc_wide&&w==320&&h==240)w=WORLD_W/2;uint32_t pitch=w==640&&h==480?WORLD_W:(w+3u)&~3u, bytes=pitch*h;uint32_t p=allocate(bytes,8);if(!p)break;memset(&ds[j],0,sizeof ds[j]);ds[j].refs=1;ds[j].pixels=p;ds[j].primary=!!(caps&0x200);dd8_init(&ds[j].s,hle_bounded_ptr(p,bytes),bytes,w,h,pitch);MEM32(c)=ddmake(1,j);v=0;break;}}}break;
 case 11:{n=3;v=0;uint32_t ptrs[2]={b,c};for(unsigned j=0;j<2;j++){uint32_t p=ptrs[j];if(!p)continue;unsigned sz=MEM32(p);if(sz<172||sz>512||(sz&3)){v=DDINVAL;break;}memset(hle_bounded_ptr(p,sz),0,sz);MEM32(p)=sz;/* conservative software capabilities; no hardware acceleration advertised */if(j==1){MEM32(p+4)=0x40;MEM32(p+24)=1;}}break;}
 case 19:n=1;v=0;break; /* RestoreDisplayMode */
 case 20:n=3;v=0;break; /* SetCooperativeLevel */
 case 21:n=4;if(b&&c&&b<=2048&&c<=2048&&d==8){ddw=b;ddh=c;v=0;}break;
 case 22:n=3;v=0;break; /* WaitForVerticalBlank */
 }}else if(k==1){DD8*s=&ds[i].s;int r[4],t[4];switch(m){

 case 5:if(ddrect(b,s,r)){unsigned flags=ARG(5);if(flags&0x400){uint32_t fx=ARG(6);if(fx&&dd8_fill(s,r[0],r[1],r[2]-r[0],r[3]-r[1],MEM32(fx+80))==0)v=0;}else if(c>=ddobj(1,0)&&c<ddobj(1,32)&&!(c&3)){unsigned j=(c-ddobj(1,0))/4;if(ds[j].refs)wide_rect(s,&ds[j].s,r);if(ds[j].refs&&ddrect(d,&ds[j].s,t)&&!(flags&~0x01028000u)&&(!(flags&0x20000)||(ARG(6)&&MEM32(ARG(6)+8)==0xcc0020))&&!dd8_blt(s,r[0],r[1],r[2]-r[0],r[3]-r[1],&ds[j].s,t[0],t[1],t[2]-t[0],t[3]-t[1],flags&0x8000?ds[j].key:-1))v=0;}if(!v&&ds[i].primary)ddshow(s);}break;
 case 11:n=3;if(!b){ddshow(s);v=0;}break;
 case 17:n=2;if(b&&!ds[i].locked&&!ds[i].hasdc){ds[i].hasdc=1;MEM32(b)=0x60020100u+i;v=0;}break;
 case 26:n=2;if(ds[i].hasdc&&b==0x60020100u+i){ds[i].hasdc=0;gdi_release(i);if(ds[i].primary)ddshow(s);v=0;}break;
 case 20:n=2;if(b){MEM32(b)=ds[i].palette;if(ds[i].palette)v=0;}break;
 case 22:n=2;if(b&&MEM32(b)==108){memset(hle_bounded_ptr(b,108),0,108);MEM32(b)=108;MEM32(b+4)=0x100f;MEM32(b+8)=s->h;MEM32(b+12)=s->w;MEM32(b+16)=s->pitch;MEM32(b+72)=32;MEM32(b+76)=0x20;MEM32(b+84)=8;v=0;}break;
 case 24:n=1;v=0;break; /* IsLost: guest RAM surface is persistent */
 case 25:n=5;if(c&&MEM32(c)==108&&!ds[i].locked&&!ds[i].hasdc&&ddrect(b,s,r)){memset(hle_bounded_ptr(c,108),0,108);MEM32(c)=108;MEM32(c+4)=0x180f;MEM32(c+8)=r[3]-r[1];MEM32(c+12)=r[2]-r[0];MEM32(c+16)=s->pitch;MEM32(c+36)=ds[i].pixels+r[1]*s->pitch+r[0];MEM32(c+72)=32;MEM32(c+76)=0x20;MEM32(c+84)=8;ds[i].locked=1;v=0;}break;
 case 28:n=2;if(!b||(b>=ddobj(3,0)&&b<ddobj(3,16)&&!(b&3)&&dc[(b-ddobj(3,0))/4].refs)){uint32_t old=ds[i].clipper;if(b)dc[(b-ddobj(3,0))/4].refs++;if(old)dc[(old-ddobj(3,0))/4].refs--;ds[i].clipper=b;v=0;}break;
 case 29:n=3;if(c&&MEM32(c)==MEM32(c+4)&&MEM32(c)<=255){ds[i].key=MEM32(c);v=0;}break;
 case 31:n=2;if(b>=ddobj(2,0)&&b<ddobj(2,16)&&!(b&3)){unsigned j=(b-ddobj(2,0))/4;if(dp[j].refs){ds[i].palette=b;dd8_palette(s,0,256,dp[j].entries);v=0;}}break;
 case 32:n=2;if(ds[i].locked){ds[i].locked=0;if(ds[i].primary)ddshow(s);v=0;}break;
 }}else if(k==2){if((m==4||m==6)&&ARG(5)&&c<=256&&d<=256-c){if(m==4)memcpy(hle_bounded_ptr(ARG(5),d*4),dp[i].entries+c*4,d*4);else{memcpy(dp[i].entries+c*4,hle_bounded_ptr(ARG(5),d*4),d*4);for(unsigned j=0;j<32;j++)if(ds[j].refs&&ds[j].palette==a)dd8_palette(&ds[j].s,0,256,dp[i].entries);}v=0;}}
 else if(k==3){switch(m){
 case 4:if(b){MEM32(b)=dc[i].hwnd;v=0;}break;
 case 6:if(b){MEM32(b)=dc[i].changed;dc[i].changed=0;v=0;}break;
 case 8:if(!b&&(!c||window_slot(c)>=0)){dc[i].hwnd=c;dc[i].changed=1;v=0;}break;
 }}
 g_eax=v;g_esp+=4*(1+n);if(v||ddframes<5||m==31)pl_event(PL_INFO,"DDRAW","kind=%u slot=%u result=%08x",k,m,v);if(v==DDERR)stop("DDRAW unsupported operation",DDCALL+k*256+m);
}
