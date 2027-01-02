/* Mod 023. Read the active collision registries at click time. The
   original game still turns, walks, collides and runs its triggers. */
enum { NAV_RADIUS=96, NAV_EXTRA=352, NAV_MAX=2*NAV_RADIUS+1+NAV_EXTRA,
       NAV_CAPACITY=NAV_MAX*NAV_MAX, NAV_ROUTE=128, NAV_STEP=10, NAV_CURVE_STEPS=12 };
typedef struct {
    float z,clearance;
    int score,cost,previous,heap;
} NavCell;
#include "picking.h"
/* Both mouse picking and the outdoor camera read the live collision
   registries. Keep the traversal budget and destination separate. */
typedef struct {
    int visited,triangles,exhausted;
    void (*face)(void*,NavPoint,NavPoint,NavPoint,int);
    void *context;
    /* A visual query can reject entire subtrees and use animated vertices.
       Navigation still needs the invisible, rigid collision geometry. */
    int (*visible)(void*,const BYTE*);
} SceneGeometry;
typedef struct {
    NavPoint middle,through;
    float width,depth,side;
} Passage;
enum { MAX_PASSAGES=48 };
typedef struct {
    NavCell cell[NAV_CAPACITY];
    int heap[NAV_CAPACITY+1],length;
    int chain[NAV_CAPACITY];
    SceneGeometry scene;
    NavPoint start,goal;
    NavPicker pick,nearby[PICK_EXTRA];
    Passage passages[MAX_PASSAGES];
    int assist,count,scan;
} Navigation;
static Navigation *nav;
static struct {
    NavPoint way[NAV_ROUTE*(NAV_CURVE_STEPS+1)],goal,blocks[3];
    NavTarget target;
    int used,index,zone,attempts,turning,curved,rangeGoal;
    float best;
    DWORD changed;
} route;
static int usePaths,faceTargets,doorways,longRoutes,smoothRoutes;
/* 102. UPLOWERWALKFLOOR02 overlaps the embankment on the switchback.
   At the eastern bridge the tree walkway also passes over solid ground.
   The guide follows the upper deck in both cases. Ordinary click routes
   keep using the floor nearest Simon's current height. */
static int guidingWalkway;
static int navFloor(float x,float y,float z,float old,float startZ,int guide) {
    /* The grass mesh runs underneath the high priest's staircase. Its
       height is closer to Simon's feet at the bottom, but a route across
       the buried grass runs straight into the solid front of the dais. */
    if (route.zone==6 && !guide && x>=-2270 && x<=-1210 &&
        y>=3560 && y<=4110 && z>=-50 && z<=250 &&
        (!isfinite(old) || (old>=-50 && old<=250)))
        return !isfinite(old) || z>old;
    if (guide && ((x>-15000 && x<-13500 && y>-2000 && y<100) ||
                  (x>20300 && x<21550 && y>-19100 && y<-17550)))
        return !isfinite(old) || z>old;
    return fabsf(z-startZ)<fabsf(old-startZ);
}
/* 055. A cut to the reverse camera can be much further from the door
   than its collision mesh. Use the script's trigger pair in world space.
   Never keep pointers to nodes across a load or change of zone. */
static struct { int valid,eyeValid,trailing; NavPoint a,b,eye; } cameraGate;
/* 046. Pick from the whole camera frustum, then grow just the axes that
   need room. A distant click retains the same clearance and step sizes
   as a local one. Leave a margin for going around the destination. */
