/* Cooperative multimedia callback delivery on the only guest thread. */
static struct {uint32_t proc,user,repeat;uint64_t due,period;} timers[16];
static void timer_pump(void){
 static int busy;
 if(busy)return;
 busy=1;
 uint64_t now=usec();
 for(unsigned i=0;i<16;i++){
  if(!timers[i].proc||timers[i].due>now)continue;
  uint32_t proc=timers[i].proc,user=timers[i].user;
  if(timers[i].repeat)timers[i].due=now+timers[i].period;
  else timers[i].proc=0;
  recomp_func_t f=recomp_lookup(proc);
  if(!f)stop("TIMER CALLBACK",proc);
  unsigned saved=api;
  uint32_t sp=g_esp,cur=g_cur_func,r[]={g_eax,g_ebx,g_ecx,g_edx,g_esi,g_edi,g_ebp};
  g_esp-=24;MEM32(g_esp)=0;MEM32(g_esp+4)=i+1;MEM32(g_esp+8)=0;
  MEM32(g_esp+12)=user;MEM32(g_esp+16)=0;MEM32(g_esp+20)=0;
  f();if(g_esp!=sp)stop("TIMER STACK",proc);
  api=saved;g_cur_func=cur;g_eax=r[0];g_ebx=r[1];g_ecx=r[2];g_edx=r[3];g_esi=r[4];g_edi=r[5];g_ebp=r[6];
 }
 busy=0;
}
