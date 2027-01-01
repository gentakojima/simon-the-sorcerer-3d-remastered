/* 102. The active forest spans several dozen click grids. Plan a broad
   itinerary once, then let the existing close-range A* and steering code
   walk each leg on the currently registered collision surfaces. */
enum { GUIDE_STEP=48, GUIDE_W=1408, GUIDE_H=1024, GUIDE_CELLS=GUIDE_W*GUIDE_H,
       GUIDE_ORIGIN_X=-36480, GUIDE_MAX_PATH=8192, GUIDE_BLOCKED=255 };
typedef struct {
    float z;
    int cost,heap;
    short back;
    unsigned char penalty,goal;
} GuideCell;
typedef struct {
    GuideCell cell[GUIDE_CELLS];
    int heap[GUIDE_CELLS+1],length,y0;
    float startZ;
} GuideMap;
static struct {
    NavPoint points[GUIDE_MAX_PATH],goal;
    int length,index;
} guideTrail;

/* The two fields overlap at the paths through the cliff. Use one map at a
   time, reserving a one-cell margin so every visited cell has 8 neighbors. */
static NavPoint guidePoint(const GuideMap *m,int k) {
    return (NavPoint){GUIDE_ORIGIN_X+GUIDE_STEP*(k%GUIDE_W),
                      m->y0+GUIDE_STEP*(k/GUIDE_W),m->cell[k].z};
}
static void guideTriangle(void *context,NavPoint a,NavPoint b,NavPoint c,int wall) {
    if (!navFinite(a) || !navFinite(b) || !navFinite(c)) return;
    GuideMap *m=context;
    float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
    float zx=0,zy=0;
    if (!wall) {
        if (fabsf(det)<.001f) return;
        zx=((b.z-a.z)*(c.y-a.y)-(c.z-a.z)*(b.y-a.y))/det;
        zy=((b.x-a.x)*(c.z-a.z)-(c.x-a.x)*(b.z-a.z))/det;
        if (zx*zx+zy*zy>1.5f) return;
    }
    float radius=wall?96.f:0.f;
    float bottom=navMin(a.z,navMin(b.z,c.z)),top=navMax(a.z,navMax(b.z,c.z));
    int left=(int)ceilf((navMin(a.x,navMin(b.x,c.x))-radius-GUIDE_ORIGIN_X)/GUIDE_STEP);
    int right=(int)floorf((navMax(a.x,navMax(b.x,c.x))+radius-GUIDE_ORIGIN_X)/GUIDE_STEP);
    int low=(int)ceilf((navMin(a.y,navMin(b.y,c.y))-radius-m->y0)/GUIDE_STEP);
    int high=(int)floorf((navMax(a.y,navMax(b.y,c.y))+radius-m->y0)/GUIDE_STEP);
    for (int j=max(1,low);j<=min(high,GUIDE_H-2);j++) {
        float y=m->y0+j*GUIDE_STEP;
        for (int i=max(1,left);i<=min(right,GUIDE_W-2);i++) {
            GuideCell *cell=m->cell+j*GUIDE_W+i;
            float x=GUIDE_ORIGIN_X+i*GUIDE_STEP;
            if (wall) {
                if (!isfinite(cell->z) || cell->penalty==GUIDE_BLOCKED ||
                    bottom>cell->z+136 || top<cell->z+5) continue;
                float r=wallDistance(x,y,cell->z,a,b,c);
                /* Two diagonal rope bridges can be a single coarse cell
                   wide. Penalize their shoulders, then check every step
                   with full body clearance on the fine grid. */
                int bridge=(x>18800 && x<24400 && y>-21200 && y<-13100) ||
                           (x>20700 && x<22100 && y>21500 && y<24100);
                int extra=r<32*32?(bridge && r>=10*10?42:GUIDE_BLOCKED):
                          r<58*58?16:r<96*96?3:0;
                if (extra>cell->penalty) cell->penalty=extra;
            } else if (insideTriangle(x,y,a,b,c,det)) {
                float z=a.z+zx*(x-a.x)+zy*(y-a.y);
                if (navFloor(x,y,z,cell->z,m->startZ,1)) cell->z=z;
            }
        }
    }
}

/* Entering the contest unregisters the rest of the lower field. Some
   hedges, bridges and fences only become solid as their area streams in.
   Include these named surfaces in the broad search. Never register them
   with the game or include them in the fine search. */
