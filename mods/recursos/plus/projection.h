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
