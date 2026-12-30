/* 085. Constrain the desired direction before the normal player step.
   The game remains responsible for moving Simon, checking the floor,
   handling collisions and running triggers. */
#include "scene_math.h"
enum { SLIDE_CONTACTS=48, SLIDE_CLEAR=0, SLIDE_STEER=1, SLIDE_STOP=2 };
#define WALL_SIDE_ROOM 45.f
typedef struct { float x,y,limit; } WallContact;
typedef struct { float dx,dy,x,y; } WallGlide;
typedef struct {
    NavPoint feet;
    float ahead,step,dx,dy,previousX,previousY;
    int count,stop;
    WallContact contact[SLIDE_CONTACTS];
} WallProbe;

static WallProbe wallProbe(NavPoint feet,float dx,float dy,float tickStep,int sprint,float rate) {
    /* Allow for one native stride, even at 30 FPS. */
    float dt=navClamp(tickStep/4800.f,.004f,.064f);
    float step=navMax(sprint?835.f:405.f,(sprint?760.f:370.f)*rate)*dt;
    return (WallProbe){.feet=feet,.dx=dx,.dy=dy,.step=step,
                       .ahead=navMax(26.f,step+14.f)};
}
static int continuingSlide(WallGlide last,float dx,float dy) {
    return dx*last.dx+dy*last.dy>.966f;
}
static void wallFollow(WallProbe *w,WallGlide last) {
    /* A bevel can lead onto a face perpendicular to the held input.
       Keep the side Simon was already following through that seam. */
    if (continuingSlide(last,w->dx,w->dy)) {
        w->previousX=last.x;
        w->previousY=last.y;
    }
}
static void wallFace(void *context,NavPoint a,NavPoint b,NavPoint c,int kind) {
    (void)kind;
    WallProbe *w=context;
    NavPoint p=w->feet;
    float range=w->ahead+WALL_SIDE_ROOM;
    if (navMax(a.x,navMax(b.x,c.x))<p.x-range || navMin(a.x,navMin(b.x,c.x))>p.x+range ||
        navMax(a.y,navMax(b.y,c.y))<p.y-range || navMin(a.y,navMin(b.y,c.y))>p.y+range ||
        navMax(a.z,navMax(b.z,c.z))<p.z+6 || navMin(a.z,navMin(b.z,c.z))>p.z+136) return;
    NavPoint n=crossPoint(minusPoint(b,a),minusPoint(c,a));
    float size=hypotf(n.x,n.y);
    if (size<.001f || fabsf(n.z)>.65f*size) return;
    NavPoint tri[]={a,b,c},lower[4],poly[5];
    int count=clipHeight(lower,tri,3,p.z+6,1);
    if (!count || !(count=clipHeight(poly,lower,count,p.z+136,0))) return;
    float x=n.x/size,y=n.y/size;
    if ((a.x-p.x)*x+(a.y-p.y)*y<0) {x=-x;y=-y;}
    /* Keep the *finite* end of the segment. Extending an entire wall
       across an open doorway can stop Simon even in the middle of it. */
    float first=INFINITY,last=-INFINITY,gap=INFINITY;
    for (int i=0;i<count;i++) {
        float u=poly[i].x-p.x,v=poly[i].y-p.y,t=x*v-y*u;
        first=navMin(first,t);last=navMax(last,t);
        gap=navMin(gap,u*x+v*y);
    }
    float edge=navClamp(0,first,last);
    if (!(gap>0 && gap<range)) return;
    /* A second face starting within the next stride already lies under
       the forward part of Simon's collision box. Use its tangent before
       his centre passes the join. Keep posts beside a doorway finite. */
    float along=x*w->previousY-y*w->previousX;
    if (edge*along>0 && fabsf(along)>.86f && fabsf(edge)<w->step+12.f) edge=0;
    float distance=hypotf(gap,edge);
    if (distance>=range) return;
    float nx=(x*gap-y*edge)/distance,ny=(y*gap+x*edge)/distance;
    float toward=nx*w->dx+ny*w->dy;
    /* A step parallel to a long wall needs more lateral clearance,
       especially going downhill. Keep the smaller native footprint at
       posts and for a direct approach to a door, lever or other object. */
    int direct=toward>.985f && fabsf(nx*w->previousY-ny*w->previousX)<.86f;
    float radius=edge?25.f:direct?27.f:WALL_SIDE_ROOM;
    if (direct) {
        if (distance<radius+w->step+1.f) w->stop=1;
        return;
    }
    float limit=navMax(0.f,(distance-radius)/w->ahead);
    if (edge && distance>radius) {
        /* Tangent to a round corner. A parallel path past a post or
           the seam between two wall triangles should remain clear. */
        float f=radius/distance;
        limit=navMax(limit,sqrtf(navMax(0.f,1.f-f*f)));
    }
    if (limit>=1.f) return;
    for (int i=0;i<w->count;i++) {
        WallContact *old=&w->contact[i];
        if (old->x*nx+old->y*ny>.9999f) {
            old->limit=navMin(old->limit,limit);
            return;
        }
    }
    if (w->count<SLIDE_CONTACTS) w->contact[w->count++]=(WallContact){nx,ny,limit};
}
static int clearStep(const WallProbe *w,float x,float y) {
    for (int i=0;i<w->count;i++) {
        WallContact c=w->contact[i];
        if (x*c.x+y*c.y>c.limit+.0005f) return 0;
    }
    return 1;
}
static int wallDirection(const WallProbe *w,float *dx,float *dy) {
    if (w->stop) return SLIDE_STOP;
    if (clearStep(w,w->dx,w->dy)) return SLIDE_CLEAR;
    /* Choose the closest feasible heading, considering every wall at
       a corner at once. */
    float best=-1.f;
    int result=SLIDE_STOP;
    for (int i=0;i<w->count;i++) {
        WallContact c=w->contact[i];
        float side=sqrtf(navMax(0.f,1.f-c.limit*c.limit));
        for (int sign=-1;sign<=1;sign+=2) {
            float x=c.x*c.limit-sign*c.y*side,y=c.y*c.limit+sign*c.x*side;
            float score=x*w->dx+y*w->dy;
            /* Permit a sideways step only when it continues a slide.
               A new head-on approach still stops and so does a dead end. */
            if (score<=.15f && (score<-.08f || x*w->previousX+y*w->previousY<.86f)) continue;
            if (score>best && clearStep(w,x,y)) {
                best=score;*dx=x;*dy=y;result=SLIDE_STEER;
            }
        }
    }
    return result;
}
