/* 046. The first temple corridor has tracking shots aimed down ramps.
   As Simon approaches the camera the visible floor can end at his feet.
   Only an edge click in these shots asks to continue beyond that point. */
#include <string.h>
typedef struct { NavPoint axis; int steps,toward; } EdgeClick;
static int corridorShot(const char *name) {
    return name && ((!strncmp(name,"Z1C1CAM",7) && name[7]>='1' && name[7]<='9' && !name[8]) ||
                    !strcmp(name,"NewCamera1"));
}
/* Two shots run out of floor before the camera cut. Z1C1CAM9 looks
   diagonally into the life-pad alcove. Z1C2CAM4 looks uphill as Simon
   descends toward the sprint tutorial. Both exits head east (+X).
   The pad itself and the door back to the puzzle stay selectable. */
static inline const char *corridorExit(const char *shot,int x,int y,int width,int height) {
    if (!shot || x<0 || y<0 || x>=width || y>=height) return NULL;
    if (!strcmp(shot,"Z1C1CAM9") &&
        (y>=.86f*height || (x>=width-.27f*height && y>=.24f*height)))
        return "Z1C1TRIG7A";
    if (!strcmp(shot,"Z1C2CAM4") && y>=.76f*height && fabsf(x-width*.5f)<.75f*height)
        return "Z1C2TRIG1A";
    return NULL;
}

/* After the boulder, Z1ALCOVECAM can see the opposite door across
   the lava. Intersect the actual 250 x 310 opening in the near wall
   first. Its position on screen changes as the camera tracks Simon.
   Aim beyond Z1R3TRIG2A, on solid ground before the invisible path. */
static inline int alcoveClick(NavPoint *goal,const float *eye,const float *ray) {
    const NavPoint sill={1675.3f,-380,-2055};
    if (ray[0]>=-.001f || eye[0]<=sill.x) return 0;
    float t=(sill.x-eye[0])/ray[0];
    float y=eye[1]+t*ray[1]-sill.y,z=eye[2]+t*ray[2]-sill.z;
    if (!(fabsf(y)<=125 && z>=0 && z<=310)) return 0;
    *goal=sill;
    goal->x-=170;
    return 1;
}

/* The invisible floor is 80 units across. Project onto its height before
   considering the lava, statues or invisible edge walls, then widen the
   click tolerance around the five runs of Z1R3SPECIALFLOOR. Only the
   destination snaps. A* still checks every step on the actual floor. */
static inline int faithClick(NavPoint *goal,const float *eye,const float *ray) {
    const float z=-2094.63f;
    if (ray[2]>=-.001f || eye[2]<=z) return 0;
    float t=(z-eye[2])/ray[2];
    NavPoint p={eye[0]+t*ray[0],eye[1]+t*ray[1],z};
    if (!navFinite(p)) return 0;
    if (p.x<580 || p.x>1380) {
        /* From overhead the invisible boundary can hide a perfectly
           reachable landing. Leave both doorway approaches to picking. */
        if (p.x<400 || p.x>1530 || p.y< -980 || p.y>260) return 0;
        *goal=p;
        return 1;
    }
    static const NavPoint path[]={
        {555,-530,0},{850,-530,0},{850,-300,0},
        {1100,-300,0},{1100,60,0},{1405,60,0}
    };
    float best=210*210;
    int found=0;
    for (unsigned i=1;i<sizeof path/sizeof *path;i++) {
        NavPoint a=path[i-1],d=minusPoint(path[i],a);
        float u=navClamp(dotPoint(minusPoint(p,a),d)/dotPoint(d,d),0,1);
        NavPoint q=offsetPoint(a,d,u);
        q.z=z;
        NavPoint delta=minusPoint(p,q);
        float gap=dotPoint(delta,delta);
        if (gap<best) {best=gap;*goal=q;found=1;}
    }
    return found;
}
static EdgeClick corridorClick(const float *view,int x,int y,int width,int height) {
    EdgeClick none={0};
    if (!view || x<0 || y<0 || x>=width || y>=height) return none;
    int side=min(x,width-1-x),end=min(y,height-1-y);
    int vertical=end<=side;
    /* Use screen height on both axes to keep the margin consistent on
       ultrawide displays. Ease into the extra distance over the last fifth. */
    float amount=navClamp((.2f-(float)min(side,end)/height)/.12f,0,1);
    if (!amount) return none;
    int v=vertical?3:9;
    float sign=vertical?(y>height/2?-1:1):(x<width/2?-1:1);
    NavPoint axis=flatUnit((NavPoint){sign*view[v],sign*view[v+1],0});
    /* These halls run along the world axes. Ignore small changes in yaw
       as the camera tracks Simon off centre, but keep oblique shots exact. */
    if (fabsf(axis.x)>.85f) axis=(NavPoint){copysignf(1,axis.x),0,0};
    else if (fabsf(axis.y)>.85f) axis=(NavPoint){0,copysignf(1,axis.y),0};
    else return none;
    int steps=(int)lroundf(340.f/NAV_STEP*amount*amount*(3-2*amount));
    return (EdgeClick){axis,steps,vertical && sign<0};
}
/* Find a clear continuation on this floor. A small lateral adjustment
   can thread the opening between posts, never a wall or a gap. */
