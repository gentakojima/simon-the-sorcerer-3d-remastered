/* Mod 008. A restored camera can already have a different widescreen
   frustum. Fit the horizontal field once, keeping the height, the near
   plane and the optical center's relative position unchanged. */
#include <math.h>

static int fitCamera(float *fr,int w,int h) {
    if (!fr || w<=0 || h<=0) return 0;
    float width=fr[1]-fr[0],height=fr[2]-fr[3];
    if (!(width>0 && height>0)) return 0;
    float aspect=width/height,wanted=(float)w/h;
    if (!isfinite(aspect) || aspect<1.28f || aspect>2.55f || fabsf(aspect-wanted)<.0001f) return 0;
    float scale=wanted/aspect;
    fr[0]*=scale;
    fr[1]*=scale;
    return 1;
}

/* The recap is filmed in a small patch of stars painted into the bottom
   left of Sordid's portrait. Widening the original shot exposes both the
   frame and a candle. Follow the first camera spline out of the picture,
   using its world position so pausing and skipping require no timer. */
static int portraitLens(float *fr,const float *eye,int w,int h) {
    if (h<=0 || w<=0 || (float)w/h<=4.f/3) return 0;
    float x=eye[0]-397.4953f,y=eye[1]-143.168f,z=eye[2]-3482.5552f;
    float distance=sqrtf(x*x+y*y+z*z);
    if (!isfinite(distance)) return 0;
    float t=fminf(distance/45.f,1.f);
    t=t*t*(3-2*t);
    /* Absolute frustum of open1_introcam1. The game can submit the same
       view twice. Keep its slight off-axis bias and both clipping planes. */
    float aspect=(float)w/h;
    float scale=1.f+(0.94f/(.8208f*aspect)-1.f)*(1.f-t);
    float width=scale*.8208f*aspect/1.1008f;
    float lens[]={-.5508f*width,.55f*width,.4108f*scale,-.41f*scale};
    int changed=0;
    for (int i=0;i<4;i++) {
        changed|=fr[i]!=lens[i];
        fr[i]=lens[i];
    }
    return changed;
}
