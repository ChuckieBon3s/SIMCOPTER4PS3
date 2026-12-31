#define CHECK_MQ(expr) do { if(!(expr)){fprintf(stderr,"queue check failed at line %d\n",__LINE__);return 1;} } while(0)
static int test_messages(void){
 g_mem_base=(ptrdiff_t)(uintptr_t)mem;
 if(setjmp(unwind)){fprintf(stderr,"stop %s %08x\n",reason,stop_va);return 1;}
 const uint32_t p=0x1000,h=0x60050000;
 windows[0].handle=h;windows[0].proc=0x45c610;
 windows[1].handle=h+1;windows[1].style=0x40000000;windows[1].parent=h;
 MEM32(0x62b808)=0x62b808;MEM32(0x62b804)=0x62b804;
 MEM32(p)=99;MEM32(p+28)=99;
 CHECK_MQ(!INV(0x62b82c,p,0,0,0,1)&&MEM32(p)==99);
 CHECK_MQ(!INV(0x62b80c,0x123,0,0,0));
 CHECK_MQ(INV(0x62b80c,0,0x401,7,8));
 CHECK_MQ(INV(0x62b80c,h+1,0x402,0x12345678,~0u));
 CHECK_MQ(INV(0x62b82c,p,h,0x402,0x402,0)&&mq_count==2);
 CHECK_MQ(MEM32(p)==h+1&&MEM32(p+4)==0x402&&mem[p+8]==0x78&&mem[p+11]==0x12);
 CHECK_MQ(MEM32(p+12)==~0u&&!MEM32(p+20)&&!MEM32(p+24)&&MEM32(p+28)==99);
 CHECK_MQ(INV(0x62b82c,p,h,0,0,1)&&mq_count==1);
 CHECK_MQ(INV(0x62b82c,p,~0u,0,0,1)&&MEM32(p+4)==0x401);
 CHECK_MQ(INV(0x62b80c,h,0x81,0,0)&&INV(0x62b82c,p,0,0,0,1));
 CHECK_MQ(INV(0x62b834,p)==1&&INV(0x62b7fc,h,0x81,0,0)==1);
 mq_key(h,13,28,1);
 CHECK_MQ(INV(0x62b838,13)==0xffff8001u&&INV(0x62b838,13)==0xffff8000u);
 CHECK_MQ(INV(0x62b82c,p,0,0,0,1)&&INV(0x62b800,13)==0xffff8000u);
 CHECK_MQ(INV(0x62b824,p)&&INV(0x62b82c,p,0,0,0,1)&&MEM32(p+4)==258&&MEM32(p+8)==13);
 mq_key(h,13,28,0);
 CHECK_MQ(INV(0x62b82c,p,0,0,0,1)&&!INV(0x62b800,13)&&MEM32(p+12)==0xc01c0001);
 for(unsigned i=0;i<MQ_CAP;i++)CHECK_MQ(INV(0x62b80c,h,0x401,i,0));
 CHECK_MQ(!INV(0x62b80c,h,0x401,0,0));
 INV(0x62b81c,42);
 CHECK_MQ(INV(0x62b82c,p,0,1,2,0)&&MEM32(p+4)==18&&MEM32(p+8)==42);
 for(unsigned i=0;i<MQ_CAP;i++)CHECK_MQ(INV(0x62b82c,p,0,0,0,1)&&MEM32(p+8)==i);
 CHECK_MQ(INV(0x62b82c,p,0,0,0,1)&&MEM32(p+4)==18&&!INV(0x62b82c,p,0,0,0,1));
 puts("PASS queue filtering, guest layout, FIFO, overflow, quit, keys, translation, lifted window dispatch and stack cleanup");
 return 0;
}
#include "test_controls.inc"
#undef CHECK_MQ
