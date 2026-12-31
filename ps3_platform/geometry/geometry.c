#include "geometry.h"
#include <math.h>
#include <string.h>
static void norm(float v[3]){float l=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(l>0){v[0]/=l;v[1]/=l;v[2]/=l;}}
static float dot(const float a[3],const float b[3]){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static void cross(const float a[3],const float b[3],float c[3]){c[0]=a[1]*b[2]-a[2]*b[1];c[1]=a[2]*b[0]-a[0]*b[2];c[2]=a[0]*b[1]-a[1]*b[0];}
void geo_camera(GeoMatrix *o,float ex,float ey,float ez,float tx,float ty,float tz,float a,float n,float f){
 float eye[3]={ex,ey,ez},dir[3]={tx-ex,ty-ey,tz-ez},up[3]={0,1,0},right[3],u[3];
 norm(dir);cross(dir,up,right);norm(right);cross(right,dir,u);
 float view[4][4]={{right[0],right[1],right[2],-dot(right,eye)},
 {u[0],u[1],u[2],-dot(u,eye)},{-dir[0],-dir[1],-dir[2],dot(dir,eye)},{0,0,0,1}};
 float q=1.732050808f; /* 60-degree vertical FOV */
 for(int i=0;i<4;i++){
  o->row[0][i]=q/a*view[0][i];o->row[1][i]=q*view[1][i];
  o->row[2][i]=(f+n)/(n-f)*view[2][i]+2*f*n/(n-f)*view[3][i];
  o->row[3][i]=-view[2][i];
 }
}
int geo_box(GeoMesh*m,float x,float y,float z,float w,float h,float d,float r,float g,float b){
 if(!m||!m->v||m->count>m->cap||m->cap-m->count<36||w<=0||h<=0||d<=0)return 0;
 const float p[8][3]={{x,y,z},{x+w,y,z},{x,y+h,z},{x+w,y+h,z},
 {x,y,z+d},{x+w,y,z+d},{x,y+h,z+d},{x+w,y+h,z+d}};
 static const unsigned faces[6][4]={{0,1,2,3},{5,4,7,6},{4,0,6,2},{1,5,3,7},{2,3,6,7},{4,5,0,1}};
 static const unsigned corners[6]={0,1,2,2,1,3};
 static const float shade[6]={.78f,.69f,.58f,.9f,1,.4f};
 for(unsigned f=0;f<6;f++)for(unsigned j=0;j<6;j++){
  unsigned k=corners[j];const float *a=p[faces[f][k]];
  m->v[m->count++]=(GeoVertex){a[0],a[1],a[2],(float)(k&1),(float)(k>>1),r*shade[f],g*shade[f],b*shade[f],1};
 }
 return 1;
}
int geo_demo(GeoMesh*m,unsigned side){
 if(!m||side==0||side>63)return 0;
 size_t needed=((size_t)side*side+1)*36;
 if(!m->v||m->cap<needed)return 0;
 m->count=0;
 float extent=side*4.0f;
 if(!geo_box(m,-extent/2,-.5f,-extent/2,extent,.5f,extent,.38f,.46f,.40f))return 0;
 for(unsigned z=0;z<side;z++)for(unsigned x=0;x<side;x++){
  unsigned seed=(x*73+z*151+x*z*17)%13;
  float h=2+seed*.55f;
  float color=(float)((x*19+z*11)%7)/7;
  if(!geo_box(m,x*4.f-extent/2+.7f,0,z*4.f-extent/2+.7f,2.6f,h,2.6f,.45f+.35f*color,.65f,.82f-.3f*color))return 0;
 }
 return 1;
}
void geo_texture(uint32_t *p){
 for(unsigned y=0;y<GEOM_TEX_H;y++)for(unsigned x=0;x<GEOM_TEX_W;x++){
  unsigned c=((x%16>2&&x%16<13)&&(y%16>3&&y%16<11))?172:237;
  p[y*GEOM_TEX_W+x]=0xff000000u|c*0x10101u;
 }
}
int geo_validate(const GeoMesh*m){
 if(!m||!m->v||!m->count||m->count>m->cap||m->count>GEOM_MAX_VERTICES||m->count%3)return 0;
 for(size_t i=0;i<m->count;i++){
  const GeoVertex *v=&m->v[i];
  if(!isfinite(v->x)||!isfinite(v->y)||!isfinite(v->z)||!isfinite(v->u)||!isfinite(v->v)||!isfinite(v->r)||!isfinite(v->g)||!isfinite(v->b)||!isfinite(v->a))return 0;
 }
 return 1;
}
