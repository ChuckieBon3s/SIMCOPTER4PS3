/* Only the Classics _beginthread load job. Guest registers are process globals,
   so run the job synchronously at ResumeThread, never on a native thread. */
#define LOADER_HANDLE 0x64000002u
static uint32_t loader_ctx;
static int loading;
static void run_loader(void){
 uint32_t arg=MEM32(loader_ctx+0x4c);
 uint32_t save[]={g_eax,g_ebx,g_ecx,g_edx,g_edi,g_esi,g_esp,g_ebp,g_cur_func,api,MEM32(g_fs_base)};
 int fp=g_fp_top; uint16_t cw=g_fpu_cw;double st[8];memcpy(st,g_st,sizeof st);
 loading=1;
 juliet_stage(10);pl_stage("CITY LOAD");
 pl_event(PL_INFO,"LOAD","start 004112F0 arg=%08x",arg);
 g_esp=0xaffff8;MEM32(g_esp)=0;MEM32(g_esp+4)=arg;
 MEM32(g_fs_base)=~0u;g_fp_top=0;
 sub_004112F0();
 if(g_esp!=0xaffffc)stop("LOAD STACK",g_esp);
 pl_event(PL_INFO,"LOAD","returned result=%08x progress=%u",MEM32(arg),MEM32(arg+4));
 g_eax=save[0];g_ebx=save[1];g_ecx=save[2];g_edx=save[3];g_edi=save[4];g_esi=save[5];
 g_esp=save[6];g_ebp=save[7];g_cur_func=save[8];api=save[9];MEM32(g_fs_base)=save[10];
 g_fp_top=fp;g_fpu_cw=cw;memcpy(g_st,st,sizeof st);
 loading=0;loader_ctx=0;
 if(MEM32(arg)==1)wide_begin();
 juliet_stage(11);pl_stage("CITY LOADER RETURNED");
}
