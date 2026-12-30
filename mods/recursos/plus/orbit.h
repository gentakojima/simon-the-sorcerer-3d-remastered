/* 082. The outdoor view has its own heading. Only a deliberate change
   of view, never Simon's heading, can rotate the movement basis. */
#include <stdint.h>
#include "scene_math.h"
typedef struct {
    uint32_t last;
    float yaw,pitch,arm,height,dt,pan;
    int active,placed;
} Orbit;

static int orbitInput(int x,int y) {
    return (float)x*x+(float)y*y>8400.f*8400.f;
}
static void orbitTurn(Orbit *view,const float *camera,int x,int y,uint32_t now) {
    if (!view->active) {
        float rx=camera[9],ry=camera[10];
        if (!isfinite(rx) || !isfinite(ry) || hypotf(rx,ry)<.01f) return;
        *view=(Orbit){.yaw=atan2f(-ry,rx),.pitch=.30f,.arm=215.f,.active=1,.last=now};
    }
    view->dt=navMin((float)(now-view->last),64.f)*.001f;
    view->last=now;
    view->pan=0;
    if (!orbitInput(x,y)) return;
    float radius=hypotf((float)x,(float)y);
    float t=navMin(1.f,(radius-8400.f)/23600.f);
    float speed=t*(.38f+.62f*t)/radius;
    view->pan=2.88f*x*speed;
    view->yaw=remainderf(view->yaw+view->pan*view->dt,6.283185307f);
    view->pitch=navClamp(view->pitch-1.6f*y*speed*view->dt,-.16f,1.15f);
}

/* 090. A mouse displacement already includes elapsed time. The same
   gesture should turn the same angle at any frame rate or resolution.
   Measure it against height so ultrawide screens keep the same feel. */
static void orbitDrag(Orbit *view,int dx,int dy,int height) {
    if (!view->active || height<=0) return;
    float turn=3.141592654f*dx/height;
    view->yaw=remainderf(view->yaw+turn,6.283185307f);
    view->pitch=navClamp(view->pitch+2.35f*dy/height,-.16f,1.15f);
    view->pan=navClamp(turn/navMax(.001f,view->dt),-6.f,6.f);
}

static NavPoint orbitDirection(float yaw,float pitch) {
    float c=cosf(pitch);
    return (NavPoint){-sinf(yaw)*c,-cosf(yaw)*c,sinf(pitch)};
}
static void orbitMatrix(float *out,NavPoint pos,float yaw,float pitch) {
    /* NiCamera local transform: position, then a row-major rotation
       with forward, up and right as columns. */
    float x=sinf(yaw),y=cosf(yaw),s=sinf(pitch),c=cosf(pitch);
    out[0]=pos.x; out[1]=pos.y; out[2]=pos.z;
    out[3]=x*c; out[4]=x*s; out[5]=y;
    out[6]=y*c; out[7]=y*s; out[8]=-x;
    out[9]=-s; out[10]=c; out[11]=0;
}

/* Sweep a sphere along the arm. Testing both faces and rounded edges
   leaves room for the near plane as the camera passes a thin corner. */
typedef struct {
    NavPoint start,dir,lo,hi;
    float distance,radius;
} OrbitSweep;
static OrbitSweep orbitSweep(NavPoint start,NavPoint dir,float length,float radius) {
    NavPoint end=offsetPoint(start,dir,length);
    NavPoint lo={navMin(start.x,end.x)-radius,navMin(start.y,end.y)-radius,navMin(start.z,end.z)-radius};
    NavPoint hi={navMax(start.x,end.x)+radius,navMax(start.y,end.y)+radius,navMax(start.z,end.z)+radius};
    return (OrbitSweep){start,dir,lo,hi,length,radius};
}
static int outsideArm(float a,float b,float c,float lo,float hi) {
    return (a<lo && b<lo && c<lo) || (a>hi && b>hi && c>hi);
}
/* First root of |v+t*d|^2=r^2, only when approaching. */
static float armContact(NavPoint v,NavPoint d,float r) {
    float a=dotPoint(d,d),b=dotPoint(v,d);
    if (b>=0 || a<1.e-8f) return INFINITY;
    float disc=b*b-a*(dotPoint(v,v)-r*r);
    return disc>=0?navMax(0.f,(-b-sqrtf(disc))/a):INFINITY;
}
static void armEdge(OrbitSweep *arm,NavPoint a,NavPoint b) {
    NavPoint axis=minusPoint(b,a),offset=minusPoint(arm->start,a);
    float n=dotPoint(axis,axis);
    arm->distance=navMin(arm->distance,armContact(offset,arm->dir,arm->radius));
    if (n<1.e-6f) return;
    float u=dotPoint(axis,offset)/n,v=dotPoint(axis,arm->dir)/n;
    float t=armContact(offsetPoint(offset,axis,-u),offsetPoint(arm->dir,axis,-v),arm->radius);
    if (t<arm->distance && u+t*v>=0 && u+t*v<=1) arm->distance=t;
}
static int armSide(NavPoint a,NavPoint b,NavPoint p,NavPoint normal) {
    return dotPoint(normal,crossPoint(minusPoint(b,a),minusPoint(p,a)))>=-.001f;
}
static void armFace(OrbitSweep *arm,NavPoint a,NavPoint b,NavPoint c) {
    if (!arm->distance || outsideArm(a.x,b.x,c.x,arm->lo.x,arm->hi.x) ||
        outsideArm(a.y,b.y,c.y,arm->lo.y,arm->hi.y) ||
        outsideArm(a.z,b.z,c.z,arm->lo.z,arm->hi.z)) return;
    NavPoint n=crossPoint(minusPoint(b,a),minusPoint(c,a));
    float size=sqrtf(dotPoint(n,n));
    if (size<.0001f) return;
    float plane=dotPoint(n,minusPoint(arm->start,a)),slope=dotPoint(n,arm->dir);
    float gap=fabsf(plane)-arm->radius*size;
    if (gap>fabsf(slope)*arm->distance) return;
    if (plane*slope<0) {
        float t=navMax(0.f,gap/fabsf(slope));
        NavPoint p=offsetPoint(arm->start,arm->dir,t);
        if (armSide(a,b,p,n) && armSide(b,c,p,n) && armSide(c,a,p,n)) {
            arm->distance=t;
            return;
        }
    }
    armEdge(arm,a,b);
    armEdge(arm,b,c);
    armEdge(arm,c,a);
}

