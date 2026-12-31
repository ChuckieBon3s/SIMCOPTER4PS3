#define GDI_CHECK(x) do{if(!(x)){fprintf(stderr,"GDI test failed on line %d\n",__LINE__);return 1;}}while(0)
static int gdi_test(void){
 g_mem_base=(ptrdiff_t)(uintptr_t)mem;
 if(setjmp(unwind))return 1;
 uint32_t d=INV(0x62b7a8,0),r=0x1500;
 uint32_t f=INV(0x62b5b4,-16,8,0,0,400,0,0,0,0,0,0,0,0,0);
 GDI_CHECK(d&&f&&INV(0x62b5a4,d,f)==SYSTEM_FONT&&!INV(0x62b574,f));
 GDI_CHECK(!INV(0x62b5a4,d,0x123)&&INV(0x62b57c,d,0x1600)&&MEM32(0x1600)==16);
 strcpy((char*)mem+0x1400,"ABC ABC");MEM32(r+8)=25;MEM32(r+12)=100;
 GDI_CHECK(INV(0x62b814,d,0x1400,~0u,r,0xc10)==32&&MEM32(r+8)==24&&MEM32(r+12)==32);
 GDI_CHECK(INV(0x62b5a4,d,SYSTEM_FONT)==f&&INV(0x62b574,f));
 GDI_CHECK(INV(0x62b588,d,255,4,0x1700)==1&&MEM32(0x1700)==0xffffff);
 GDI_CHECK(!INV(0x62b554,0,0x1000,0));
 uint32_t dd=MEM32(0x1000);
 MEM32(0x1100)=108;MEM32(0x1108)=40;MEM32(0x110c)=40;
 GDI_CHECK(!INV(METHOD(dd,6),dd,0x1100,0x1004,0));
 uint32_t obj=MEM32(0x1004);
 GDI_CHECK(!INV(METHOD(obj,17),obj,0x1008));
 uint32_t h=MEM32(0x1008);
 GDI_CHECK(INV(0x62b59c,h,0xffffff)==0&&INV(0x62b5a0,h,1)==2);
 GDI_CHECK(INV(0x62b814,h,0x1400,3,r,0x20)==16);
 GDI_CHECK(memchr(ds[0].s.pixels,255,1600));
 GDI_CHECK(!INV(METHOD(obj,26),obj,h)&&!INV(0x62b5a4,h,SYSTEM_FONT));
 puts("PASS GDI font lifetime, metrics, wrapping, palette bounds, indexed drawing, DC release");
 return 0;
}
#undef GDI_CHECK
