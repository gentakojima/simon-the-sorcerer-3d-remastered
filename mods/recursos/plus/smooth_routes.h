/* 087. Fit bends to the A* route in world space. Keep the final point,
   including any extension past a doorway or approach to a usable object.
   The game is still responsible for every actual step and collision. */
static float routeLength(NavPoint a,NavPoint b) {
    return hypotf(b.x-a.x,b.y-a.y);
}

/* Sample the actual chord, including the floor on both sides of any
   diagonal step. Rounding just the endpoints to grid centres can hide a
   thin obstacle. Never cross an unconnected floor to shorten a turn. */
static int clearChord(NavPoint a,NavPoint b) {
    int from=cellAt(a),to=cellAt(b);
    if (from<0 || to<0 || !walkable(to)) return 0;
    int steps=1+(int)(routeLength(a,b)/(NAV_STEP*.4f));
    NavPoint delta=minusPoint(b,a);
    for (int i=1;i<=steps;i++) {
        int next=i==steps?to:cellAt(offsetPoint(a,delta,(float)i/steps));
        if (next<0 || (next!=from && !navStep(from,next))) return 0;
        from=next;
    }
    return 1;
}

/* Both ends are tangent to the old straight segments. When the inside
   of a corner is blocked, move the handles toward the original vertex
   and then try a smaller radius. A narrow stair can keep its exact turn. */
static int fitBend(NavPoint a,NavPoint b,NavPoint c,NavPoint *out) {
    NavPoint u=minusPoint(a,b),v=minusPoint(c,b);
    float in=routeLength(a,b),away=routeLength(c,b);
    if (in<12 || away<12 || u.x*v.x+u.y*v.y>.7f*in*away) return 0;
    float trim=navMin(78.f,.48f*navMin(in,away));
    for (;trim>=6.f;trim*=.55f) {
        for (int curve=0;curve<3;curve++) {
            float h=(float)(1-curve)/3.f;
            int i;
            for (i=0;i<=NAV_CURVE_STEPS;i++) {
                float t=(float)i/NAV_CURVE_STEPS,s=1.f-t;
                /* Cubic Bezier in the two directions out of b. */
                NavPoint p=offsetPoint(b,u,(trim/in)*s*s*(s+3.f*t*h));
                p=offsetPoint(p,v,(trim/away)*t*t*(t+3.f*s*h));
                if (!clearChord(i?out[i-1]:p,p)) break;
                out[i]=p;
            }
            if (i>NAV_CURVE_STEPS) return i;
        }
    }
    return 0;
}

static void roundRoute(void) {
    NavPoint corners[NAV_ROUTE+1];
    corners[0]=nav->start;
    int count=route.used;
    memcpy(corners+1,route.way,count*sizeof *corners);
    route.used=0;
    for (int i=1;i<count;i++) {
        int n=fitBend(corners[i-1],corners[i],corners[i+1],route.way+route.used);
        if (n) route.used+=n;
        else route.way[route.used++]=corners[i];
    }
    route.way[route.used++]=corners[count];
    route.curved=1;
}

/* At slow frame rates one step can pass several samples. Do not turn
   back to touch a point already behind Simon. Never skip the last stop. */
static inline int passedBend(NavPoint feet) {
    if (!route.curved || route.index+1>=route.used) return 0;
    NavPoint a=route.index?route.way[route.index-1]:nav->start,b=route.way[route.index];
    NavPoint u=minusPoint(b,a),d=minusPoint(feet,b);
    return d.x*d.x+d.y*d.y<=35*35 && u.x*d.x+u.y*d.y>=0 &&
           clearChord(feet,route.way[route.index+1]);
}

/* Look a short distance along the curve instead of steering at a series
   of tiny points. If a post occludes the preview, shorten the horizon. */
static inline NavPoint routeAim(NavPoint feet,float distance,int speed) {
    NavPoint aim=route.way[route.index];
    float remaining=(speed==2?44.f:speed?34.f:24.f)-distance;
    for (int i=route.index+1;remaining>0 && i<route.used;i++) {
        NavPoint b=route.way[i];
        float length=routeLength(aim,b);
        if (length>remaining) b=offsetPoint(aim,minusPoint(b,aim),remaining/length);
        if (!clearChord(feet,b)) break;
        aim=b;
        remaining-=length;
    }
    return aim;
}

/* Restrict angular speed on the moving part of the route. A sudden
   change in visibility at the edge of a cell should not snap the body
   sideways. Only widen the turn if the next stride has room for it. */
static inline float bendSteer(NavPoint feet,float fx,float fy,float angle,
                              unsigned elapsed,int sprinting,int faster) {
    float dt=navClamp((float)elapsed,1,80);
    float limit=.010472f*dt; /* 600 degrees per second */
    if (fabsf(angle)<=limit) return angle;
    float step=copysignf(limit,angle),s=sinf(step),c=cosf(step);
    NavPoint heading={fx*c-fy*s,fy*c+fx*s,0};
    float stepSpeed=sprinting?(faster?1.32f:.84f):(faster?.60f:.40f);
    float ahead=navMax(7.f,stepSpeed*dt);
    if (fabsf(angle-step)<1.1f && clearChord(feet,offsetPoint(feet,heading,ahead)))
        return step;
    return angle;
}
