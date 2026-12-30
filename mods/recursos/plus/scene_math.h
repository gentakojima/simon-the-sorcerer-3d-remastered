/* World-space vectors shared by picking and the outdoor camera. */
#ifndef SIMON_SCENE_MATH_H
#define SIMON_SCENE_MATH_H
#include <math.h>
typedef struct {float x,y,z;} NavPoint;
static inline float navMin(float x,float y) {return x<y?x:y;}
static inline float navMax(float x,float y) {return x>y?x:y;}
static inline float navClamp(float n,float a,float b) {return navMin(navMax(n,a),b);}
static inline int navFinite(NavPoint p) {
    return isfinite(p.x) && isfinite(p.y) && isfinite(p.z) &&
           fabsf(p.x)<1.e7f && fabsf(p.y)<1.e7f && fabsf(p.z)<1.e7f;
}
static inline NavPoint minusPoint(NavPoint a,NavPoint b) {
    return (NavPoint){a.x-b.x,a.y-b.y,a.z-b.z};
}
static inline float dotPoint(NavPoint a,NavPoint b) {
    return a.x*b.x+a.y*b.y+a.z*b.z;
}
static inline NavPoint crossPoint(NavPoint a,NavPoint b) {
    return (NavPoint){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static inline NavPoint offsetPoint(NavPoint a,NavPoint b,float t) {
    return (NavPoint){a.x+b.x*t,a.y+b.y*t,a.z+b.z*t};
}

/* The XY footprint of a whole triangle can close the gap below a lintel.
   Clip to the vertical span occupied by Simon before computing clearance.
   A triangle clipped at two heights has at most five vertices. */
static inline int clipHeight(NavPoint *out,const NavPoint *in,int count,float z,int above) {
    int n=0;
    NavPoint a=in[count-1];
    for (int i=0;i<count;i++) {
        NavPoint b=in[i];
        int keepA=above?a.z>=z:a.z<=z,keepB=above?b.z>=z:b.z<=z;
        if (keepA!=keepB) out[n++]=offsetPoint(a,minusPoint(b,a),(z-a.z)/(b.z-a.z));
        if (keepB) out[n++]=b;
        a=b;
    }
    return n;
}
#endif
