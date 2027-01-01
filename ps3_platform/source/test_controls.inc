static int test_controls(void){
 uint32_t h=0x60050000;
 SCPad chord={.l2=1,.r2=1,.cross=1};
 sc_wide=0;pad_apply(h,&chord);CHECK_MQ(!sc_wide&&!mq_held[32]);
 pad_apply(h,&chord);CHECK_MQ(!sc_wide&&!mq_held[32]);
 chord.l2=0;pad_apply(h,&chord);CHECK_MQ(!mq_held[32]);
 pad_apply(h,&(SCPad){0});
 chord.l2=1;pad_apply(h,&chord);CHECK_MQ(!sc_wide&&!mq_held[32]);
 pad_apply(h,&(SCPad){0});
 SCPad p={.cross=1,.up=1};
 pad_apply(h,&p);
 CHECK_MQ(mq_count==2&&mq_held[32]&&mq_held[38]);
 pad_apply(h,&p);CHECK_MQ(mq_count==2);
 p.select=1;pad_apply(h,&p);pad_apply(h,&p);
 CHECK_MQ(flight_mode&&mq_held['F']&&!mq_held[38]);
 p=(SCPad){.lx=-28,.ry=28};pad_apply(h,&p);
 CHECK_MQ(!mq_held['A']&&!mq_held['K']);
 p=(SCPad){.lx=-29,.ly=-29,.rx=29,.ry=29,.l3=1,.r3=1,.r2=1,.l2=1,.start=1,.r1=1,
 .cross=1,.circle=1,.square=1,.triangle=1,.up=1,.right=1,.down=1,.left=1};
 pad_apply(h,&p);
 CHECK_MQ(mq_held[27]&&mq_held[38]&&mq_held[39]);
 for(const char *k="AKMRQWN TBEFVGC";*k;k++)CHECK_MQ(mq_held[(unsigned)*k]);
 p.l1=1;p.lx=29;p.ly=29;p.rx=-29;p.ry=-29;pad_apply(h,&p);
 CHECK_MQ(mq_held[40]&&mq_held[37]&&mq_held['S']&&mq_held['I']);
 for(unsigned i=0x71;i<=0x78;i++)CHECK_MQ(mq_held[i]&&key_scan(i)==60+i-0x71);
 for(const char *k=" TBEFVGC";*k;k++)CHECK_MQ(!mq_held[(unsigned)*k]);
 pad_apply(h,&(SCPad){0});
 for(unsigned i=0;i<256;i++)CHECK_MQ(!mq_held[i]);
 puts("PASS pad modes, axes, dead zone, flight bindings, L1, held buttons and disconnect");
 return 0;
}
