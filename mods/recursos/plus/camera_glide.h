/* Mod 100. GlideToCamera, GlideToDistance and GlideToPoint all advance
   by (now - previous) / (end - previous) of the distance still to go.
   Express the eased step in those same units. Only the camera updater
   sees this temporary end time. The script clock keeps running normally. */
#include <math.h>

typedef struct {
    const void *target;
    float start, last, end;
} CameraGlide;

static double glideDistance(double t,double ramp) {
    if (t<=0.) return 0.;
    if (t>=1.) return 1.;
    if (t>1.-ramp) return 1.-glideDistance(1.-t,ramp);
    if (t>=ramp) return (t-.5*ramp)/(1.-ramp);
    double u=t/ramp;
    return ramp*u*u*u*(1.-.5*u)/(1.-ramp);
}

static float glideDeadline(CameraGlide *g,const void *target,float previous,float now,float end) {
    if (!target || !isfinite(previous) || !isfinite(now) || !isfinite(end) ||
        now<previous || now>=end) {
        *g=(CameraGlide){0};
        return end;
    }
    if (target!=g->target || end!=g->end || previous!=g->last)
        *g=(CameraGlide){target,previous,previous,end};
    g->last=now;
    double duration=(double)end-g->start;
    /* 4,800 ticks per second. Keep single-frame changes and pauses. */
    if (duration<=4800./30 || now==previous) return end;
    double ramp=fmin(.32,1.05*4800./duration);
    double left=glideDistance(((double)end-previous)/duration,ramp);
    double next=glideDistance(((double)end-now)/duration,ramp);
    if (!(left>next && next>0.)) return end;
    double step=(left-next)/left;
    float deadline=(float)(previous+((double)now-previous)/step);
    return isfinite(deadline) && deadline>now ? deadline : end;
}