static struct { int w,h,x,y,origin; float bottom,top; } grid;
static int extraCells(float delta) {
    if (!longRoutes) return 0;
    int needed=(int)ceilf(fabsf(delta)/NAV_STEP)+24-NAV_RADIUS;
    return min(NAV_EXTRA,max(0,needed));
}
static void routeGrid(NavPoint from,NavPoint goal) {
    int dx=extraCells(goal.x-from.x),dy=extraCells(goal.y-from.y);
    grid.w=2*NAV_RADIUS+1+dx;
    grid.h=2*NAV_RADIUS+1+dy;
    grid.x=NAV_RADIUS+(goal.x<from.x?dx:0);
    grid.y=NAV_RADIUS+(goal.y<from.y?dy:0);
    grid.origin=grid.y*grid.w+grid.x;
    grid.bottom=(longRoutes?navMin(from.z,goal.z):from.z)-480;
    grid.top=(longRoutes?navMax(from.z,goal.z):from.z)+650;
}
static float navX(float x) {return grid.x+(x-nav->start.x)/NAV_STEP;}
static float navY(float y) {return grid.y+(y-nav->start.y)/NAV_STEP;}
static NavPoint navPoint(int k) {
    return (NavPoint){nav->start.x+(k%grid.w-grid.x)*NAV_STEP,
                      nav->start.y+(k/grid.w-grid.y)*NAV_STEP,nav->cell[k].z};
}
static float segmentDistance(float x,float y,NavPoint a,NavPoint b) {
    float dx=b.x-a.x,dy=b.y-a.y,len=dx*dx+dy*dy;
    x-=a.x;y-=a.y;
    if (len>0.00001f) {
        float t=navClamp((x*dx+y*dy)/len,0,1);
        x-=dx*t;y-=dy*t;
    }
    return x*x+y*y;
}
static int insideTriangle(float x,float y,NavPoint a,NavPoint b,NavPoint c,float det) {
    float u=((x-a.x)*(c.y-a.y)-(y-a.y)*(c.x-a.x))/det;
    float v=((y-a.y)*(b.x-a.x)-(x-a.x)*(b.y-a.y))/det;
    return u>=-.0001f && v>=-.0001f && u+v<=1.0001f;
}
static float wallDistance(float x,float y,float floor,NavPoint a,NavPoint b,NavPoint c) {
    NavPoint tri[]={a,b,c},lower[4],poly[5];
    int n=clipHeight(lower,tri,3,floor+5,1);
    if (!n) return INFINITY;
    n=clipHeight(poly,lower,n,floor+136,0);
    float d=INFINITY;
    for (int i=0;i<n;i++) {
        NavPoint p=poly[i],q=poly[(i+1)%n];
        if (i && i+1<n) {
            float det=(p.x-poly[0].x)*(q.y-poly[0].y)-(q.x-poly[0].x)*(p.y-poly[0].y);
            if (fabsf(det)>.001f && insideTriangle(x,y,poly[0],p,q,det)) return 0;
        }
        d=navMin(d,segmentDistance(x,y,p,q));
    }
    return d;
}
/* The eye door has one camera trigger beyond its two posts. Match the
   span from the corridor side only, including after the rebirth pan. */
static float eyeDoorDistance(Passage p) {
    if (!cameraGate.eyeValid || p.through.x<=.95f || nav->start.x>=cameraGate.eye.x-140) return 0;
    NavPoint d=minusPoint(cameraGate.eye,p.middle),across={p.through.y,-p.through.x,0};
    float distance=dotPoint(d,p.through);
    return distance>140 && distance<420 && fabsf(dotPoint(d,across))<35?distance:0;
}
static int aboveEyeDoor(Passage p) {
    return nav->pick.eye.z+nav->pick.ray.z*p.depth>p.middle.z && eyeDoorDistance(p) &&
           p.middle.x-nav->start.x<NAV_RADIUS*NAV_STEP &&
           fabsf(cameraGate.eye.y-nav->start.y)<200 && fabsf(cameraGate.eye.z-nav->start.z)<200;
}

/* A horizontal lower edge of a vertical wall can be the top of a doorway.
   Project only spans directly under the pointer. The completed collision
   map below decides whether they really lead to walkable floor. */
