/* Mouse picking for mod 023 and the optional final turn in mod 035.
   Everything here is in world space. Keep the point on the visible
   surface separate from the position Simon's feet can reach. */
#include <math.h>
typedef struct {float x,y,z;} NavPoint;
/* The stored frustum is the unzoomed one. NiCamera multiplies both
   projection rows by the current zoom, including after loading a game. */
static float pickScale(float zoom) {
    return isfinite(zoom) && zoom>.01f ? 1.f/zoom : 1.f;
}
static inline void screenRay(float *ray,const float *c,const float *fr,float zoom,float x,float y) {
    float scale=pickScale(zoom);
    float u=(fr[0]+(fr[1]-fr[0])*x)*scale;
    float v=(fr[2]+(fr[3]-fr[2])*y)*scale;
    for (int i=0;i<3;i++) ray[i]=c[3+i]+c[6+i]*v+c[9+i]*u;
}
static float navMin(float x,float y) {return x<y?x:y;}
static float navMax(float x,float y) {return x>y?x:y;}
static float navClamp(float n,float a,float b) {return navMin(navMax(n,a),b);}
static int navFinite(NavPoint p) {
    return isfinite(p.x) && isfinite(p.y) && isfinite(p.z) &&
           fabsf(p.x)<1.e7f && fabsf(p.y)<1.e7f && fabsf(p.z)<1.e7f;
}

enum { FLOOR_MESH, WALL_MESH, ACTION_MESH };
typedef struct { NavPoint point,normal,focus; float t,range; } NavHit;
typedef struct {
    NavPoint eye,ray,focus;
    float nearPlane,farPlane,range;
    int enabled;
    NavHit hit[3];
} NavPicker;

