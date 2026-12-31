/* Host-only optional counters for the two span-renderer regions already
 * identified in the supplied lift driver's notes. No undocumented ABI read. */
#ifdef HOST_TEST
static int geom_profile_active;
static uint32_t geom_profile_counts[2][0x8000];
static void geom_profile_on(void){geom_profile_active=getenv("SC_GEOM_PROFILE")!=NULL;}
static void geom_profile_enter(uint32_t va){
 if(!geom_profile_active)return;
 const uint32_t base[2]={0x00475000u,0x004EF000u};
 for(unsigned i=0;i<2;i++)if(va>=base[i]&&va-base[i]<0x8000u)
  geom_profile_counts[i][va-base[i]]++;
}
static void geom_profile_dump(void){
 if(!geom_profile_active)return;
 const uint32_t base[2]={0x00475000u,0x004EF000u};
 uint64_t total=0;
 for(unsigned r=0;r<2;r++)for(unsigned i=0;i<0x8000;i++)total+=geom_profile_counts[r][i];
 printf("GEOMETRY PROFILE: documented span regions entries=%llu\n",(unsigned long long)total);
 for(unsigned rank=0;rank<12;rank++){
  uint32_t best=0;unsigned ri=0,ix=0;
  for(unsigned r=0;r<2;r++)for(unsigned i=0;i<0x8000;i++)if(geom_profile_counts[r][i]>best){
   best=geom_profile_counts[r][i];ri=r;ix=i;
  }
  if(!best)break;
  printf("GEOMETRY PROFILE: %08x entries=%u\n",base[ri]+ix,best);
  geom_profile_counts[ri][ix]=0;
 }
}
#else
#define geom_profile_on() ((void)0)
#define geom_profile_enter(a) ((void)0)
#define geom_profile_dump() ((void)0)
#endif
