#include <stdio.h>
#include <assert.h>
#include "recomp_types.h"
unsigned char sc_guest_ram[32u*1024*1024];
static unsigned failures;
void *hle_bounded_ptr(uint32_t addr,uint64_t width){ failures++;return NULL; }
static unsigned parity(unsigned v){unsigned p=1;for(int j=0;j<8;j++)p^=(v>>j)&1;return p;}
int main(void){
 for(unsigned i=0;i<256;i++)assert(recomp_parity8(i)==parity(i));
 for(unsigned i=0;i<65536;i++)for(unsigned c=0;c<2;c++){
  unsigned a=(i&255)*0x01010101u,b=(i>>8)*0x01010101u;
  for(int sub=0;sub<2;sub++){
   int64_t r=sub?(int64_t)a-b-c:(int64_t)a+b+c;
   int64_t sr=sub?(int64_t)(int32_t)a-(int32_t)b-c:(int64_t)(int32_t)a+(int32_t)b+c;
   unsigned v=r;
   unsigned af=sub?((a&15)<(b&15)+c):((a&15)+(b&15)+c>15);
   unsigned flags=0x202u|(r<0||r>UINT32_MAX)|(parity(v)<<2)|(af<<4)|((v==0)<<6)|((v>>31)<<7)|((sr<INT32_MIN||sr>INT32_MAX)<<11);
   assert(flags==(sub?recomp_flags_sbb(a,b,c):recomp_flags_adc(a,b,c)));
  }
 }
 unsigned n=sizeof sc_guest_ram;
 for(unsigned w=1;w<=8;w*=2){
  assert(sc_checked(n-w,w)==sc_guest_ram+n-w);
  assert(!sc_checked(n-w+1,w)&&!sc_checked(UINT32_MAX,w));
 }
 assert(failures==8);
 MEM32(7)=0xabcdef01u; assert(sc_guest_ram[7]==1&&sc_guest_ram[10]==0xab&&MEM16(8)==0xcdef);
 puts("PASS 256 parity inputs, 262144 ADC/SBB cases, guest boundaries and unaligned LE");
}