static void checkLintel(NavPoint a,NavPoint b,NavPoint top) {
    if (fabsf(a.z-b.z)>4 || top.z<a.z+12 || nav->count>=MAX_PASSAGES) return;
    NavPoint d=minusPoint(b,a);
    float width=hypotf(d.x,d.y);
    if (width<74 || width>310) return;
    NavPoint across={d.x/width,d.y/width,0},through={across.y,-across.x,0};
    NavPoint middle=offsetPoint(a,d,.5f);
    if (fabsf(dotPoint(minusPoint(top,middle),through))>10) return;
    const NavPicker *p=&nav->pick;
    float slope=dotPoint(p->ray,through);
    if (fabsf(slope)<.22f) return;
    float depth=dotPoint(minusPoint(middle,p->eye),through)/slope;
    if (depth<p->nearPlane || depth>=p->farPlane) return;
    NavPoint contact=minusPoint(offsetPoint(p->eye,p->ray,depth),middle);
    float side=fabsf(dotPoint(contact,across));
    if (side>width*.5f+3 || contact.z< -330) return;
    if (slope<0) through=minusPoint((NavPoint){0},through);
    Passage span={middle,through,width,depth,side};
    /* During the pan the same pixel crosses the ceiling, the projecting
       beam and the door. Test the height at the door even when the ray
       points down from a high camera. */
    if (contact.z>4 && (contact.z>330 || !aboveEyeDoor(span))) return;
    nav->passages[nav->count++]=span;
}
static void scanTriangle(NavPoint a,NavPoint b,NavPoint c,int wall,float minZ) {
    if (doorways && wall==WALL_MESH && nav->pick.enabled && minZ>nav->start.z+95) {
        checkLintel(a,b,c);checkLintel(b,c,a);checkLintel(c,a,b);
    }
    pickFace(&nav->pick,a,b,c,wall);
    if (nav->assist)
        for (int i=0;i<PICK_EXTRA;i++) pickFace(nav->nearby+i,a,b,c,wall);
}
static void rasterTriangle(NavPoint a,NavPoint b,NavPoint c,int wall) {
    if (!navFinite(a) || !navFinite(b) || !navFinite(c)) return;
    float minZ=navMin(a.z,navMin(b.z,c.z)), maxZ=navMax(a.z,navMax(b.z,c.z));
    if (!nav->scan && (minZ>grid.top || maxZ<grid.bottom)) return;
    float det=(b.x-a.x)*(c.y-a.y)-(c.x-a.x)*(b.y-a.y);
    float zx=0,zy=0;
    if (!wall) {
        if (fabsf(det)<.001f) return;
        zx=((b.z-a.z)*(c.y-a.y)-(c.z-a.z)*(b.y-a.y))/det;
        zy=((b.x-a.x)*(c.z-a.z)-(c.x-a.x)*(b.z-a.z))/det;
        if (zx*zx+zy*zy>1.5f) return;
    }
    if (nav->scan) {scanTriangle(a,b,c,wall,minZ);return;}
    float radius=wall?60.f:0.f;
    float loX=navX(navMin(a.x,navMin(b.x,c.x))-radius);
    float hiX=navX(navMax(a.x,navMax(b.x,c.x))+radius);
    float loY=navY(navMin(a.y,navMin(b.y,c.y))-radius);
    float hiY=navY(navMax(a.y,navMax(b.y,c.y))+radius);
    if (loX>grid.w-1 || loY>grid.h-1 || hiX<0 || hiY<0) return;
    int x0=max(0,(int)floorf(loX)),x1=min(grid.w-1,(int)ceilf(hiX));
    int y0=max(0,(int)floorf(loY)),y1=min(grid.h-1,(int)ceilf(hiY));
    if (nav->pick.enabled) scanTriangle(a,b,c,wall,minZ);
    if (wall==ACTION_MESH) return;
    for (int j=y0;j<=y1;j++) for (int i=x0;i<=x1;i++) {
        int k=j*grid.w+i;
        NavCell *cell=nav->cell+k;
        float x=nav->start.x+(i-grid.x)*NAV_STEP,y=nav->start.y+(j-grid.y)*NAV_STEP;
        if (wall) {
            if (!isfinite(cell->z) || maxZ<cell->z+5 || minZ>cell->z+136) continue;
            float d=0;
            if (doorways) d=wallDistance(x,y,cell->z,a,b,c);
            else if (fabsf(det)<.001f || !insideTriangle(x,y,a,b,c,det))
                d=navMin(segmentDistance(x,y,a,b),navMin(segmentDistance(x,y,b,c),segmentDistance(x,y,c,a)));
            cell->clearance=navMin(d,cell->clearance);
        } else if (insideTriangle(x,y,a,b,c,det)) {
            float z=a.z+zx*(x-a.x)+zy*(y-a.y);
            if (navFloor(x,y,z,cell->z,nav->start.z,guidingWalkway)) cell->z=z;
        }
    }
}
static NavPoint worldPosition(const float *m,const float *p) {
    return (NavPoint){m[0]+m[12]*(m[3]*p[0]+m[4]*p[1]+m[5]*p[2]),
                      m[1]+m[12]*(m[6]*p[0]+m[7]*p[1]+m[8]*p[2]),
                      m[2]+m[12]*(m[9]*p[0]+m[10]*p[1]+m[11]*p[2])};
}
static void geometry(SceneGeometry *scene,BYTE *node,int wall,int depth) {
    if (!node || scene->exhausted) return;
    if (depth>32 || ++scene->visited>30000) {scene->exhausted=1;return;}
    if (scene->visible && !scene->visible(scene->context,node)) return;
    DWORD type=*(DWORD*)node;
    if (type==0x5bba70 || type==0x5bd040 || (scene->visible && type==0x5bd13c)) {
        BYTE **kids=*(BYTE***)(node+0x84);
        unsigned count=*(unsigned*)(node+0x8c);
        if (!kids || count>8192) return;
        for (unsigned i=0;i<count && !scene->exhausted;i++) geometry(scene,kids[i],wall,depth+1);
    } else if (type==0x5bbbe4 || (scene->visible && type==0x5bd5d4)) {
        BYTE *world=*(BYTE**)(node+0x10);
        if (!world) return;
        int nv=*(WORD*)(node+0x80),ni=*(WORD*)(node+0xb4);
        int skin=type==0x5bd5d4 && *(BYTE**)(node+0xc0);
        const float *v=*(float**)(skin?world+0x6c:node+0x84);
        const WORD *idx=*(WORD**)(node+0xb8);
        if (!v || !idx || ni%3 || !nv || !ni) return;
        const float *m=(const float*)(world+8);
        for (int i=0;i<ni;i+=3) {
            if (++scene->triangles>240000) {scene->exhausted=1;return;}
            if (idx[i]>=nv || idx[i+1]>=nv || idx[i+2]>=nv) continue;
            if (skin) {
                /* Ni3dsSkin has already transformed these to world space. */
                NavPoint corners[3];
                for (int j=0;j<3;j++) memcpy(corners+j,v+idx[i+j]*3,sizeof(NavPoint));
                scene->face(scene->context,corners[0],corners[1],corners[2],wall);
                continue;
            }
            scene->face(scene->context,worldPosition(m,v+idx[i]*3),worldPosition(m,v+idx[i+1]*3),
                        worldPosition(m,v+idx[i+2]*3),wall);
        }
    }
}
static void visitRegistry(SceneGeometry *scene,BYTE *registry,int wall) {
    if (!registry) return;
    BYTE **entry=(BYTE**)(registry+0x2c);
    for (int i=0;entry && !scene->exhausted && i<4096;i++,entry=(BYTE**)entry[1])
        geometry(scene,entry[0],wall,0);
}
static void routeFace(void *context,NavPoint a,NavPoint b,NavPoint c,int wall) {
    (void)context;
    rasterTriangle(a,b,c,wall);
}
static void collisionMap(int wall) {
    visitRegistry(&nav->scene,CAMPO(BYTE*,wall?0x608:0x610),wall);
}

