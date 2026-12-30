/* Exercise door selection and path clearance without the game process. */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
static BYTE *juego;
static DWORD ahora;
#define CAMPO(t,k) (*(t*)(juego+(k)))
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#include "recursos/plus/pathfinding.h"

/* A doorway centred at (0,0). The fixed camera looks along +Y. */
static void doorway(float y,float height,int posts) {
    memset(nav,0,sizeof *nav);
    nav->start=(NavPoint){0,y,0};
    routeGrid(nav->start,nav->start);
    for (int i=0;i<grid.w*grid.h;i++) nav->cell[i].clearance=1.e7f;
    const float camera[]={0,-400,100},ray[]={0,1,0};
    beginPicking(&nav->pick,camera,ray);
    rasterTriangle((NavPoint){-60,0,height},(NavPoint){60,0,height},
                   (NavPoint){-60,0,height+100},WALL_MESH);
    for (int j=0;j<posts;j++) {
        float x=j?60:-60;
        rasterTriangle((NavPoint){x,-16,0},(NavPoint){x,16,0},
                       (NavPoint){x,0,height},WALL_MESH);
    }
}
static void descendingHall(void) {
    /* A long slope below the old fixed height range, as in save 3. */
    memset(nav,0,sizeof *nav);
    NavPoint a={-160,-100,22},b={160,-100,22},c={160,2500,-550},d={-160,2500,-550};
    NavPoint l={-160,2360,-540},r={160,2360,-540},top={0,2360,-205};
    const float eye[]={0,-300,180};
    longRoutes=1;
    for (int wall=0;wall<=1;wall++) {
        float ray[]={0,1,wall?-.20f:-.2656f};
        beginPicking(&nav->pick,eye,ray);
        routeGrid(nav->start,nav->start);
        nav->scan=1;
        rasterTriangle(a,b,c,FLOOR_MESH);
        rasterTriangle(a,c,d,FLOOR_MESH);
        rasterTriangle(l,r,top,WALL_MESH);
        assert(pickTarget(&nav->pick,nav->start,&route.target));
        nav->goal=route.target.goal;
        assert(route.target.face==wall && nav->goal.y>=2198 && nav->goal.y<=2320);
        nav->scan=nav->pick.enabled=0;
        routeGrid(nav->start,nav->goal);
        assert(grid.h>2*NAV_RADIUS+1 && grid.w==2*NAV_RADIUS+1);
        nav->length=0;
        for (int i=0;i<grid.w*grid.h;i++) nav->cell[i]=(NavCell){.z=INFINITY,.clearance=1.e7f};
        rasterTriangle(a,b,c,FLOOR_MESH);
        rasterTriangle(a,c,d,FLOOR_MESH);
        rasterTriangle(l,r,top,WALL_MESH);
        int k=cellAt(nav->goal);
        assert(k>=0 && lineOfSight(grid.origin,k));
        assert(navSearch(k)==k && nav->cell[k].z< -480);
    }
}
int main(void) {
    assert(planRoute(NULL,NULL,NULL)==-1); /* mod 023 disabled */
    nav=calloc(1,sizeof *nav);
    assert(nav);
    doorways=1;
    /* A diagonal triangle continuing from a post up to the ceiling
       should not seal the gap at Simon's height. */
    NavPoint a={-60,0,0},b={-60,0,380},c={60,0,380};
    assert(wallDistance(0,0,0,a,b,c)>16*16);
    assert(wallDistance(-60,0,0,c,b,a)==0);
    assert(isinf(wallDistance(0,0,-200,a,b,c)));
    assert(isinf(wallDistance(0,0,400,a,b,c)));
    NavTarget t={0};
    doorway(-160,200,2);
    assert(nav->count==1 && pickPassage(&t));
    assert(t.goal.y>60 && t.goal.x==0 && !t.face && !t.object);
    nav->goal=t.goal;
    int goal=cellAt(nav->goal);
    assert(navSearch(goal)==goal);
    doorway(160,200,2);
    assert(pickPassage(&t) && t.goal.y< -60);
    /* In the chamber the camera stays behind Simon while he crosses.
       Clicking again between the cuts must keep him going forward. */
    cameraGate.valid=1;
    cameraGate.a=(NavPoint){0,-118,100};
    cameraGate.b=(NavPoint){0,229,100};
    assert(pickPassage(&t) && t.goal.y>270);
    doorway(-480,200,2);
    assert(pickPassage(&t) && t.goal.y>270);
    nav->passages[0].through.y=-1;
    assert(pickPassage(&t) && t.goal.y< -165);
    nav->passages[0].through.y=1;
    nav->cell[cellAt((NavPoint){0,200,0})].clearance=0;
    assert(pickPassage(&t) && t.goal.y<200);
    cameraGate.a.x=100;
    assert(pickPassage(&t) && t.goal.y==120);
    cameraGate.valid=0;
    /* Chapter One's eye door has a single trigger, over 300 units
       beyond the lintel. Enforce it only from the approach side. */
    cameraGate.eyeValid=1;
    cameraGate.eye=(NavPoint){-1130,1997,-2519};
    Passage gate={.middle={-1453,1999,-2457},.through={1,0,0}};
    nav->start=(NavPoint){-1721,1997,-2694};
    assert(beyondCameraCut(gate,-2694)==350);
    gate.through.x=-1;
    assert(!beyondCameraCut(gate,-2694));
    gate.through.x=1;gate.middle.y+=100;
    assert(!beyondCameraCut(gate,-2694));
    cameraGate.eyeValid=0;
    doorway(-160,200,1);
    assert(!pickPassage(&t)); /* an unpaired post */
    doorway(-160,135,2);
    assert(!pickPassage(&t)); /* low shelf */
    doorway(-160,200,2);
    nav->pick.hit[WALL_MESH].t=300;
    assert(!pickPassage(&t)); /* wall in front */
    nav->pick.hit[WALL_MESH].t=0;
    nav->pick.hit[FLOOR_MESH].t=300;
    assert(!pickPassage(&t)); /* ground in front */
    nav->pick.hit[FLOOR_MESH].t=0;
    t.object=1;
    assert(!pickPassage(&t)); /* a visible interactive handle takes priority */
    t.object=0;
    nav->cell[cellAt((NavPoint){0,30,0})].z=INFINITY;
    assert(!pickPassage(&t)); /* no connected floor on the far side */
    doorway(-160,200,2);
    nav->cell[cellAt((NavPoint){0,0,0})].clearance=0;
    assert(!pickPassage(&t)); /* closed door */
    doorways=0;
    doorway(-160,200,2);
    assert(!nav->count && !pickPassage(&t));
    descendingHall();
    free(nav);
    return 0;
}
