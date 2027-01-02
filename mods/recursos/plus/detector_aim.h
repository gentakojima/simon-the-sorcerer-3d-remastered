/* 105. The hunter holds the detector below the normal 300-unit reach.
   A narrow band covers the grip and the black box just under his hand.
   Aim a little below the thumb so his hand doesn't intercept the throw. */
#include "scene_math.h"

enum { DETECTOR_NORMAL=300, DETECTOR_REACH=380 };

static int detectorDirection(NavPoint eye,NavPoint forward,NavPoint box,NavPoint grip,NavPoint *direction) {
    if (!navFinite(eye) || !navFinite(forward) || !navFinite(box) || !navFinite(grip) ||
        fabsf(dotPoint(forward,forward)-1)>.01f) return 0;
    NavPoint d=minusPoint(box,eye),axis=minusPoint(grip,box);
    float distance2=dotPoint(d,d);
    /* Outside the rim, keep the game's unassisted throw. */
    if (distance2>365.f*365.f || d.z>=-120 || dotPoint(d,forward)<=0) return 0;
    /* Measure distance from the sight line to the projected grip segment.
       Keep the same angular tolerance regardless of screen aspect. */
    NavPoint a=crossPoint(d,forward),b=crossPoint(axis,forward);
    float t=navClamp(-dotPoint(a,b)/navMax(.0001f,dotPoint(b,b)),0,1);
    NavPoint miss=offsetPoint(a,b,t);
    if (dotPoint(miss,miss)>distance2*.035f*.035f) return 0;
    *direction=offsetPoint((NavPoint){0},d,1.f/sqrtf(distance2));
    return 1;
}