static void guideTerrain(SceneGeometry *scene,int land,int wall) {
    static const char *const lower[]={
        "GROUNDSMALLCAVE","DWARFCAVEFLOOR01","LAKEBEDPATH",
        "GROUNDJETTY","GROUNDL1","GROUNDL3","GROUNDL4","GROUNDL5","GROUNDL6",
        "GROUNDL7","GROUNDL8","GROUNDL11","GROUNDGNOMEVIL","GROUNDWITCHBIG",
        "GROUND10","GROUNDLAKEEDGE","RIVERWALK01","GROUNDGNOMECON",
        "UPLOWERWALKFLOOR01","UPLOWERWALKFLOOR02","NEWCLIFFINNERFLOOR",
        "MARSHYROCKS","Z2TEMPLEOVERLAPGROUND","CLIFFTUNFLOOR","LAKEUNDERWATERBRIDGE",
        "BRIDGEPLANKS","Z2RBRIDGE2","Z2ROPEB1","Z2NLTREEWALK01","Z2NLTREEWALK02",
        "Z2NLTREEWALK03","Z2NLTREEWALK04","Z2NLTREEWALK05","Z2NLTREEWALK06",
        "Z2TRIFACE01","Z2FLOORROOT01","Z2ISLANDTREEFLOOR01",NULL
    };
    static const char *const lowerEdges[]={
        "Z2GNOMEFENCEOUTSIDE","Z2GNOMEFENCEINSIDE","Z2GNOMEFENCEENTBITS","Z2GCENTRANCE",
        "GNOMECONROCKS","Z2FENCEWALL03","LOWERHEDGE1","LOWERHEDGE2","LOWERHEDGE3",
        "LOWERHEDGE4","LOWERHEDGE5","LOWERGFENCE1","LOWERFENCEWATER1","WITCHFENCEALL1",
        "RIVEREDGEROCK","WJIONFENCELOWER","LBRIDGEFENCE2","LBRIDGEFENCE3","LBRIDGEFENCE4",
        "LBRIDGEFENCE5","LBRIDGEFENCE15","TOPCLIIFFFENCEBALL","UPLOWERWALKWALL01",
        "LAKEROCKS","Z2JETTYSUPPORTS","Z2JETTYWALLS1","Z2JETTYWALLS2",
        "Z2JETTY04SIDES01","Z2JETTY04SIDES02","FAKEJETTYWALLS","ALLBUSH1","ALLBUSH02",
        "ALLBUSH06","ALLBUSH07","GROUNDRIVERBANK","CLIFFTUNNEL","CLIFFINNER5","CLIFFINNER6","CLIFFINNER7",NULL
    };
    static const char *const upper[]={"ROPEBRIDGE02","OVERHANGCLIFF1",NULL};
    static const char *const upperEdges[]={
        "DWARFCAMPFENCE","Z2BUTFIELDFENCEALL","Z2CORNEDGE01","TUNNELLEFTFENCE","MIDDLEUPPERFENCE",
        "BOTTOMMIDDLEFENCE","BOTTOMMIDLEFTFENCE","LEFTHAYFIELDFENCE","DWARFHUTHALEFENCE",
        "Z2UPPERLANDFENCE01","Z2UPPERLANDFENCE11","Z2UPPERLANCFENCE06",
        "Z2UPPERLANDFENCE03","Z2UPPERLANDFENCE02","Z2UPPERLANDFENCE04",NULL
    };
    const char *const *nodes=land==1?(wall?lowerEdges:lower):(wall?upperEdges:upper);
    visitRegistry(scene,CAMPO(BYTE*,wall?0x608:0x610),wall);
    for (;*nodes && !scene->exhausted;nodes++)
        geometry(scene,sceneNode(*nodes),wall,0);
}

static int guideClear(const GuideCell *p,float z) {
    return p->penalty!=GUIDE_BLOCKED && fabsf(p->z-z)<GUIDE_STEP*1.25f;
}
static void guideHeap(GuideMap *m,int slot,int k) {
    m->heap[slot]=k;m->cell[k].heap=slot;
}
static void guideAdd(GuideMap *m,int k,int cost,int back) {
    GuideCell *p=m->cell+k;
    p->cost=cost;
    p->back=back;
    int n=p->heap?p->heap:++m->length;
    while (n>1 && cost<m->cell[m->heap[n/2]].cost) {
        guideHeap(m,n,m->heap[n/2]);n/=2;
    }
    guideHeap(m,n,k);
}
static int guidePop(GuideMap *m) {
    int k=m->heap[1],last=m->heap[m->length--],n=1;
    m->cell[k].heap=-1;
    if (m->length) {
        while (2*n<=m->length) {
            int best=n*2;
            if (best<m->length && m->cell[m->heap[best+1]].cost<m->cell[m->heap[best]].cost)
                best++;
            if (m->cell[last].cost<=m->cell[m->heap[best]].cost) break;
            guideHeap(m,n,m->heap[best]);n=best;
        }
        guideHeap(m,n,last);
    }
    return k;
}
static int guideAnchor(GuideMap *m,NavPoint p) {
    int x=(int)roundf((p.x-GUIDE_ORIGIN_X)/GUIDE_STEP),y=(int)roundf((p.y-m->y0)/GUIDE_STEP);
    float best=120*120;
    int found=-1;
    for (int j=max(1,y-2);j<=min(GUIDE_H-2,y+2);j++)
        for (int i=max(1,x-2);i<=min(GUIDE_W-2,x+2);i++) {
            int k=j*GUIDE_W+i;
            NavPoint d=minusPoint(guidePoint(m,k),p);
            if (m->cell[k].penalty==GUIDE_BLOCKED || !isfinite(d.z) || fabsf(d.z)>180) continue;
            float score=d.x*d.x+d.y*d.y+.1f*d.z*d.z;
            if (score<best) {found=k;best=score;}
        }
    return found;
}