/* Use the script's interaction point, including LookBetween and Offset.
   The visual mesh and the interaction point need not share an origin. */
static int objectFocus(BYTE *ctrl,NavPoint *focus) {
    BYTE *node=*(BYTE**)ctrl;
    if (!node || !*(BYTE**)(node+0x10)) return 0;
    memcpy(focus,*(BYTE**)(node+0x10)+8,sizeof *focus);
    BYTE *other=*(BYTE**)(ctrl+0x20);
    if (other && *(BYTE**)(other+0x10)) {
        NavPoint w;
        memcpy(&w,*(BYTE**)(other+0x10)+8,sizeof w);
        *focus=offsetPoint(*focus,minusPoint(w,*focus),.5f);
    }
    NavPoint delta;
    memcpy(&delta,ctrl+0x14,sizeof delta);
    *focus=offsetPoint(*focus,delta,1);
    return navFinite(*focus);
}
static void pickObjects(void) {
    BYTE **entry=(BYTE**)(juego+0x2644);
    for (int i=0;entry && !nav->scene.exhausted && i<4096;i++,entry=(BYTE**)entry[1]) {
        BYTE *ctrl=*entry;
        if (!ctrl || !ctrl[0x10]) continue;
        NavPoint focus;
        if (!objectFocus(ctrl,&focus) || (!nav->scan && (fabsf(focus.x-nav->start.x)>1350 ||
            fabsf(focus.y-nav->start.y)>1350 || fabsf(focus.z-nav->start.z)>630))) continue;
        nav->pick.focus=focus;
        nav->pick.range=*(float*)(ctrl+4);
        if (nav->assist) for (int j=0;j<PICK_EXTRA;j++) {
            nav->nearby[j].focus=focus;
            nav->nearby[j].range=nav->pick.range;
        }
        geometry(&nav->scene,*(BYTE**)ctrl,ACTION_MESH,0);
    }
}

