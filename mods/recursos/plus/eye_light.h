/* 093. The eyelids rotate around the same local axis in opposite
   directions. Their separation ranges from 0.33 (0.37 at idle) to 1.62.
   Follow the animation itself, including its pause and return stroke. */
#include <math.h>
#include <stddef.h>

static float eyeLightGain(float upper,float lower) {
    if (!(upper>=-1 && upper<0 && lower>0 && lower<=1)) return 1.f;
    float opening=fminf(1.f,fmaxf(0.f,(lower-upper-.38f)/1.23f));
    /* Give the first part of the opening enough contrast to warn a
       player looking at the floor before the eye tests line of sight. */
    return .88f+.80f*opening*(1.55f-.55f*opening);
}

typedef struct {
    float *target;
    float original,shown;
} EyeDimmer;

/* The caller resolves the live node again after rendering. Never follow
   a saved pointer after a cut, or overwrite a script's own adjustment. */
static int eyeDimmer(EyeDimmer *lamp,float *live,float gain,int restore) {
    if (restore) {
        int ours=live && live==lamp->target && *live==lamp->shown;
        if (ours) *live=lamp->original;
        lamp->target=NULL;
        return ours;
    }
    if (!live || lamp->target || !(*live>0 && *live<=1) || gain==1.f) return 0;
    lamp->target=live;
    lamp->original=*live;
    lamp->shown=*live*gain;
    *live=lamp->shown;
    return 1;
}