/* Multi-target Dijkstra finds the nearest booth by walkable distance.
   Keep the terrain samples for the winning trail only. */
static int guideSearch(GuideMap *m,NavPoint feet,const NavPoint *goals,int count,int *chosen) {
    int start=guideAnchor(m,feet),targets=0;
    if (start<0) return 0;
    for (int i=0;i<count;i++) {
        int k=guideAnchor(m,goals[i]);
        if (k>=0 && !m->cell[k].goal) {m->cell[k].goal=i+1;targets++;}
    }
    if (!targets) return 0;
    guideAdd(m,start,0,0);
    while (m->length) {
        int k=guidePop(m);
        GuideCell *p=m->cell+k;
        if (p->goal) {
            int n=0;
            for (int q=k;q!=start;q+=m->cell[q].back) {
                if (n==GUIDE_MAX_PATH-1) return 0;
                n++;
            }
            *chosen=p->goal-1;
            guideTrail.goal=goals[*chosen];
            guideTrail.length=n+1;
            guideTrail.points[n]=guideTrail.goal;
            for (int q=k;q!=start;q+=m->cell[q].back)
                guideTrail.points[--n]=guidePoint(m,q);
            return 1;
        }
        for (int j=-GUIDE_W;j<=GUIDE_W;j+=GUIDE_W) for (int i=-1;i<=1;i++) {
            int d=i+j;
            GuideCell *next=p+d;
            if (next->heap<0 || !guideClear(next,p->z)) continue;
            if (i && j && (!guideClear(p+i,p->z) || !guideClear(p+j,p->z))) continue;
            int cost=p->cost+(i&&j?14:10)+next->penalty;
            if (!next->heap || cost<next->cost) guideAdd(m,k+d,cost,-d);
        }
    }
    return 0;
}
static int guidePlan(NavPoint feet,const NavPoint *goals,int count,int *chosen) {
    guideTrail.length=guideTrail.index=0;
    if (!navFinite(feet) || !goals || count<=0 || count>255 || !chosen) return 0;
    for (int i=0;i<count;i++) if (!navFinite(goals[i])) return 0;
    int land=FLAG(242);
    if (land!=1 && land!=2) return 0;
    GuideMap *m=calloc(1,sizeof *m);
    if (!m) return 0;
    m->startZ=feet.z;
    m->y0=land==1?-42000:-19008;
    for (int k=0;k<GUIDE_CELLS;k++) m->cell[k].z=INFINITY;
    SceneGeometry scene={.face=guideTriangle,.context=m};
    guideTerrain(&scene,land,FLOOR_MESH);
    guideTerrain(&scene,land,WALL_MESH);
    int result=!scene.exhausted && guideSearch(m,feet,goals,count,chosen);
    free(m);
    return result;
}

/* Use the fine pathfinder for actual travel. A point on unloaded terrain
   can be just past a trigger that will register it. Accept a shorter leg
   only if it makes genuine progress towards that point. */
static int guideLeg(NavPoint feet) {
    if (!guideTrail.length || !navFinite(feet)) return -1;
    if (routeLength(feet,guideTrail.goal)<=35 && fabsf(feet.z-guideTrail.goal.z)<55) return 0;
    int i=guideTrail.index,last=guideTrail.length-1;
    while (i<last && routeLength(feet,guideTrail.points[i])<85) i++;
    int end=last-i<=36?last:i+32;
    route.attempts=route.turning=0;
    route.target=(NavTarget){0};
    float start[]={feet.x,feet.y,feet.z};
    int paths=usePaths,wide=longRoutes,posts=doorways;
    usePaths=longRoutes=doorways=guidingWalkway=1;
    int result=-1;
    for (;;) {
        route.goal=guideTrail.points[end];
        if (planRoute(start,NULL,NULL,(EdgeClick){0})>0) {
            NavPoint stop=route.way[route.used-1];
            int match=end;
            while (match>=i && (routeLength(stop,guideTrail.points[match])>35 ||
                   fabsf(stop.z-guideTrail.points[match].z)>55)) match--;
            if (match>=i && routeLength(stop,feet)>16) {
                guideTrail.index=match;
                result=1;
                break;
            }
        }
        if (end<=i) break;
        end=i+(end-i)/2;
    }
    usePaths=paths;longRoutes=wide;doorways=posts;guidingWalkway=0;
    return result;
}