/* Octile A* with an indexed binary heap. One entry per cell, including
   improvements. Tight initial clearances allow walking away from walls. */
static int walkable(int k) {
    NavCell *c=nav->cell+k;
    if (!isfinite(c->z)) return 0;
    if (c->clearance>=32*32) return 1;
    int dx=k%grid.w-grid.x,dy=k/grid.w-grid.y;
    return dx*dx+dy*dy<=16 && c->clearance>=9*9 &&
           c->clearance+1>=nav->cell[grid.origin].clearance;
}
static int navStep(int k,int l) {
    if (!walkable(l) || fabsf(nav->cell[l].z-nav->cell[k].z)>17) return 0;
    int dx=l%grid.w-k%grid.w,dy=l/grid.w-k/grid.w;
    return !dx || !dy || (walkable(k+dx) && walkable(k+dy*grid.w));
}
static int estimate(int k,int goal) {
    int dx=abs(k%grid.w-goal%grid.w),dy=abs(k/grid.w-goal/grid.w);
    return 10*max(dx,dy)+4*min(dx,dy);
}
static int before(int a,int b) {
    NavCell *x=nav->cell+a,*y=nav->cell+b;
    return x->score<y->score || (x->score==y->score && x->cost>y->cost);
}
static void heapAt(int n,int k) {nav->heap[n]=k;nav->cell[k].heap=n;}
static void enqueue(int k,int cost,int prev,int goal) {
    NavCell *cell=nav->cell+k;
    cell->cost=cost;cell->score=cost+estimate(k,goal);cell->previous=prev;
    int n=cell->heap?cell->heap:++nav->length;
    while (n>1 && before(k,nav->heap[n/2])) {
        heapAt(n,nav->heap[n/2]);n/=2;
    }
    heapAt(n,k);
}
static int takeNext(void) {
    int top=nav->heap[1],last=nav->heap[nav->length--],n=1;
    nav->cell[top].heap=-1;
    if (nav->length) {
        while (2*n<=nav->length) {
            int best=n*2;
            if (best<nav->length && before(nav->heap[best+1],nav->heap[best])) best++;
            if (!before(nav->heap[best],last)) break;
            heapAt(n,nav->heap[best]);n=best;
        }
        heapAt(n,last);
    }
    return top;
}
/* A destination on a wall may have a decorative ledge, a step, or
   a corner at its base. Score only cells actually reached by A* and
   stay on the selected face when there is walkable space on both sides. */