static NavPoint minusPoint(NavPoint a,NavPoint b) {
    return (NavPoint){a.x-b.x,a.y-b.y,a.z-b.z};
}
static float dotPoint(NavPoint a,NavPoint b) {
    return a.x*b.x+a.y*b.y+a.z*b.z;
}
static NavPoint crossPoint(NavPoint a,NavPoint b) {
    return (NavPoint){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static NavPoint offsetPoint(NavPoint a,NavPoint b,float t) {
    return (NavPoint){a.x+b.x*t,a.y+b.y*t,a.z+b.z*t};
}
static NavPoint flatUnit(NavPoint p) {
    float n=sqrtf(p.x*p.x+p.y*p.y);
    return n>.0001f?(NavPoint){p.x/n,p.y/n,0}:(NavPoint){0};
}
static void beginPicking(NavPicker *p,const float *camera,const float *ray) {
    *p=(NavPicker){0};
    if (!camera || !ray) return;
    p->eye=(NavPoint){camera[0],camera[1],camera[2]};
    p->ray=(NavPoint){ray[0],ray[1],ray[2]};
    p->enabled=navFinite(p->eye) && navFinite(p->ray);
    p->nearPlane=1;
    p->farPlane=1.e7f;
}
static void pickFace(NavPicker *p,NavPoint a,NavPoint b,NavPoint c,int kind) {
    /* Möller–Trumbore. Some fixed cameras sit behind the room's shell.
       Reject its culled backs. Interactive props can be two-sided. */
    if (!p->enabled) return;
    NavPoint u=minusPoint(b,a),v=minusPoint(c,a),h=crossPoint(p->ray,v);
    float det=dotPoint(u,h);
    if (fabsf(det)<.00001f || (kind==WALL_MESH && det<0)) return;
    NavPoint d=minusPoint(p->eye,a);
    float x=dotPoint(d,h)/det;
    if (x<-.00001f || x>1.00001f) return;
    NavPoint q=crossPoint(d,u);
    float y=dotPoint(p->ray,q)/det;
    if (y<-.00001f || x+y>1.00001f) return;
    float t=dotPoint(v,q)/det;
    NavHit *hit=p->hit+kind;
    if (!(t>=p->nearPlane && t<p->farPlane) || (hit->t && hit->t<=t)) return;
    NavPoint normal=crossPoint(u,v);
    if (kind==FLOOR_MESH && normal.z*det<=0) return;
    if (det<0) normal=minusPoint((NavPoint){0},normal);
    *hit=(NavHit){offsetPoint(p->eye,p->ray,t),flatUnit(normal),p->focus,t,p->range};
}
typedef struct {
    NavPoint goal,focus,base,normal;
    float range;
    int face,object;
} NavTarget;
static int pickTarget(const NavPicker *p,NavPoint player,NavTarget *target) {
    const NavHit *floor=p->hit+FLOOR_MESH,*wall=p->hit+WALL_MESH,*object=p->hit+ACTION_MESH;
    *target=(NavTarget){0};
    int wallFirst=wall->t && (!floor->t || wall->t<floor->t);
    /* Attached handles, buttons and signs can be almost coplanar with
       the collision wall. Never select a prop in a room behind it. */
    int use=object->t && (!floor->t || object->t<=floor->t+1) &&
            (!wall->t || object->t<=wall->t+4);
    if (!use && !wallFirst) {
        if (!floor->t) return 0;
        target->goal=floor->point;
        return 1;
    }
    NavPoint contact=use?object->point:wall->point;
    target->base=target->focus=contact;
    target->face=1;target->object=use;
    target->range=use?object->range:0;
    float stand=44;
    if (use) {
        NavPoint d=minusPoint(object->focus,contact);
        /* The native interaction origin includes CTRLNode Offset and
           LookBetween. Large murals are approached at the clicked part. */
        if (dotPoint(d,d)<155*155) target->focus=object->focus;
        stand=navClamp(object->range*.48f,37,62);
    }
    if (wallFirst && (!use || wall->t-object->t<55) &&
        dotPoint(wall->normal,wall->normal)>.9f) {
        target->normal=wall->normal;
    } else {
        /* Approach free-standing objects from Simon's side. */
        target->normal=flatUnit(minusPoint(player,contact));
    }
    target->goal=offsetPoint(contact,target->normal,stand);
    target->goal.z=navMin(contact.z,player.z);
    return 1;
}


/* A narrow lever can fall between two pixels or have gaps between pieces.
   A direct object hit always wins. Around a miss, test two small rings
   (1.5 and 4.5 pixels at 720p), keeping independent occlusion per ray. */
enum { PICK_RING=8, PICK_EXTRA=2*PICK_RING };
static void nearbyRays(NavPicker *out,const NavPicker *center,const float *camera,float height) {
    const NavPoint up={camera[6],camera[7],camera[8]};
    const NavPoint right={camera[9],camera[10],camera[11]};
    const float d=.70710678f;
    const float step[PICK_RING][2]={{0,1},{0,-1},{1,0},{-1,0},{d,d},{-d,d},{d,-d},{-d,-d}};
    for (int i=0;i<PICK_EXTRA;i++) {
        float radius=height*(i<PICK_RING?1.5f:4.5f)/720;
        const float *point=step[i%PICK_RING];
        out[i]=*center;
        NavPoint ray=offsetPoint(center->ray,up,point[1]*radius);
        out[i].ray=offsetPoint(ray,right,point[0]*radius);
    }
}
static int pickVisible(const NavPicker *p,const NavPicker *nearby,NavPoint player,NavTarget *target) {
    int valid=pickTarget(p,player,target);
    if (!nearby || target->object) return valid;
    float limit=p->farPlane;
    if (p->hit[FLOOR_MESH].t) limit=navMin(limit,p->hit[FLOOR_MESH].t+1);
    if (p->hit[WALL_MESH].t) limit=navMin(limit,p->hit[WALL_MESH].t+4);
    for (int i=0;i<PICK_EXTRA;i++) {
        float depth=nearby[i].hit[ACTION_MESH].t;
        if (!depth || depth>limit) continue;
        NavTarget candidate;
        if (pickTarget(nearby+i,player,&candidate) && candidate.object) {
            *target=candidate;
            return 1;
        }
    }
    return valid;
}