static int corridorLane(int k,NavPoint axis,int steps) {
    NavPoint end=offsetPoint(navPoint(k),axis,steps*NAV_STEP);
    NavPoint side={axis.y,-axis.x,0};
    int span=min(8,steps/3),best=-1;
    float score=-INFINITY;
    for (int i=-span;i<=span;i++) {
        int n=cellAt(offsetPoint(end,side,i*NAV_STEP));
        if (n<0 || !walkable(n)) continue;
        float value=navMin(64,sqrtf(nav->cell[n].clearance))-4*abs(i);
        if (value>score && lineOfSight(k,n)) {score=value;best=n;}
    }
    return best;
}
static void extendCorridor(NavTarget *target,EdgeClick edge) {
    if (!edge.steps || target->face || target->object) return;
    int k=cellAt(target->goal);
    if (k<0 || !isfinite(nav->cell[k].z) || fabsf(nav->cell[k].z-target->goal.z)>17) return;
    NavPoint delta=minusPoint(target->goal,nav->start);
    NavPoint axis=edge.axis,side={axis.y,-axis.x,0};
    float along=dotPoint(delta,axis);
    if (along< -60 || along>850 || fabsf(dotPoint(delta,side))>165) return;
    /* A floor hit beside a post can round just inside Simon's clearance.
       Allow one sideways cell on the same floor to clear the post. */
    if (!walkable(k)) {
        int a=cellAt(offsetPoint(navPoint(k),side,NAV_STEP));
        int b=cellAt(offsetPoint(navPoint(k),side,-NAV_STEP));
        if (a>=0 && navStep(k,a)) k=a;
        else if (b>=0 && navStep(k,b)) k=b;
        else return;
    }
    /* At the elbow one camera looks down BOTH arms. Stopping directly
       under it hides the way out. Only follow a bend when there is exactly
       one clear exit and the floor connects all the way to it. */
    if (edge.toward && edge.steps*NAV_STEP>=180) {
        NavPoint d=minusPoint(nav->pick.eye,target->goal);
        float ahead=dotPoint(d,axis);
        int pivot=-1;
        if (ahead>0 && ahead<=edge.steps*NAV_STEP+210 && fabsf(dotPoint(d,side))<120)
            pivot=corridorLane(k,axis,(int)lroundf(ahead/NAV_STEP));
        if (pivot>=0 && corridorLane(pivot,axis,250/NAV_STEP)<0) {
            int left=corridorLane(pivot,side,310/NAV_STEP);
            int right=corridorLane(pivot,(NavPoint){-side.x,-side.y,0},310/NAV_STEP);
            if ((left>=0)!=(right>=0)) {
                target->goal=navPoint(left>=0?left:right);
                target->corner=1;
                return;
            }
        }
    }
    for (int i=edge.steps;i>0;i--) {
        int n=corridorLane(k,axis,i);
        if (n>=0) {target->goal=navPoint(n);return;}
    }
}
