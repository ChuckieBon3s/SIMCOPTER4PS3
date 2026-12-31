#ifndef RSX_GEOMETRY_H
#define RSX_GEOMETRY_H
#include <stddef.h>
#include <stdint.h>
/* Generic triangle-list contract. Positions in world units, UVs normalized,
 * color RGBA float; per-frame view/projection rows in row-major order.
 * Clip depth follows OpenGL [-w,+w]. */
enum { GEOM_MAX_VERTICES=196608, GEOM_TEX_W=64, GEOM_TEX_H=64 };
typedef struct {float x,y,z,u,v,r,g,b,a;} GeoVertex;
typedef struct {float row[4][4];} GeoMatrix;
typedef struct {GeoVertex *v; size_t count,cap;} GeoMesh;
void geo_camera(GeoMatrix*,float eye_x,float eye_y,float eye_z,
 float target_x,float target_y,float target_z,float aspect,float near_z,float far_z);
int geo_box(GeoMesh*,float x,float y,float z,float w,float h,float d,float r,float g,float b);
int geo_demo(GeoMesh*,unsigned side);
void geo_texture(uint32_t pixels[GEOM_TEX_W*GEOM_TEX_H]);
int geo_validate(const GeoMesh*);
#endif
