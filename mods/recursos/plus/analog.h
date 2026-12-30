/* 083. The game derives displacement from the current animation frame.
   Scale the player's stride clock so feet, collisions and trigger checks
   stay in step. Never change the scene clock or add a second translation. */
#include <math.h>

typedef struct {
    float tick,carry;
    int running,clip;
} PlayerGait;
enum { GAIT_OTHER, GAIT_WALK, GAIT_RUN, GAIT_SPRINT };

static int analogEngaged(int x,int y,int previous) {
    float radius=previous?6800.f:8000.f;
    return (float)x*x+(float)y*y>=radius*radius;
}

static float stickPace(float radius) {
    float t=fminf(1.f,fmaxf(0.f,(radius-6800.f)/25200.f));
    /* Keep the walk and the walk/run transition intact. Ease in the
       additional speed only above the threshold for starting a run. */
    float high=fmaxf(0.f,(t-.56f)/.44f);
    return .08f+1.02f*t*(.65f+.35f*t)+.40f*high*high*(3.f-2.f*high);
}
static float stickSpeed(PlayerGait *g,int x,int y,int walk) {
    float radius=hypotf((float)x,(float)y);
    /* Separate thresholds keep small corrections from switching gait.
       A diagonal can exceed the nominal axis range. */
    g->running=!walk && radius>=(g->running?18300.f:20900.f);
    return stickPace(radius);
}

static float gaitRate(int clip,float speed,int walk) {
    /* Native walk and run cover roughly 120 and 360 units per second. */
    if (clip==GAIT_WALK) return fminf(walk?1.f:1.9f,3.f*speed);
    if (clip==GAIT_RUN) return fmaxf(.48f,speed);
    if (clip==GAIT_SPRINT) return fmaxf(.55f,speed+.10f*fmaxf(0.f,speed-.5f));
    return 1.f;
}

/* Digital inputs use the same top end as a fully deflected stick. Leave
   the last few steps before a mouse waypoint to the native controller. */
static float digitalRate(int clip,int walk,int route,float remaining) {
    if (walk || (clip!=GAIT_RUN && clip!=GAIT_SPRINT)) return 1.f;
    float full=gaitRate(clip,stickPace(32767.f),0);
    if (!route) return full;
    float room=fminf(1.f,fmaxf(0.f,(remaining-48.f)/64.f));
    return 1.f+(full-1.f)*room;
}

/* Preserve the current fraction of a stride when changing gait. The
   native walk/run transition waits up to one entire loop, which can
   take over a second at low stick pressure. */
static int gaitFrame(int previous,int first,int period,int next,int length) {
    if (period<=0 || length<=0 || previous<first || previous>first+period) return -1;
    return next+(int)((float)((previous-first)%period)*length/period);
}

static float gaitStart(PlayerGait *g,float now,float start,int clip,float rate) {
    float delta=now-g->tick;
    int same=clip && clip==g->clip;
    g->tick=now;
    g->clip=clip;
    if (!same || !(delta>0.f && delta<=600.f) || !isfinite(start) || now<start) {
        g->carry=0.f;
        return start;
    }
    /* Preserve sub-tick changes even after a long play session, when
       the single-precision game clock can only represent whole ticks. */
    float shift=delta*(1.f-rate)+g->carry;
    volatile float adjusted=start+shift;
    g->carry=shift-(adjusted-start);
    return adjusted;
}
