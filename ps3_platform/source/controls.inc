#include "pad_state.h"
static int flight_mode,select_was_down,wide_latch;
static unsigned key_scan(unsigned vk){
 static const unsigned scans[256]={
  [13]=28,[27]=1,[32]=57,[37]=0x14b,[38]=0x148,[39]=0x14d,[40]=0x150,
  ['A']=30,['B']=48,['C']=46,['E']=18,['F']=33,['G']=34,['I']=23,['K']=37,
  ['M']=50,['N']=49,['Q']=16,['R']=19,['S']=31,['T']=20,['V']=47,['W']=17
 };
 return vk>=0x71&&vk<=0x78?vk-0x71+60:scans[vk];
}
static void pad_apply(uint32_t h,const SCPad *p){
 static unsigned last;
 unsigned now=p->up|(p->down<<1)|(p->cross<<2)|(p->triangle<<3)|(p->circle<<4);
 if(now!=last){pl_event(PL_INFO,"PAD","up=%d down=%d cross=%d triangle=%d circle=%d",p->up,p->down,p->cross,p->triangle,p->circle);last=now;}
 if(p->select&&!select_was_down){
  flight_mode=!flight_mode;
  pl_event(PL_INFO,"PAD","mode=%s",flight_mode?"flight":"menu");
 }
 select_was_down=p->select;
 /* Set projection before loading a city. Consume Cross until it is released. */
 if(!sc_in_world&&!flight_mode&&p->l2&&p->r2&&p->cross&&!wide_latch){
  sc_wide=!sc_wide;wide_latch=1;sc_wide_notice=usec()+2500000ull;
  pl_event(PL_INFO,"VIDEO","selected world width=%d",sc_wide?848:640);
 }
 if(!p->cross)wide_latch=0;
 unsigned char next[256]={0};
 next[27]=flight_mode&&p->start;
 if(!flight_mode){
  next[38]=p->up||p->ly< -28;next[40]=p->down||p->ly>28;
  next[37]=p->left||p->lx< -28;next[39]=p->right||p->lx>28;
  next[32]=p->square;next[27]=p->circle;next[13]=(p->cross&&!wide_latch)||p->start;
 }else{
  next[38]=p->ly< -28;next[40]=p->ly>28;
  next['A']=p->lx< -28;next['S']=p->lx>28;
  next[37]=p->rx< -28;next[39]=p->rx>28;
  next['I']=p->ry< -28;next['K']=p->ry>28;
  next['Q']=p->r2;next['W']=p->l2;
  next['N']=p->r1;next['R']=p->r3;next['M']=p->l3;
  next[p->l1?0x71:'T']=p->circle;next[p->l1?0x72:32]=p->cross;
  next[p->l1?0x73:'E']=p->triangle;next[p->l1?0x74:'B']=p->square;
  next[p->l1?0x75:'F']=p->up;next[p->l1?0x76:'V']=p->right;
  next[p->l1?0x77:'G']=p->down;next[p->l1?0x78:'C']=p->left;
 }
 /* Release old bindings before pressing the new layer. Retry on queue overflow. */
 for(int down=0;down<=1;down++)for(unsigned vk=0;vk<256;vk++)
  if(next[vk]==down&&mq_held[vk]!=down)mq_key(h,vk,key_scan(vk),down);
}