/* Near a corner a single ray can drop from a full view to a few units
   in one frame. Check the next fraction of a turn in the same pass
   through the meshes. Anticipate the change without steering the camera. */
enum { ORBIT_STEPS=10, ORBIT_BODY_WALL=3 };
typedef struct {
    OrbitSweep sample[ORBIT_STEPS+1];
    int count;
    float extent;
} OrbitFan;
static void orbitFace(void *context,NavPoint a,NavPoint b,NavPoint c,int kind) {
    OrbitFan *fan=context;
    NavPoint p=fan->sample[0].start;
    float r=fan->extent;
    if (outsideArm(a.x,b.x,c.x,p.x-r,p.x+r) ||
        outsideArm(a.y,b.y,c.y,p.y-r,p.y+r) ||
        outsideArm(a.z,b.z,c.z,p.z-r,p.z+r)) return;
    /* Simon can stand underneath a sign. A small prop registered only
       for character collision must not force the camera into his head.
       Keep the dedicated camera barriers and terrain at any size. */
    if (kind==ORBIT_BODY_WALL) {
        float w=navMax(a.x,navMax(b.x,c.x))-navMin(a.x,navMin(b.x,c.x));
        float d=navMax(a.y,navMax(b.y,c.y))-navMin(a.y,navMin(b.y,c.y));
        float h=navMax(a.z,navMax(b.z,c.z))-navMin(a.z,navMin(b.z,c.z));
        float width=navMax(w,d);
        if (width<24.f || (width<68.f && h<92.f)) return;
        /* Looking down over a low hedge, the eye and Simon's face
           already have an unobstructed line of sight above its top. */
        if (fan->sample[0].dir.z>.18f && navMax(a.z,navMax(b.z,c.z))<p.z+36.f) return;
    }
    for (int i=0;i<=fan->count;i++) armFace(&fan->sample[i],a,b,c);
}
typedef int (*OrbitCollisions)(OrbitFan*);
static float armLength(const Orbit *view,OrbitCollisions visit,NavPoint from,
                       NavPoint dir,float length) {
    OrbitFan fan;
    fan.extent=length+16.f;
    fan.sample[0]=orbitSweep(from,dir,length,16.f);
    fan.count=view && fabsf(view->pan)>.15f?ORBIT_STEPS:0;
    for (int i=1;i<=fan.count;i++) {
        float yaw=view->yaw+view->pan*.22f*i/ORBIT_STEPS;
        fan.sample[i]=orbitSweep(from,orbitDirection(yaw,view->pitch),length,16.f);
    }
    if (!visit(&fan)) return -1.f;
    float hard=fan.sample[0].distance;
    if (!fan.count) return hard;
    float soft=hard;
    for (int i=1;i<=fan.count;i++) {
        float d=fan.sample[i].distance;
        soft=navMin(soft,d+(length-d)*i/(ORBIT_STEPS+1));
    }
    return navMin(hard,navMax(soft,view->arm-1950.f*view->dt));
}

/* Close in immediately on an obstruction and ease out once it clears.
   When there is too little space behind Simon, lift the eye above him
   and check that second line of sight against the same geometry. */
static int orbitPlace(Orbit *view,NavPoint feet,int crouch,OrbitCollisions visit,float *out) {
    if (!navFinite(feet)) return 0;
    float aim=feet.z+(crouch?61.f:106.f);
    if (!view->placed || fabsf(aim-view->height)>100.f) view->height=aim;
    view->height+=(aim-view->height)*(1.f-expf(-15.f*view->dt));
    view->placed=1;
    NavPoint target={feet.x,feet.y,view->height};
    NavPoint direction=orbitDirection(view->yaw,view->pitch);
    float length=armLength(view,visit,target,direction,326.f);
    if (length<0) return 0;
    view->arm=navMin(length,view->arm+(length-view->arm)*(1.f-expf(-5.5f*view->dt)));
    float distance=view->arm,pitch=view->pitch,lead=0;
    if (distance<265.f) {
        float t=1.f-distance/265.f;
        float z=direction.z*distance+263.f*t*t*(3.f-2.f*t);
        float horizontal=distance*cosf(pitch);
        pitch=atan2f(z,horizontal);
        direction=horizontal>.01f?orbitDirection(view->yaw,pitch):(NavPoint){0,0,1};
        float raised=hypotf(z,horizontal);
        distance=armLength(NULL,visit,target,direction,raised);
        if (distance>=0 && distance<145.f) {
            /* Test the space directly above before accepting a position
               that would put the near plane inside the player. */
            NavPoint up={0,0,1};
            float overhead=armLength(NULL,visit,target,up,240.f);
            if (overhead>distance) {
                distance=overhead;
                direction=up;
                pitch=1.570796327f;
            }
        }
        /* Look a little past the hat when the wall is right behind us. */
        lead=.25f*t*t;
    }
    if (!(distance>1.f)) return 0;
    orbitMatrix(out,offsetPoint(target,direction,distance),view->yaw,pitch-lead);
    return 1;
}