static float approachScore(int k,float *fromFocus) {
    NavPoint foot=navPoint(k);
    NavPoint d=minusPoint(foot,nav->goal);
    float score=d.x*d.x+d.y*d.y;
    if (route.target.face) {
        NavPoint base=minusPoint(foot,route.target.base);
        if (base.z>20 || dotPoint(base,route.target.normal)<-5) return INFINITY;
        if (route.target.range>0) {
            NavPoint f=minusPoint(foot,route.target.focus);
            float maxDist=navMax(15,route.target.range-13);
            *fromFocus=f.x*f.x+f.y*f.y;
            if (*fromFocus>maxDist*maxDist) score+=128*128;
        }
    }
    return score;
}
static int navSearch(int goal) {
    const float maxGap2=180*180;
    int closest=grid.origin,inRange=-1;
    float nearest=INFINITY,bestDistance=INFINITY;
    route.rangeGoal=0;
    /* A large actor can stand inside a collision boundary wider than
       the normal approach. Keep the cheapest reachable position within
       its scripted radius, allowing for the stopping distance and two
       grid steps. Only use it if the intended approach is blocked. */
    float reach=route.target.object?navMax(0,route.target.range-13-2*NAV_STEP):0;
    enqueue(grid.origin,0,-1,goal);
    while (nav->length) {
        int k=takeNext();
        float distance=INFINITY,score=approachScore(k,&distance);
        if (k==goal && score<100) return k;
        if (score<nearest) {nearest=score;closest=k;}
        if (reach>0 && nearest>maxGap2 && distance<=reach*reach && isfinite(score) &&
            (inRange<0 || nav->cell[k].cost<nav->cell[inRange].cost ||
             (nav->cell[k].cost==nav->cell[inRange].cost && distance<bestDistance))) {
            inRange=k;bestDistance=distance;
        }
        int x=k%grid.w,y=k/grid.w;
        for (int j=-1;j<=1;j++) for (int i=-1;i<=1;i++) {
            if (x+i<0 || y+j<0 || x+i>=grid.w || y+j>=grid.h || !(i||j)) continue;
            int n=k+j*grid.w+i;
            NavCell *next=nav->cell+n;
            if (next->heap<0 || !navStep(k,n)) continue;
            int extra=next->clearance<40*40?8:next->clearance<50*50?2:0;
            int cost=nav->cell[k].cost+(i&&j?14:10)+extra;
            if (!next->heap || cost<next->cost) enqueue(n,cost,k,goal);
        }
    }
    if (route.target.face && nearest>maxGap2) {
        route.rangeGoal=inRange>=0;
        return inRange;
    }
    return closest;
}
static int lineOfSight(int from,int to) {
    int x=from%grid.w,y=from/grid.w,dx=to%grid.w-x,dy=to/grid.w-y;
    int n=max(abs(dx),abs(dy)),prev=from;
    for (int i=1;i<=n;i++) {
        int xx=x+(dx*i+(dx<0?-n/2:n/2))/n,yy=y+(dy*i+(dy<0?-n/2:n/2))/n;
        int k=yy*grid.w+xx;
        if (!navStep(prev,k)) return 0;
        prev=k;
    }
    return 1;
}
static int cellAt(NavPoint p) {
    if (!navFinite(p)) return -1;
    int i=(int)floorf(navX(p.x)+.5f),j=(int)floorf(navY(p.y)+.5f);
    return i<0 || j<0 || i>=grid.w || j>=grid.h ? -1 : j*grid.w+i;
}
#include "smooth_routes.h"
#include "corridor.h"
static int beyondCameraCut(Passage p,float floor) {
    NavPoint across={p.through.y,-p.through.x,0};
    /* The eye closes its door on a single trigger. There is no paired
       reverse trigger. The normal 120-unit exit ends in the doorway. */
    float distance=eyeDoorDistance(p);
    if (distance && fabsf(cameraGate.eye.z-floor)<200)
        return (int)ceilf((distance+20)/NAV_STEP)*NAV_STEP;
    if (!cameraGate.valid) return 0;
    NavPoint a=cameraGate.a,b=cameraGate.b;
    if (fabsf(a.z-floor)>200 || fabsf(b.z-floor)>200) return 0;
    a=minusPoint(a,p.middle);b=minusPoint(b,p.middle);
    if (fabsf(dotPoint(a,across))>35 || fabsf(dotPoint(b,across))>35) return 0;
    float da=dotPoint(a,p.through),db=dotPoint(b,p.through);
    float nearCut=navMin(da,db),farCut=navMax(da,db);
    if (nearCut>=-30 || farCut<=30 || farCut-nearCut>480) return 0;
    /* Through points away from the active camera. Repeating the click
       between the two triggers must keep that direction. Leave room to
       decelerate past the cut, even at the edge of a grid cell. */
    return (int)ceilf((farCut+55)/NAV_STEP)*NAV_STEP;
}
/* A ray through a narrow opening often hits the far jamb or a remote
   wall. Aim across the threshold instead of turning to face that wall.
   Require two posts and enough headroom and floor on BOTH sides. */
