/* 060. The original chase uses one 243-frame path. Its local time drives
   the visible boulder, its collisions and the end-of-animation script.
   The engine clock uses 4800 ticks per second at 160 ticks per frame. */
#include <math.h>
typedef struct {float original,written;} BoulderClock;
enum { BOULDER_DROP=15*160, BOULDER_END=243*160 };

static float boulderStart(BoulderClock *clock,float start,float now) {
    /* Start each new animation at full speed. Compute the adjustment from
       the original timestamp so rounding cannot accumulate at high FPS. */
    if (clock->written!=start || now<start) clock->original=start;
    float rolling=now-clock->original-BOULDER_DROP;
    clock->written=clock->original+fmaxf(0,rolling)*.20f;
    return clock->written;
}
