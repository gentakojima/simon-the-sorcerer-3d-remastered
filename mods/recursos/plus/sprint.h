/* 079. L3 latches for this controller session. RT is still the walk
   modifier. Do not treat a held stick on connect or refocus as a press. */
#include <stdint.h>
typedef struct { int pad,armed,moving,walk,middle,pending; uint32_t since; } SprintInput;
static void sprintButton(SprintInput *s,int pressed,int playing,int moving,int walk) {
    if (pressed && s->armed && playing) s->pad=!s->pad;
    s->armed=!pressed;
    s->moving=playing && moving;
    s->walk=walk;
}
/* Slow down for a tight bend or the last stride. Sprinting past a
   waypoint could otherwise make the mouse autopilot circle the target. */
static int sprintStride(int speed,float distance) {
    return speed==2 && distance>68.f;
}
/* A tap starts one route. Holding opens History without also walking.
   In dialogue, keep the old immediate history shortcut. */
static int sprintGesture(SprintInput *s,int down,int playing,int history,uint32_t now) {
    int press=down && !s->middle;
    s->middle=down;
    if (!playing) {s->pending=0;return press && history?-1:0;}
    if (press) {s->pending=1;s->since=now;}
    if (!s->pending) return 0;
    if (history && now-s->since>=430) {s->pending=0;return -1;}
    if (down && history) return 0;
    s->pending=0;
    return 1;
}
