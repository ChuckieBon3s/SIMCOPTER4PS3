#include "geometry.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
static void project(const GeoMatrix *m,const float p[4],float q[4]){
 for(int i=0;i<4;i++){q[i]=0;for(int j=0;j<4;j++)q[i]+=m->row[i][j]*p[j];}
}
int main(void){
 GeoMesh m={.cap=(32*32+1)*36};
 m.v=malloc(m.cap*sizeof *m.v);assert(m.v);
 assert(geo_demo(&m,32)&&geo_validate(&m));
 assert(m.count==36900&&m.count/3==12300);
 assert(sizeof(GeoVertex)==36&&offsetof(GeoVertex,u)==12&&offsetof(GeoVertex,r)==20);
 for(size_t i=0;i<m.count;i++){
  GeoVertex v=m.v[i];assert(v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1&&v.a==1);
  assert(v.r>=0&&v.r<=1&&v.g>=0&&v.g<=1&&v.b>=0&&v.b<=1);
 }
 size_t count=m.count;assert(!geo_box(&m,0,0,0,1,1,1,1,1,1)&&m.count==count);
 float save=m.v[0].x;m.v[0].x=NAN;assert(!geo_validate(&m));m.v[0].x=save;
 assert(geo_validate(&m));free(m.v);
 GeoMatrix mat;float q[4];geo_camera(&mat,0,0,10,0,0,0,16.f/9,1,100);
 float center[4]={0,0,0,1};project(&mat,center,q);assert(fabsf(q[0])<1e-5&&fabsf(q[1])<1e-5&&q[3]>0);
 float near[4]={0,0,9,1};project(&mat,near,q);assert(fabsf(q[2]/q[3]+1)<1e-5);
 float far[4]={0,0,-90,1};project(&mat,far,q);assert(fabsf(q[2]/q[3]-1)<1e-5);
 uint32_t tex[GEOM_TEX_W*GEOM_TEX_H];geo_texture(tex);
 unsigned dark=0,light=0;for(unsigned i=0;i<GEOM_TEX_W*GEOM_TEX_H;i++){assert(tex[i]>>24==255);dark+=tex[i]==0xffacacacu;light+=tex[i]==0xffedededu;}
 assert(dark&&light&&dark+light==GEOM_TEX_W*GEOM_TEX_H);
 puts("PASS 12,300 triangles, capacity, vertex ABI, texture, projection and near/far clipping");
}
