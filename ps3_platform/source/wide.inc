/* The software renderer rounds each half-resolution scanline to eight pixels.
   848/424 keeps both paths aligned. Legacy menus retain 640 logical pixels. */
enum { WORLD_W=848, EXTRA_W=WORLD_W-640 };
static void wide_begin(void){
 sc_in_world=1;
 pl_event(PL_INFO,"VIDEO","city projection %ux480",sc_wide?WORLD_W:640);
 if(!sc_wide)return;
 for(unsigned i=0;i<32;i++){
  DD8 *s=&ds[i].s;
  if(ds[i].refs && s->w==640 && s->h==480 && s->pitch==WORLD_W)s->w=WORLD_W;
 }
}

/* Bridge the space between the original instrument and map panels with
   a recessed air vent. Derive the metal tones from the current palette. */
static unsigned grey_index(const DD8 *s,unsigned tone){
 unsigned best=~0u,idx=0;
 for(unsigned i=0;i<256;i++){
  unsigned c=s->palette[i];
  int r=(int)((c>>16)&255)-(int)tone,g=(int)((c>>8)&255)-(int)tone,b=(int)(c&255)-(int)tone;
  unsigned err=r*r+g*g+b*b;
  if(err<best){idx=i;best=err;}
 }
 return idx;
}
static void vent(DD8 *s){
 const DD8 *front=s;
 for(int i=0;i<32;i++)if(ds[i].refs&&ds[i].primary){front=&ds[i].s;break;}
 static uint32_t palette[256];
 static uint8_t tile[80][205];
 static int valid;
 if(!valid||memcmp(palette,front->palette,sizeof palette)){
 memcpy(palette,front->palette,sizeof palette);
 unsigned char ink[7];
 for(unsigned i=0;i<7;i++)ink[i]=grey_index(front,(unsigned[]){4,19,32,46,64,87,128}[i]);
 for(int y=0;y<80;y++){
  uint8_t *row=tile[y];
  for(int x=0;x<205;x++){
   int level=3+((x*7+y*11)%19==0);
   if(y<5)level=(int[]){0,5,4,3,1}[y];
   else if(y>=76)level=y==76?5:1;
   else if(x<3||x>=202)level=1;
   else if(y>=16&&y<66&&x>=17&&x<188){
    int blade=(y-16)%6;
    level=blade<2?0:blade==2?5:blade==3?3:1;
    if((x-17)%42<3)level=(x-17)%42==0?5:2;
   }else{
    int dx=(x<100?x-9:x-195),dy=(y<40?y-10:y-71);
    if(dx*dx+dy*dy<8)level=dy<0?6:1;
   }
   row[x]=ink[level];
  }
 }
 valid=1;
 }
 for(unsigned y=0;y<80;y++)
  memcpy(s->pixels+(y+400)*s->pitch+458,tile[y],sizeof tile[y]);
}
static void wide_rect(DD8 *dst,const DD8 *src,int *r){
 if(dst->w!=WORLD_W||dst->h!=480)return;
 if(src->w==WORLD_W&&src->h==480&&r[0]==0&&r[1]==0&&r[2]==640&&r[3]==480){
  r[2]=WORLD_W;
  return;
 }
 if(MEM32(0x5017bc)!=400)return;
 if(src->w==458&&src->h==82&&r[0]==0&&r[1]==398)vent(dst);
 if(r[0]>=454&&r[2]<=640&&src->w<=186){
  r[0]+=EXTRA_W;r[2]+=EXTRA_W;
 }
}
