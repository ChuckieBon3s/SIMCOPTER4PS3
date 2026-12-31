/* Generic RSX geometry pass, included by the PSL1GHT backend. The caller
 * owns the display/depth surfaces and must wait for the previous flip. */
#include "../geometry/geometry.h"
#include "../geometry/geometry_bin.h"
typedef struct {
 const rsxVertexProgram *vp;
 const rsxFragmentProgram *fp;
 const rsxProgramConst *rows[4];
 void *vcode,*vertices,*texture;
 u32 vertex_off,frag_off,tex_off,count;
 int initialized;
} RSXGeometry;
static RSXGeometry geom;
static int geo_rs_init(const GeoMesh *mesh,const uint32_t *tex){
 if(!geo_validate(mesh)||!tex||geom.initialized)return 0;
 geom.vp=(const void*)geometry_vpo;geom.fp=(const void*)geometry_fpo;
 u32 vs,fs;void *fp;
 rsxVertexProgramGetUCode(geom.vp,&geom.vcode,&vs);
 rsxFragmentProgramGetUCode(geom.fp,&fp,&fs);
 if(!vs||!fs||!geom.vcode||!fp)return 0;
 const char *names[4]={"row0","row1","row2","row3"};
 for(int i=0;i<4;i++)if(!(geom.rows[i]=rsxVertexProgramGetConst(geom.vp,names[i])))return 0;
 if(rsxVertexProgramGetAttribIndex(geom.vp,"pos")!=0||rsxVertexProgramGetAttribIndex(geom.vp,"uv")!=8||rsxVertexProgramGetAttribIndex(geom.vp,"color")!=3)return 0;
 void *fragment=rsxMemalign(64,fs);
 geom.vertices=rsxMemalign(128,mesh->count*sizeof(GeoVertex));
 geom.texture=rsxMemalign(128,GEOM_TEX_W*GEOM_TEX_H*4);
 if(!fragment||!geom.vertices||!geom.texture)return 0;
 if(rsxAddressToOffset(fragment,&geom.frag_off)||rsxAddressToOffset(geom.vertices,&geom.vertex_off)||rsxAddressToOffset(geom.texture,&geom.tex_off))return 0;
 memcpy(fragment,fp,fs);memcpy(geom.vertices,mesh->v,mesh->count*sizeof(GeoVertex));
 memcpy(geom.texture,tex,GEOM_TEX_W*GEOM_TEX_H*4);
 __asm__ volatile("sync" ::: "memory");
 geom.count=mesh->count;geom.initialized=1;return 1;
}
static int geo_rs_draw(const GeoMatrix *m){
 if(!geom.initialized||!m)return 0;
 rsxSetColorMask(context,GCM_COLOR_MASK_R|GCM_COLOR_MASK_G|GCM_COLOR_MASK_B|GCM_COLOR_MASK_A);
 rsxSetScissor(context,0,0,width,height);
 f32 scale[4]={width*.5f,-height*.5f,.5f,0},shift[4]={width*.5f,height*.5f,.5f,0};
 rsxSetViewport(context,0,0,width,height,0,1,scale,shift);
 rsxSetDepthWriteEnable(context,GCM_TRUE);rsxSetDepthTestEnable(context,GCM_TRUE);
 rsxSetDepthFunc(context,GCM_LESS);rsxSetCullFaceEnable(context,GCM_FALSE);rsxSetBlendEnable(context,GCM_FALSE);
 rsxSetClearColor(context,0xff233f59u);rsxSetClearDepthStencil(context,0xffffffffu);
 rsxClearSurface(context,GCM_CLEAR_R|GCM_CLEAR_G|GCM_CLEAR_B|GCM_CLEAR_A|GCM_CLEAR_Z);
 rsxLoadVertexProgram(context,geom.vp,geom.vcode);
 for(int i=0;i<4;i++)rsxSetVertexProgramParameter(context,geom.vp,geom.rows[i],m->row[i]);
 rsxLoadFragmentProgramLocation(context,geom.fp,geom.frag_off,GCM_LOCATION_RSX);
 rsxInvalidateTextureCache(context,GCM_INVALIDATE_TEXTURE);
 indexed_texture(0,GCM_TEXTURE_FORMAT_A8R8G8B8,GEOM_TEX_W,GEOM_TEX_H,GEOM_TEX_W*4,geom.tex_off,0,GCM_LOCATION_RSX);
 rsxBindVertexArrayAttrib(context,0,0,geom.vertex_off+offsetof(GeoVertex,x),sizeof(GeoVertex),3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
 rsxBindVertexArrayAttrib(context,8,0,geom.vertex_off+offsetof(GeoVertex,u),sizeof(GeoVertex),2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
 rsxBindVertexArrayAttrib(context,3,0,geom.vertex_off+offsetof(GeoVertex,r),sizeof(GeoVertex),4,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
 /* Batch counts on triangle boundaries; avoid very long single draw commands. */
 for(u32 start=0;start<geom.count;){
  u32 count=geom.count-start;if(count>3072)count=3072;
  rsxDrawVertexArray(context,GCM_TYPE_TRIANGLES,start,count);start+=count;
 }
 rsxSetDepthTestEnable(context,GCM_FALSE);rsxSetDepthWriteEnable(context,GCM_FALSE);
 return 1;
}
int geometry_upload(const GeoMesh *m,const uint32_t *tex){
 int ok=geo_rs_init(m,tex);
 pl_event(ok?PL_INFO:PL_ERROR,"GEOMETRY","upload ok=%d vertices=%u bytes=%u",ok,ok?geom.count:0,ok?geom.count*(unsigned)sizeof(GeoVertex):0);
 return ok;
}
int geometry_present(const GeoMatrix *m){
 if(!ready_for_frame())return 0;
 if(!geo_rs_draw(m))return 0;
 borders_clean[cur]=0;send_flip();return 1;
}
