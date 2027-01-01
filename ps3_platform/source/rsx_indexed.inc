#include "rsx_indexed.h"
#include "shaders/indexed_bin.h"
#include "rsx_sprite.h"
#include "../src/font.inc"
static int indexed_enabled,sprite_enabled;
static u32 atlas_off,palette_f_off,sprite_f_off;
static const rsxFragmentProgram *palette_fp=(const void*)palette_fpo,*sprite_fp=(const void*)sprite_fpo;
extern int sc_overlay_label(char label[24]);
static int local_fragment(const rsxFragmentProgram *p,u32 *offset){
 void *code;u32 bytes;
 rsxFragmentProgramGetUCode(p,&code,&bytes);
 if(!code||!bytes)return 0;
 void *local=rsxMemalign(64,bytes);
 if(!local||rsxAddressToOffset(local,offset)!=0)return 0;
 memcpy(local,code,bytes);return 1;
}
static const rsxVertexProgram *idx_vp=(const void*)indexed_vpo;
static const rsxFragmentProgram *idx_fp=(const void*)indexed_fpo;
static void *idx_vcode;
static u32 idx_f_off;
extern void sc_rgba_overlay(uint32_t*,unsigned,unsigned);
static void init_indexed(void){
 /* Use RSX transfer scaling by default. Indexed shader produced striped frames in RPCS3. */
 FILE *flag=fopen("/dev_hdd0/game/SCPC00403/USRDIR/RSX_INDEXED","rb");
 if(!flag){pl_event(PL_INFO,"RSX","transfer scaler selected");return;}
 fclose(flag);
 if(!upload)return;
 void *fp;u32 vs,fs;
 rsxVertexProgramGetUCode(idx_vp,&idx_vcode,&vs);
 rsxFragmentProgramGetUCode(idx_fp,&fp,&fs);
 if(!idx_vcode||!fp||!vs||!fs||rsxVertexProgramGetAttribIndex(idx_vp,"pos")!=0||
    rsxVertexProgramGetAttribIndex(idx_vp,"uv")!=8||rsxVertexProgramGetAttribIndex(idx_vp,"hud")!=9){
  pl_event(PL_WARN,"RSX","indexed shader metadata rejected");return;
 }
 void *local=rsxMemalign(64,fs);
 if(!local||rsxAddressToOffset(local,&idx_f_off)!=0)return;
 memcpy(local,fp,fs);
 indexed_enabled=1;
 pl_event(PL_INFO,"RSX","indexed palette + HUD composition enabled");
 flag=fopen("/dev_hdd0/game/SCPC00403/USRDIR/RSX_LEGACY_HUD","rb");
 if(flag){fclose(flag);return;}
 if(local_fragment(palette_fp,&palette_f_off)&&local_fragment(sprite_fp,&sprite_f_off)){
  uint32_t *atlas=rsxMemalign(128,ATLAS_STRIDE*ATLAS_H);
  if(atlas&&rsxAddressToOffset(atlas,&atlas_off)==0){
   atlas_build(atlas,font);__asm__ volatile("sync" ::: "memory");
   sprite_enabled=1;pl_event(PL_INFO,"RSX","local atlas sprite batch enabled");
  }
 }
}
static void indexed_texture(unsigned unit,unsigned fmt,unsigned w,unsigned h,unsigned stride,u32 off,int mono,int location){
 gcmTexture t={0};
 t.format=fmt|GCM_TEXTURE_FORMAT_LIN|GCM_TEXTURE_FORMAT_NRM;
 t.mipmap=1;t.dimension=GCM_TEXTURE_DIMS_2D;t.width=w;t.height=h;t.depth=1;
 t.location=location;t.pitch=stride;t.offset=off;
 unsigned a=GCM_TEXTURE_REMAP_COLOR_A,r=GCM_TEXTURE_REMAP_COLOR_R,g=GCM_TEXTURE_REMAP_COLOR_G,b=GCM_TEXTURE_REMAP_COLOR_B;
 if(mono){a=r=g=b=GCM_TEXTURE_REMAP_COLOR_B;}
 t.remap=GCM_TEXTURE_REMAP_MODE(GCM_TEXTURE_REMAP_ORDER_XYXY,a,r,g,b,2,2,2,2);
 rsxLoadTexture(context,unit,&t);
 rsxTextureControl(context,unit,GCM_TRUE,0,0,GCM_TEXTURE_MAX_ANISO_1);
 rsxTextureFilter(context,unit,0,GCM_TEXTURE_NEAREST,GCM_TEXTURE_NEAREST,GCM_TEXTURE_CONVOLUTION_QUINCUNX);
 rsxTextureWrapMode(context,unit,GCM_TEXTURE_CLAMP_TO_EDGE,GCM_TEXTURE_CLAMP_TO_EDGE,GCM_TEXTURE_CLAMP_TO_EDGE,GCM_TEXTURE_UNSIGNED_REMAP_NORMAL,GCM_TEXTURE_ZFUNC_ALWAYS,0);
}
/* Reusable unlit, alpha-blended textured rectangle batch. */
static void sprite_batch(const RSXSprite *rects,unsigned n,unsigned w,unsigned h){
 if(!n)return;
 rsxLoadFragmentProgramLocation(context,sprite_fp,sprite_f_off,GCM_LOCATION_RSX);
 indexed_texture(0,GCM_TEXTURE_FORMAT_A8R8G8B8,ATLAS_W,ATLAS_H,ATLAS_STRIDE,atlas_off,0,GCM_LOCATION_RSX);
 rsxSetBlendEquation(context,GCM_FUNC_ADD,GCM_FUNC_ADD);
 rsxSetBlendFunc(context,GCM_SRC_ALPHA,GCM_ONE_MINUS_SRC_ALPHA,GCM_ONE,GCM_ONE_MINUS_SRC_ALPHA);
 rsxSetBlendEnable(context,GCM_TRUE);
 rsxDrawVertexBegin(context,GCM_TYPE_TRIANGLES);
 static const unsigned corners[6]={0,1,2,2,1,3};
 for(unsigned i=0;i<n;i++)for(unsigned j=0;j<6;j++){
  unsigned k=corners[j];const RSXSprite *r=rects+i;
  unsigned x=(k&1)?r->w:0,y=(k&2)?r->h:0;
  f32 uv[2]={(float)(r->u+x)/ATLAS_W,(float)(r->v+y)/ATLAS_H};
  f32 pos[4]={2.0f*(r->x+x)/w-1.0f,1.0f-2.0f*(r->y+y)/h,0,1};
  rsxDrawVertex2f(context,8,uv);rsxDrawVertex4f(context,0,pos);
 }
 rsxDrawVertexEnd(context);rsxSetBlendEnable(context,GCM_FALSE);
}
static int indexed_present(const DD8 *s){
 if(!indexed_enabled)return 0;
 u64 start=sysGetSystemTime();
 uint8_t *data=(uint8_t*)upload+cur*SLOT_BYTES;
 unsigned stride=indexed_pack_frame(s,data,!sprite_enabled);
 if(!stride)return 0;
 RSXSprite rects[SPRITE_MAX];unsigned count=0;
 if(sprite_enabled){char label[24];if(sc_overlay_label(label))count=sprite_text(label,rects,SPRITE_MAX);}
 else sc_rgba_overlay((uint32_t*)(data+IDX_HUD),IDX_HUD_W,IDX_HUD_H);
 u64 packed=sysGetSystemTime();
 if(!ready_for_frame())return -1;
 u64 ready=sysGetSystemTime();
 unsigned dw=width,dh=width*s->h/s->w;
 if(dh>height){dh=height;dw=height*s->w/s->h;}
 if(!dw||!dh)return 0;
 unsigned left=(width-dw)/2,top=(height-dh)/2;
 /* Clear every GPU presentation, so mode changes cannot leave stale bars. */
 rsxSetColorMask(context,GCM_COLOR_MASK_R|GCM_COLOR_MASK_G|GCM_COLOR_MASK_B|GCM_COLOR_MASK_A);
 rsxSetDepthTestEnable(context,GCM_FALSE);rsxSetDepthWriteEnable(context,GCM_FALSE);
 rsxSetCullFaceEnable(context,GCM_FALSE);rsxSetBlendEnable(context,GCM_FALSE);
 rsxSetScissor(context,0,0,width,height);
 rsxSetClearColor(context,0xff000000u);
 rsxClearSurface(context,GCM_CLEAR_R|GCM_CLEAR_G|GCM_CLEAR_B|GCM_CLEAR_A);
 f32 vs[4]={dw*.5f,-dh*.5f,.5f,0},vo[4]={left+dw*.5f,top+dh*.5f,.5f,0};
 rsxSetViewport(context,left,top,dw,dh,0,1,vs,vo);
 rsxSetScissor(context,left,top,dw,dh);
 rsxLoadVertexProgram(context,idx_vp,idx_vcode);
 rsxLoadFragmentProgramLocation(context,sprite_enabled?palette_fp:idx_fp,sprite_enabled?palette_f_off:idx_f_off,GCM_LOCATION_RSX);
 __asm__ volatile("sync" ::: "memory");
 rsxInvalidateTextureCache(context,GCM_INVALIDATE_TEXTURE);
 u32 base=upload_off+cur*SLOT_BYTES;
 indexed_texture(0,GCM_TEXTURE_FORMAT_B8,s->w,s->h,stride,base,1,GCM_LOCATION_CELL);
 indexed_texture(1,GCM_TEXTURE_FORMAT_A8R8G8B8,256,1,1024,base+IDX_PAL,0,GCM_LOCATION_CELL);
 if(!sprite_enabled)indexed_texture(2,GCM_TEXTURE_FORMAT_A8R8G8B8,IDX_HUD_W,IDX_HUD_H,IDX_HUD_W*4,base+IDX_HUD,0,GCM_LOCATION_CELL);
 rsxDrawVertexBegin(context,GCM_TYPE_TRIANGLE_STRIP);
 for(unsigned i=0;i<4;i++){
  f32 uv[2]={(float)(i&1),(float)(i>>1)};
  f32 hud[2]={uv[0]*s->w/IDX_HUD_W,uv[1]*s->h/IDX_HUD_H};
  f32 pos[4]={2*uv[0]-1,1-2*uv[1],0,1};
  rsxDrawVertex2f(context,8,uv);rsxDrawVertex2f(context,9,hud);rsxDrawVertex4f(context,0,pos);
 }
 rsxDrawVertexEnd(context);
 if(sprite_enabled)sprite_batch(rects,count,s->w,s->h);
 borders_clean[cur]=0;
 send_flip();
 static u64 pack_us,wait_us,submit_us;static unsigned n,batch_total;
 batch_total+=count;
 pack_us+=packed-start;wait_us+=ready-packed;submit_us+=sysGetSystemTime()-ready;
 if(++n==300){pl_event(PL_INFO,"RSX","indexed 300 presents avg us pack=%u wait=%u submit=%u sprites=%u",
 (unsigned)(pack_us/n),(unsigned)(wait_us/n),(unsigned)(submit_us/n),batch_total);batch_total=0;pack_us=wait_us=submit_us=0;n=0;}
 return 1;
}
