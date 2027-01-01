/* The guide is composited after the game draws Simon. Record his visible
   triangles only within the guide's screen rectangle. Projected vertices
   carry 1 / distance along the camera axis, which is linear on screen. */
#include "scene_math.h"
typedef struct {
    float *inverse;
    int size;
} FairyDepth;

static void fairyCover(FairyDepth tile,NavPoint a,NavPoint b,NavPoint c) {
    if (!(a.z>0 && b.z>0 && c.z>0)) return;
    float left=navMax(0,navMin(a.x,navMin(b.x,c.x)));
    float top=navMax(0,navMin(a.y,navMin(b.y,c.y)));
    float right=navMin(tile.size,navMax(a.x,navMax(b.x,c.x)));
    float bottom=navMin(tile.size,navMax(a.y,navMax(b.y,c.y)));
    if (left>=right || top>=bottom) return;
    b=minusPoint(b,a);
    c=minusPoint(c,a);
    float det=b.x*c.y-b.y*c.x;
    if (fabsf(det)<.00001f) return;
    float ux=c.y/det,uy=-c.x/det,vx=-b.y/det,vy=b.x/det;
    /* Direct3D's transformed vertices use integer pixel centers. */
    for (int y=(int)top;y<bottom;y++) {
        float *row=tile.inverse+y*tile.size;
        for (int x=(int)left;x<right;x++) {
            float u=(x-a.x)*ux+(y-a.y)*uy,v=(x-a.x)*vx+(y-a.y)*vy;
            if (u<-.00001f || v<-.00001f || u+v>1.00001f) continue;
            float z=a.z+b.z*u+c.z*v;
            if (z>row[x]) row[x]=z;
        }
    }
}

static int fairyHidden(FairyDepth tile,int x,int y,float distance) {
    return tile.inverse && tile.inverse[y*tile.size+x]*distance>1;
}
