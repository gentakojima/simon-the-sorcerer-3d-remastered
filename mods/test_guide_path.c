/* 102. Exercise both forest grids without a game process or a copy of
   any game terrain. The existing click planner has its own detailed tests. */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
static BYTE storage[9000],*juego=storage;
static DWORD ahora;
#define CAMPO(t,k) (*(t*)(juego+(k)))
#define FLAG(n) CAMPO(short,0xc18+2*(n))
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#include "recursos/plus/pathfinding.h"

static BYTE *sceneNode(const char *name) {
    (void)name;
    return NULL;
}
static int fence,missing;
static void testTerrain(SceneGeometry *s,BYTE *registry,int wall) {
    (void)registry;
    /* A 12,000-unit sloping field. A long fence along x=0 has an
       opening at its north end, unless that end is fenced off too. */
    if (!wall) {
        NavPoint a={-6000,-1800,-300},b={6000,-1800,300};
        NavPoint c={6000,1800,300},d={-6000,1800,-300};
        s->face(s->context,a,b,c,wall);
        s->face(s->context,c,d,a,wall);
    } else if (fence) {
        int y=fence==1?1200:1800;
        NavPoint a={0,-1800,-50},b={0,y,-50},c={0,y,200},d={0,-1800,200};
        s->face(s->context,a,b,c,wall);
        s->face(s->context,c,d,a,wall);
    }
}
/* Model a streamed-in obstacle. A nearby click on the far side of the
   opening can only get halfway there until the next part loads. */
static int testLocal(const float *feet,const float *eye,const float *ray,EdgeClick edge) {
    assert(!eye && !ray && !edge.steps && longRoutes && usePaths && guidingWalkway);
    if (missing==2) return 0;
    route.way[0]=route.goal;
    if (missing==1) {
        NavPoint p={feet[0],feet[1],feet[2]};
        route.way[0]=offsetPoint(p,minusPoint(route.goal,p),.5f);
    }
    route.used=1;
    return 1;
}
#define visitRegistry testTerrain
#define planRoute testLocal
#include "recursos/plus/guide_path.h"
#undef planRoute
#undef visitRegistry

int main(void) {
    NavPoint start={-240,0,-12},booths[]={{240,0,12},{-1440,0,-72}};
    int chosen=-1;
    assert(!guidePlan(start,booths,2,&chosen)); /* outside the forest */
    FLAG(242)=1;
    assert(!guidePlan(start,booths,0,&chosen));
    assert(!guidePlan((NavPoint){0,NAN,0},booths,2,&chosen));
    assert(guidePlan(start,booths,2,&chosen) && !chosen);
    fence=1;
    assert(guidePlan(start,booths,2,&chosen) && chosen==1);
    /* Without the second booth, the guide must take the detour. */
    assert(guidePlan(start,booths,1,&chosen) && !chosen);
    int north=0;
    for (int i=0;i<guideTrail.length;i++) {
        NavPoint p=guideTrail.points[i];
        if (p.y>1200) north=1;
        assert(fabsf(p.x/20-p.z)<.01f);
        assert(p.y>1200 || fabsf(p.x)>32);
    }
    assert(north);
    fence=2;
    assert(!guidePlan(start,booths,1,&chosen));
    assert(guideLeg(start)<0); /* no stale route after a failed request */
    assert(guidePlan(start,booths,2,&chosen) && chosen==1);
    assert(!guideLeg(booths[1]));
    /* A reachable goal several times beyond the click grid. Shorter
       intermediate legs advance monotonically and keep the final point. */
    FLAG(242)=2;
    fence=0;
    start=(NavPoint){-5904,0,-295.2f};
    NavPoint far={5904,0,295.2f};
    assert(guidePlan(start,&far,1,&chosen));
    int stops=0;
    missing=1;
    while (guideLeg(start)>0) {
        assert(route.way[0].x>start.x);
        assert(!usePaths && !longRoutes && !doorways && !guidingWalkway);
        start=route.way[0];
        missing=0;
        assert(++stops<20);
    }
    assert(stops>5 && !guideLeg(start) && routeLength(start,far)<1);
    assert(guidePlan(start,booths,2,&chosen));
    missing=2;
    assert(guideLeg(start)==-1 && !guidingWalkway);
    /* Both the fine and broad routes must choose the boards over the
       overlapping slope. The normal click planner retains its old rule. */
    assert(navFloor(-13950,-1520,1344,1125,900,1));
    assert(!navFloor(-13950,-1520,1125,1344,900,1));
    assert(!navFloor(-13950,-1520,1344,1125,900,0));
    assert(navFloor(21120,-17616,397,108,100,1));
    assert(!navFloor(21120,-17616,397,108,100,0));
    assert(!navFloor(1000,0,1344,1125,900,1));
    /* At the high priest's steps the grass under the stairs is closer
       to the starting height than the walkable slope or the landing. */
    route.zone=6;
    assert(navFloor(-1524,3876,149,18,36,0));
    assert(!navFloor(-1524,3876,18,149,36,0));
    assert(navFloor(-1874,3876,214,34,36,0));
    assert(!navFloor(-1874,3876,34,214,36,0));
    assert(!navFloor(-1524,4600,149,18,36,0));
    route.zone=5;
    assert(!navFloor(-1524,3876,149,18,36,0));
    assert(!corridorShot("UpperLand"));
    assert(planRoute(NULL,NULL,NULL,corridorClick(NULL,0,0,0,0))==-1);
    return 0;
}
