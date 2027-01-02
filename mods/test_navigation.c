/* Exercise door selection and path clearance without the game process. */
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
static BYTE *juego;
static DWORD ahora;
#define CAMPO(t,k) (*(t*)(juego+(k)))
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#include "recursos/plus/pathfinding.h"
#define stricmp strcasecmp
static BYTE quest[2000];
static int hintBit(int n) {return quest[n];}
#include "recursos/plus/chakara_target.h"

/* A moving triangle inside a deliberately oversized world bound. */
typedef struct {
    BYTE mesh[0xd0];
    float world[32];
    BYTE *node,*entry[2];
} SightFixture;
static void sightFixture(SightFixture *f,const char *name,float x,float y) {
    static float vertices[]={-7,0,-9, 7,0,-9, 0,0,9};
    static WORD indices[]={0,1,2};
    memset(f,0,sizeof *f);
    f->node=f->mesh;
    f->entry[0]=(BYTE*)&f->node;
    *(DWORD*)f->mesh=0x5bbbe4;
    *(const char**)(f->mesh+8)=name;
    *(float**)(f->mesh+0x10)=f->world;
    *(WORD*)(f->mesh+0x80)=*(WORD*)(f->mesh+0xb4)=3;
    *(float**)(f->mesh+0x84)=vertices;
    *(WORD**)(f->mesh+0xb8)=indices;
    f->world[2]=f->world[16]=x;
    f->world[3]=f->world[17]=y;
    f->world[5]=f->world[9]=f->world[13]=f->world[14]=1;
    f->world[19]=36;
}
static void chakaraSightTests(void) {
    float eye[]={0,0,0,0,1,0};
    SightFixture a,b,wall;
    sightFixture(&a,"PEACH1",0,88);
    assert(chakaraTarget(eye,300,a.entry,NULL));
    a.mesh[0x2c]=1;
    assert(!chakaraTarget(eye,300,a.entry,NULL));
    a.mesh[0x2c]=0;
    a.entry[0]=NULL;
    assert(!chakaraTarget(eye,300,a.entry,NULL));
    sightFixture(&a,"Z3SHOOTDUCK07",25,360);
    sightFixture(&b,"Z3SHOOTDUCK02",0,360);
    a.entry[1]=(BYTE*)b.entry;
    assert(!chakaraTarget(eye,300,a.entry,NULL));
    assert(chakaraTarget(eye,400,a.entry,NULL));
    b.world[2]=b.world[16]=-25;
    assert(!chakaraTarget(eye,400,a.entry,NULL)); /* gap between two ducks */
    b.world[2]=b.world[16]=0;
    BYTE *walls[]={b.mesh,NULL}; /* ducks can also be marked as walls */
    assert(chakaraTarget(eye,400,a.entry,walls));
    sightFixture(&wall,"Wave",0,340);
    walls[0]=wall.mesh;
    assert(!chakaraTarget(eye,400,a.entry,walls));
    wall.mesh[0x2c]=1;
    assert(chakaraTarget(eye,400,a.entry,walls));
    sightFixture(&a,"Z6_BEE_HIVE",0,320);
    assert(!chakaraTarget(eye,350,a.entry,NULL));
    quest[1301]=1;
    assert(chakaraTarget(eye,350,a.entry,NULL));
    quest[1302]=1;
    assert(!chakaraTarget(eye,350,a.entry,NULL));
    sightFixture(&a,"PSA_HAM_Bip01",0,200);
    assert(!chakaraTarget(eye,0,a.entry,NULL)); /* default reach 150 */
    assert(chakaraTarget(eye,300,a.entry,NULL));
    quest[1360]=1;
    assert(!chakaraTarget(eye,300,a.entry,NULL));
    sightFixture(&a,"YoYo_hhboyballbod11",0,90);
    assert(chakaraTarget(eye,0,a.entry,NULL));
    quest[778]=1;
    assert(!chakaraTarget(eye,0,a.entry,NULL));
    /* A group with a skinned child must follow the animated triangle,
       even when its bind pose remains under the sight. */
    sightFixture(&a,"TestGroup",0,200);
    sightFixture(&b,"Skin",0,200);
    *(DWORD*)a.mesh=0x5bd13c;
    *(BYTE***)(a.mesh+0x84)=&b.node;
    *(unsigned*)(a.mesh+0x8c)=1;
    *(DWORD*)b.mesh=0x5bd5d4;
    *(BYTE**)(b.mesh+0xc0)=b.node;
    float animated[]={-7,200,-9, 7,200,-9, 0,200,9};
    *(float**)(b.world+27)=animated;
    assert(chakaraTarget(eye,300,a.entry,NULL));
    for (int i=0;i<9;i+=3) animated[i]+=25;
    assert(!chakaraTarget(eye,300,a.entry,NULL));
}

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
static void eyeDoorAfterRebirth(void) {
    /* Slot 5 after walking halfway down the hall. The same top-centre
       click now hits the ceiling behind Simon, above the open door. */
    memset(nav,0,sizeof *nav);
    routeGrid(nav->start,nav->start);
    for (int i=0;i<grid.w*grid.h;i++) nav->cell[i].clearance=1.e7f;
    cameraGate.eyeValid=1;
    cameraGate.eye=(NavPoint){510,0,175};
    const float camera[]={-738,0,325},ray[]={1.094f,-.01f,.117f};
    beginPicking(&nav->pick,camera,ray);
    NavPoint a={190,-50,237},b={190,50,237},c={190,-50,350};
    checkLintel(a,b,c);
    assert(nav->count==1);
    for (int y=-50;y<=50;y+=100)
        rasterTriangle((NavPoint){174,y,0},(NavPoint){206,y,0},(NavPoint){190,y,280},WALL_MESH);
    NavHit *roof=nav->pick.hit+WALL_MESH;
    *roof=(NavHit){.t=208,.point={-510,-2,349},.bottom=349};
    NavTarget t={0};
    assert(pickPassage(&t) && t.goal.x>510 && t.goal.y==0);
    /* Further back, the ray slopes down onto a beam protruding 63 units
       in front of the lintel. It still points above that same opening. */
    const float down[]={1.12f,-.01f,-.048f};
    beginPicking(&nav->pick,camera,down);
    nav->count=0;
    checkLintel(a,b,c);
    assert(nav->count==1);
    pickFace(&nav->pick,(NavPoint){127,-80,267},(NavPoint){127,0,350},
             (NavPoint){127,80,267},WALL_MESH);
    assert(roof->t && roof->bottom==267 && roof->point.x>nav->start.x);
    assert(pickPassage(&t) && t.goal.x>510 && t.goal.y==0);
    /* A wall extending down in front of Simon, a closed door, a side
       click or a different room must never qualify for this correction. */
    NavHit beam=*roof;
    pickFace(&nav->pick,(NavPoint){80,-80,0},(NavPoint){80,0,350},
             (NavPoint){80,80,0},WALL_MESH);
    assert(roof->t<beam.t && roof->point.z>237 && !roof->bottom);
    assert(!pickPassage(&t));
    *roof=beam;
    nav->cell[cellAt((NavPoint){190,0,0})].clearance=0;
    assert(!pickPassage(&t));
    nav->count=0;
    nav->pick.ray.y=.2f;
    checkLintel(a,b,c);
    assert(!nav->count);
    nav->pick.ray.y=0;
    nav->start.y=300;
    checkLintel(a,b,c);
    assert(!nav->count);
    nav->start.y=0;
    cameraGate.eyeValid=0;
    checkLintel(a,b,c);
    assert(!nav->count);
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
static void curvedRoute(void) {
    /* A left turn around an obstacle. The full corner can be rounded,
       but aiming directly at the exit cuts through the wall. */
    memset(nav,0,sizeof *nav);
    routeGrid(nav->start,nav->start);
    for (int k=0;k<grid.w*grid.h;k++) {
        NavPoint p=navPoint(k);
        nav->cell[k].clearance=p.x>=30 && p.y<=90?0:1.e7f;
    }
    route.way[0]=(NavPoint){0,120,0};
    NavPoint end={170,120,0};
    route.way[1]=end;
    route.target=(NavTarget){.face=1,.focus={220,140,0}};
    route.used=2;
    route.index=0;
    roundRoute();
    assert(route.curved && route.used>3);
    assert(routeLength(route.way[route.used-1],end)==0);
    assert(route.target.face && route.target.focus.x==220);
    assert(!clearChord(nav->start,end));
    int diagonal=0;
    for (int j=0;j<route.used;j++) {
        NavPoint a=j?route.way[j-1]:nav->start,b=route.way[j];
        assert(clearChord(a,b));
        if (b.x>a.x+.5f && b.y>a.y+.5f) diagonal++;
    }
    assert(diagonal>=3);
    assert(!passedBend(nav->start));
    NavPoint passed=route.way[1];
    assert(passedBend(passed));
    NavPoint aim=routeAim(passed,routeLength(passed,route.way[0]),1);
    assert(clearChord(passed,aim) && aim.y>passed.y);
    route.index=route.used-1;
    assert(!passedBend(end));
    /* Turn rates are in real time. At an obstructed corner the old
       heading would leave the valid floor, so take the new one now. */
    float step=bendSteer(nav->start,0,1,-1.2f,16,0,0);
    assert(step<-.16f && step>-.17f);
    assert(fabsf(bendSteer(nav->start,0,1,-1.2f,32,0,0)-2*step)<.001f);
    assert(bendSteer((NavPoint){20,0,0},1,0,1.3f,32,0,0)==1.3f);
    assert(bendSteer((NavPoint){20,0,0},1,0,1.3f,32,1,1)==1.3f);

    /* The only valid floor is one grid cell wide. A long preview may
       not jump the gap even if both endpoints are on walkable cells. */
    for (int k=0;k<grid.w*grid.h;k++) {
        NavPoint p=navPoint(k);
        nav->cell[k].z=p.x==0 || p.y==120?0:INFINITY;
        nav->cell[k].clearance=1.e7f;
    }
    assert(!clearChord((NavPoint){0,100,0},(NavPoint){20,120,0}));
    assert(!clearChord(nav->start,(NavPoint){NAN,0,0}));
    assert(!clearChord(nav->start,(NavPoint){-10000,0,0}));
    route.way[0]=(NavPoint){0,120,0};route.way[1]=end;
    route.used=2;route.index=0;
    aim=routeAim((NavPoint){0,100,0},20,2);
    assert(aim.x==0 && aim.y==120);
    nav->cell[cellAt((NavPoint){0,110,0})].z=28;
    assert(!clearChord(nav->start,route.way[0]));
}
/* A freestanding actor stands inside a wide collision boundary. The
   scripted interaction point is above the floor, beyond that boundary. */
static int actorGoal(float barrier,float range,int object,int side) {
    memset(nav,0,sizeof *nav);
    nav->goal=(NavPoint){560,0,0};
    routeGrid(nav->start,nav->goal);
    route.target=(NavTarget){.face=1,.object=object,.range=range,
        .base={580,0,160},.focus={600,0,200},.normal={side,0,0}};
    for (int k=0;k<grid.w*grid.h;k++) {
        NavPoint p=navPoint(k);
        nav->cell[k].clearance=p.x==barrier?0:1.e7f;
        if (p.y < -100 || p.y>100) nav->cell[k].z=INFINITY;
    }
    return navSearch(cellAt(nav->goal));
}
static void largeActor(void) {
    int k=actorGoal(220,550,1,-1);
    assert(k>=0 && route.rangeGoal && lineOfSight(grid.origin,k));
    NavPoint p=navPoint(k);
    assert(p.x>50 && p.x<150 && !p.y);
    assert(actorGoal(220,650,1,-1)==grid.origin); /* turn in place */
    assert(actorGoal(220,350,1,-1)<0 && !route.rangeGoal); /* blocked and out of range */
    assert(actorGoal(220,550,0,-1)<0); /* a wall has no interaction */
    assert(actorGoal(220,550,1,1)<0); /* wrong side of a face */
    k=actorGoal(700,550,1,-1);
    assert(k==cellAt(nav->goal) && !route.rangeGoal); /* prefer the normal approach */
}
/* The temple cameras look along either leg of a sloping corridor. The
   same physical distance from a screen edge should give the same result
   at 720p, 1080p and ultrawide resolutions. */
static void screenEdges(void) {
    const float view[12]={[4]=-.94f,[5]=-.34f,[9]=-1};
    const float reverse[12]={[3]=1,[10]=-1};
    const float diagonal[12]={[3]=.7f,[4]=.7f};
    assert(corridorShot("Z1C1CAM7") && corridorShot("Z1C1CAM8") && corridorShot("NewCamera1"));
    assert(!corridorShot(NULL) && !corridorShot("Z1R1CAM1") && !corridorShot("Z1C2CAM1S"));
    assert(!corridorShot("Z1C1CAM7Intro") && !corridorShot("Z1C1CAM"));
    assert(!corridorClick(view,640,360,1280,720).steps);
    assert(!corridorClick(view,640,720,1280,720).steps);
    assert(!corridorClick(diagonal,640,719,1280,720).steps);
    EdgeClick low=corridorClick(view,640,679,1280,720);
    assert(low.steps>0 && low.toward && low.axis.y==1 && !low.axis.x);
    assert(corridorClick(view,960,1019,1920,1080).steps==low.steps);
    assert(corridorClick(view,1720,1359,3440,1440).steps==low.steps);
    int last=0;
    for (int y=360;y<720;y++) {
        int n=corridorClick(view,640,y,1280,720).steps;
        assert(n>=last && n<=low.steps);
        last=n;
    }
    assert(corridorClick(view,0,500,1280,720).axis.x==1);
    assert(corridorClick(view,3430,500,3440,1440).axis.x==-1);
    assert(corridorClick(reverse,620,718,1280,720).axis.x==-1);
    assert(corridorClick(reverse,620,1,1280,720).axis.x==1);
}
static void templeExits(void) {
    /* Slot 22. Leave the life pad toward the camera or by the right wall.
       Keep the pad, the far wall and right-hand HUD outside the assist. */
    assert(!strcmp(corridorExit("Z1C1CAM9",640,685,1280,720),"Z1C1TRIG7A"));
    assert(!strcmp(corridorExit("Z1C1CAM9",3300,750,3440,1440),"Z1C1TRIG7A"));
    assert(!corridorExit("Z1C1CAM9",640,575,1280,720));
    assert(!corridorExit("Z1C1CAM9",1220,30,1280,720));
    assert(!corridorExit("Z1C1CAM8",640,685,1280,720));
    /* Slot 24. Only the foreground of the downhill shot extends through
       the cut. Neither clicking back up the slope nor the chase does. */
    assert(!strcmp(corridorExit("Z1C2CAM4",960,899,1920,1080),"Z1C2TRIG1A"));
    assert(!corridorExit("Z1C2CAM4",640,475,1280,720));
    assert(!corridorExit("Z1C2CAM1S",640,685,1280,720));
    assert(!corridorExit("Z1C2CAM4",640,720,1280,720));
    assert(!corridorExit(NULL,0,0,1280,720));
    /* Z1ALCOVECAM after the boulder. The first ray hit the opposite
       wall across the lava and returned no route. Every part of the
       opening should land past the cut but short of the lava. */
    const float eye[]={2263.3f,-381,-1937};
    NavPoint p;
    assert(alcoveClick(&p,eye,(float[]){-1.0133f,-.0035f,.1187f}));
    for (int y=-120;y<=120;y+=40) for (int z=5;z<=305;z+=50) {
        assert(alcoveClick(&p,eye,(float[]){-588,y+1,z-118}));
        assert(p.x>1400 && p.x<1600 && fabsf(p.y+380)<20);
    }
    /* Keep the foreground floor, lintel and walls selectable. */
    assert(!alcoveClick(&p,eye,(float[]){-588,0,-140}));
    assert(!alcoveClick(&p,eye,(float[]){-588,0,210}));
    assert(!alcoveClick(&p,eye,(float[]){-588,-140,0}));
    assert(!alcoveClick(&p,eye,(float[]){-588,140,0}));
    assert(!alcoveClick(&p,eye,(float[]){0,1,0}));
    assert(!alcoveClick(&p,eye,(float[]){1,0,0}));
}
static void faithPath(void) {
    /* Off-centre clicks on each run of the invisible walkway, from a
       point 700 units above the floor as in the overhead tracking shot. */
    NavPoint p;
    const float eye[]={1000,-300,-1394.63f};
    const float samples[][4]={
        {-310,-115,690,-530},{-88,-115,850,-415},{-20,115,980,-300},
        {15,220,1100,-80},{260,285,1260,60},
        {424,180,1424,-120},{-520,-300,480,-600}
    };
    /* Reach both landings even when an invisible boundary hides them,
       leaving the actual doors and distant scenery to ordinary picking. */
    for (unsigned i=0;i<sizeof samples/sizeof *samples;i++) {
        const float *s=samples[i];
        assert(faithClick(&p,eye,(float[]){s[0],s[1],-700}));
        assert(hypotf(p.x-s[2],p.y-s[3])<.01f);
    }
    assert(!faithClick(&p,eye,(float[]){-710,-85,-700}));
    assert(!faithClick(&p,eye,(float[]){-215,560,-700}));
    assert(!faithClick(&p,eye,(float[]){0,0,1}));
}
static void rampFrom(int exits,NavPoint start) {
    nav->start=start;
    routeGrid(nav->start,nav->start);
    nav->pick.eye=(NavPoint){0,540,350};
    /* Bit 0 opens the right arm, bit 1 the left and bit 2 straight on. */
    for (int k=0;k<grid.w*grid.h;k++) {
        NavPoint p=navPoint(k);
        int hall=fabsf(p.x)<=90 && (p.y<=640 || (exits&4));
        int arm=fabsf(p.y-540)<=80 && (exits&(p.x>0?1:2));
        float z=navMin(420,p.y)*.25f+navMax(0,p.x-150)*.25f;
        nav->cell[k]=(NavCell){.z=z,.clearance=hall||arm?90*90:0};
    }
}
static void slopes(void) {
    EdgeClick up={{0,1,0},34,1};
    NavTarget click={.goal={0,220,55}},t;
    rampFrom(4,(NavPoint){0});
    t=click;extendCorridor(&t,up);
    assert(!t.corner && t.goal.x==0 && t.goal.y==560 && t.goal.z==105);
    assert(lineOfSight(grid.origin,cellAt(t.goal)));
    t=click;t.object=1;extendCorridor(&t,up);
    assert(t.goal.y==220);
    t=click;t.face=1;extendCorridor(&t,up);
    assert(t.goal.y==220);
    t=click;t.goal.z+=80;extendCorridor(&t,up);
    assert(t.goal.y==220); /* another storey */
    t=click;extendCorridor(&t,(EdgeClick){0});
    assert(t.goal.y==220);
    /* A click next to a post can leave slightly less than a body's
       clearance. One step to the side is enough, if the floor continues. */
    int post=cellAt(click.goal);
    nav->cell[post].clearance=29*29;
    nav->cell[post+1].clearance=19*19;
    t=click;extendCorridor(&t,up);
    assert(t.goal.x==-10 && t.goal.y==560);
    nav->cell[post-1].clearance=19*19;
    t=click;extendCorridor(&t,up);
    assert(!t.goal.x && t.goal.y==220);
    nav->cell[post-1].clearance=50*50;
    nav->cell[post].z=INFINITY;
    t=click;extendCorridor(&t,up);
    assert(!t.goal.x && t.goal.y==220);
    /* A click well behind Simon still means to turn back. */
    rampFrom(4,(NavPoint){0,340,85});
    t=click;extendCorridor(&t,up);
    assert(t.goal.y==220);
    /* Closed door, missing floor and steep drop block the same route. */
    for (int obstacle=0;obstacle<3;obstacle++) {
        rampFrom(4,(NavPoint){0});
        for (int x=-90;x<=90;x+=10) {
            NavCell *cell=&nav->cell[cellAt((NavPoint){x,340,0})];
            if (obstacle==0) cell->clearance=0;
            else cell->z=obstacle==1?INFINITY:-40;
        }
        t=click;extendCorridor(&t,up);
        assert(t.goal.y>220 && t.goal.y<340);
    }
    for (int exits=0;exits<=7;exits++) {
        rampFrom(exits,(NavPoint){0});
        t=click;extendCorridor(&t,up);
        if (exits==1 || exits==2) {
            assert(t.corner && t.goal.x==(exits==1?310:-310) && t.goal.y==540);
        } else assert(!t.corner && !t.goal.x); /* never choose a branch at a junction */
    }
    /* Descend the other arm from the opposite direction. A floor click
       very near the player still needs to get past the overhead camera. */
    rampFrom(1,(NavPoint){210,540,120});
    t=(NavTarget){.goal={220,540,122.5f}};
    extendCorridor(&t,(EdgeClick){{-1,0,0},34,1});
    assert(t.corner && !t.goal.x && t.goal.y==230 && t.goal.z==57.5f);
}
int main(void) {
    chakaraSightTests();
    assert(planRoute(NULL,NULL,NULL,(EdgeClick){0})==-1); /* mod 023 disabled */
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
    /* Slot 25. The camera, but no longer Simon, is behind the lintel.
       Respect the floor hit down the hall instead of crossing back. */
    cameraGate.trailing=1;
    t=(NavTarget){.goal={0,700,0}};
    assert(!pickPassage(&t) && t.goal.y==700);
    doorway(-160,200,2);
    assert(pickPassage(&t) && t.goal.y>60);
    cameraGate.trailing=0;
    doorway(160,200,2);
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
    eyeDoorAfterRebirth();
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
    curvedRoute();
    largeActor();
    screenEdges();
    templeExits();
    faithPath();
    slopes();
    free(nav);
    return 0;
}