static int pickPassage(NavTarget *target) {
    if (!doorways || target->object) return 0;
    float depth=nav->pick.farPlane;
    NavPoint goal={0};
    int found=0;
    for (int i=0;i<nav->count;i++) {
        Passage p=nav->passages[i];
        if (p.depth>=depth) continue;
        const NavHit *wall=nav->pick.hit+WALL_MESH;
        float floor=nav->pick.hit[FLOOR_MESH].t;
        if (floor && floor+16<p.depth) continue;
        if (wall->t && wall->t+12<p.depth) {
            /* The whole face must clear the opening. A tall obstruction
               can also be hit above the lintel but extends to the floor. */
            if (wall->bottom<p.middle.z-4 || !aboveEyeDoor(p)) continue;
        }
        int k=cellAt(p.middle);
        if (k<0 || !walkable(k)) continue;
        float z=nav->cell[k].z,h=p.middle.z-z;
        if (h<142 || h>310 || nav->pick.eye.z+nav->pick.ray.z*p.depth<z-8) continue;
        NavPoint across={p.through.y,-p.through.x,0};
        int posts=0;
        for (int dir=-1;dir<=1;dir+=2) {
            for (float s=10;s<=p.width*.55f+13;s+=10) {
                int j=cellAt(offsetPoint(p.middle,across,dir*s));
                if (j<0 || !isfinite(nav->cell[j].z)) break;
                if (nav->cell[j].clearance<12*12) {
                    if (p.side<s+17) posts++;
                    break;
                }
            }
        }
        if (posts<2) continue;
        float side=dotPoint(minusPoint(nav->start,p.middle),p.through);
        int cut=beyondCameraCut(p,z);
        /* ShoulderCam trails Simon through the arch. A lintel between
           him and the camera must not pull a distant click back through
           the opening he just cleared. Fixed reverse shots still can. */
        if (!cut && cameraGate.trailing && side>42) continue;
        int dir=!cut && side>42?-1:1;
        int entry=cellAt(offsetPoint(p.middle,p.through,-dir*46));
        if (entry<0 || !walkable(entry) || !lineOfSight(k,entry)) continue;
        for (int step=cut?cut:120;step>=60;step-=10) {
            int exit=cellAt(offsetPoint(p.middle,p.through,dir*step));
            if (exit<0 || !walkable(exit) || !lineOfSight(k,exit)) continue;
            depth=p.depth;goal=navPoint(exit);found=1;
            break;
        }
    }
    if (found) *target=(NavTarget){.goal=goal};
    return found;
}
static int planRoute(const float *start,const float *eye,const float *ray,EdgeClick edge) {
    route.index=route.used=route.curved=0;
    if (!usePaths) return -1;
    if (!nav) nav=malloc(sizeof *nav);
    if (!nav) return -1;
    nav->scene=(SceneGeometry){.face=routeFace};
    nav->length=nav->count=0;
    nav->start=(NavPoint){start[0],start[1],start[2]};
    nav->goal=route.goal;
    if (!navFinite(nav->goal) || !navFinite(nav->start)) return 0;
    beginPicking(&nav->pick,eye,ray);
    nav->assist=faceTargets && nav->pick.enabled;
    if (eye) {
        BYTE *camera=CAMPO(BYTE*,0x294);
        const float *fr=(const float*)(camera+0x160);
        if (fr[4]>0 && fr[5]>fr[4]) {
            nav->pick.nearPlane=fr[4];nav->pick.farPlane=fr[5];
        }
        if (nav->assist) nearbyRays(nav->nearby,&nav->pick,eye,
                                    (fr[2]-fr[3])*pickScale(*(const float*)(camera+0xc0)));
    }
    int hit=0;
    nav->scan=longRoutes && nav->pick.enabled;
    if (nav->scan) {
        collisionMap(0);
        collisionMap(1);
        if (faceTargets) pickObjects();
        hit=pickVisible(&nav->pick,nav->assist?nav->nearby:NULL,nav->start,&route.target);
        nav->scan=nav->pick.enabled=nav->assist=0;
        if (nav->scene.exhausted || (!hit && !nav->count)) return 0;
        if (hit) nav->goal=route.target.goal;
        else nav->goal=nav->passages[0].middle;
        if (!navFinite(nav->goal)) return 0;
        nav->scene.visited=nav->scene.triangles=0;
    }
    routeGrid(nav->start,nav->goal);
    for (int k=0;k<grid.w*grid.h;k++) nav->cell[k]=(NavCell){.z=INFINITY,.clearance=1.e7f};
    collisionMap(0);
    if (!isfinite(nav->cell[grid.origin].z) || fabsf(start[2]-nav->cell[grid.origin].z)>32)
        return eye && nav->pick.hit[FLOOR_MESH].t?-1:0;
    collisionMap(1);
    if (eye) {
        if (!longRoutes) {
            if (faceTargets) pickObjects();
            hit=pickVisible(&nav->pick,nav->assist?nav->nearby:NULL,nav->start,&route.target);
        }
        if (!pickPassage(&route.target)) {
            if (!hit) return 0;
            extendCorridor(&route.target,edge);
        }
        route.goal=nav->goal=route.target.goal;
    }
    if (nav->scene.exhausted) return 0;
    nav->pick.enabled=nav->assist=0;
    for (int i=0;i<route.attempts;i++) {
        NavPoint b=route.blocks[i];
        rasterTriangle(b,b,b,1);
    }
    int gx=(int)navClamp(navX(nav->goal.x)+.5f,0,grid.w-1);
    int gy=(int)navClamp(navY(nav->goal.y)+.5f,0,grid.h-1);
    int n=0,end=navSearch(gy*grid.w+gx);
    if (end<0) return 0;
    if (end==grid.origin && faceTargets && route.target.face) {
        route.turning=1;route.way[route.used++]=nav->start;
    }
    for (int k=end;k!=grid.origin;k=nav->cell[k].previous) nav->chain[n++]=k;
    int k=grid.origin;
    while (n && route.used<NAV_ROUTE) {
        int j=n-1;
        while (j>0 && lineOfSight(k,nav->chain[j-1])) j--;
        k=nav->chain[j];route.way[route.used++]=navPoint(k);
        n=j;
    }
    if (smoothRoutes && route.used>1) roundRoute();
    route.best=1.e8f;route.changed=ahora;
    return route.used;
}
