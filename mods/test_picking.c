/* Exercise the exact picking code used by the Windows adapter on any host. */
#include <assert.h>
#include <stddef.h>
#include "recursos/plus/picking.h"
#include "recursos/plus/object_pick.h"
#include "recursos/plus/projection.h"
#include "recursos/plus/view_axes.h"

static NavPicker camera(float vertical) {
    NavPicker p;
    const float eye[]={0,0,100},ray[]={0,1,vertical};
    beginPicking(&p,eye,ray);
    return p;
}
static void panel(NavPicker *p,float y,int kind,int back) {
    NavPoint a={-100,y,-100},b={100,y,-100},c={0,y,350};
    pickFace(p,a,back?c:b,back?b:c,kind);
}
static void floorFace(NavPicker *p) {
    pickFace(p,(NavPoint){-100,0,0},(NavPoint){100,0,0},(NavPoint){0,600,0},FLOOR_MESH);
}
static int closeTo(float a,float b) {return fabsf(a-b)<.0001f;}
static void portrait(void) {
    const int sizes[][2]={{1280,720},{2560,1080},{3440,1440}};
    const float start[]={397.4953f,143.168f,3482.5552f};
    const float partway[]={406.6362f,163.803f,3493.866f};
    const float finish[]={-49.8443f,62.8785f,3363.246f};
    float fr[]={-.5508f,.55f,.4108f,-.41f,10,5000};
    assert(!portraitLens(fr,start,1024,768) && fr[1]==.55f);
    for (unsigned i=0;i<sizeof sizes/sizeof *sizes;i++) {
        int w=sizes[i][0],h=sizes[i][1];
        fitCamera(fr,w,h);
        float normal=fr[1]-fr[0];
        assert(portraitLens(fr,start,w,h));
        assert(closeTo(fr[1]-fr[0],.94f));
        assert(closeTo((fr[1]-fr[0])/(fr[2]-fr[3]),(float)w/h));
        assert(!fitCamera(fr,w,h) && !portraitLens(fr,start,w,h));
        assert(portraitLens(fr,partway,w,h));
        assert(fr[1]-fr[0]>.94f && fr[1]-fr[0]<normal);
        assert(portraitLens(fr,finish,w,h));
        assert(closeTo(fr[1]-fr[0],normal) && fr[2]==.4108f && fr[3]==-.41f);
        assert(fr[4]==10 && fr[5]==5000);
    }
}
static void eyeRoom(void) {
    /* The same pixel of the doorway after two deaths, one with an
       upright camera node and one after standing up from CrawlCam. */
    const float spawn[]={-2378.83f,2000.02f,-2369.58f};
    const float normal[]={-.67621f,.00105f,.73671f};
    const float up[]={.73671f,-.00115f,.67621f},right[]={-.00156f,-1,0};
    float frame[12],ray[3];
    for (int zoom=1;zoom<=2;zoom++) {
        assert(renderedBasis(frame,spawn,normal,up,right));
        float lens[]={-1.5765f*zoom,1.5765f*zoom,.65992f*zoom,-.65992f*zoom};
        screenRay(ray,frame,lens,zoom,1730.f/3440,118.f/1440);
        float d=(-2695-frame[2])/ray[2];
        assert(fabsf(frame[0]+d*ray[0]+1410)<5 && fabsf(frame[1]+d*ray[1]-1990)<2);
    }
    /* A click in front of the far column should land on the floor,
       not on a side wall some 400 units to the west. */
    const float eye[]={-302,1999,-2493},n[]={.17677f,.98179f,.0695f};
    const float u[]={-.01232f,-.06841f,.99758f},r[]={-.98418f,.1772f,0};
    assert(renderedBasis(frame,eye,n,u,r));
    screenRay(ray,frame,(float[]){-2.692f,2.687f,1.127f,-1.125f},2,1440.f/3440,1260.f/1440);
    float d=(-2695-frame[2])/ray[2];
    assert(fabsf(frame[0]+d*ray[0]+282)<5 && fabsf(frame[1]+d*ray[1]-1590)<6);
}
int main(void) {
    eyeRoom();
    portrait();
    /* The menu camera has zoom 1, but a reloaded GlidingCam has zoom 2.
       Unproject the same off-centre click through each view. */
    const float view[12]={[4]=1,[8]=1,[9]=1},lens[]={-2,2,1,-1};
    float dir[3];
    screenRay(dir,view,lens,2,.75f,.625f);
    assert(closeTo(dir[0],.5f) && closeTo(dir[1],1) && closeTo(dir[2],-.125f));
    screenRay(dir,view,lens,1,.75f,.625f);
    assert(closeTo(dir[0],1) && closeTo(dir[1],1) && closeTo(dir[2],-.25f));
    assert(pickScale(0)==1 && pickScale(NAN)==1);
    float fr[]={-.73440f,.73333f,.41080f,-.41f,10,1700};
    float center=fr[0]/(fr[0]-fr[1]);
    for (int i=0;i<50;i++) {
        assert(fitCamera(fr,3440,1440));
        assert(closeTo((fr[1]-fr[0])/(fr[2]-fr[3]),3440.f/1440));
        assert(closeTo(fr[0]/(fr[0]-fr[1]),center));
        float first=fr[0];
        assert(!fitCamera(fr,3440,1440));
        assert(fr[0]==first && fr[2]==.41080f && fr[4]==10 && fr[5]==1700);
        fitCamera(fr,1024,768);
        assert(closeTo((fr[1]-fr[0])/(fr[2]-fr[3]),4.f/3));
        fitCamera(fr,1920,1080);
        assert(closeTo((fr[1]-fr[0])/(fr[2]-fr[3]),16.f/9));
    }
    NavPoint player={0};
    NavTarget t;
    NavPicker p=camera(-.5f);
    assert(!pickTarget(&p,player,&t));
    floorFace(&p);
    panel(&p,40,WALL_MESH,1); /* Culled back between fixed camera and room. */
    panel(&p,300,ACTION_MESH,0);
    assert(pickTarget(&p,player,&t) && !t.face && closeTo(t.goal.y,200));
    panel(&p,100,WALL_MESH,0);
    panel(&p,110,ACTION_MESH,0); /* Lever in another room is occluded. */
    assert(pickTarget(&p,player,&t) && t.face && !t.object);
    assert(closeTo(t.goal.y,56) && closeTo(t.goal.z,0) && closeTo(t.focus.y,100));
    p.focus=(NavPoint){4,101,47};
    p.range=120;
    panel(&p,101,ACTION_MESH,1); /* Mounted slightly inside wall, two-sided. */
    assert(pickTarget(&p,player,&t) && t.object && t.face && t.range==120);
    assert(closeTo(t.focus.x,4) && closeTo(t.goal.y,43.4f));
    panel(&p,90,WALL_MESH,0);
    assert(pickTarget(&p,player,&t) && !t.object && closeTo(t.goal.y,46));
    p=camera(.25f); /* No infinite floor when pointing above the horizon. */
    floorFace(&p);
    assert(!pickTarget(&p,player,&t));
    panel(&p,100,WALL_MESH,0);
    assert(pickTarget(&p,player,&t) && t.face && closeTo(t.focus.z,125) && t.goal.z==0);
    p=camera(0);
    p.nearPlane=5;
    p.farPlane=100;
    panel(&p,2,WALL_MESH,0);
    panel(&p,120,WALL_MESH,0);
    assert(!pickTarget(&p,player,&t));
    panel(&p,65,ACTION_MESH,0);
    assert(pickTarget(&p,player,&t) && t.object && t.goal.y<65);
    p=camera(0);
    NavPicker ring[PICK_EXTRA];
    const float axes[]={0,0,100,0,1,0,0,0,1,1,0,0};
    nearbyRays(ring,&p,axes,1);
    assert(ring[0].ray.z>0 && ring[PICK_RING].ray.z>ring[0].ray.z);
    panel(&p,100,WALL_MESH,0);
    panel(ring,70,WALL_MESH,0);
    panel(ring,95,ACTION_MESH,0); /* Occluded in this sample. */
    panel(ring+1,120,ACTION_MESH,0); /* Behind central wall. */
    assert(pickVisible(&p,ring,player,&t) && t.face && !t.object);
    panel(ring+2,91,ACTION_MESH,0);
    assert(pickVisible(&p,ring,player,&t) && t.object && closeTo(t.base.y,91));
    int ray;
    assert(pickRay(&p,ring,player,&t,&ray) && ray==3);
    panel(&p,88,ACTION_MESH,0);
    assert(pickVisible(&p,ring,player,&t) && t.object && closeTo(t.base.y,88));
    assert(pickRay(&p,ring,player,&t,&ray) && ray==0);
    /* A large door can have its interaction point near one edge. */
    t.range=80;
    NavPoint focus={110,88,100};
    NavTarget goal=objectApproach(t,focus,player);
    assert(hypotf(goal.goal.x-focus.x,goal.goal.y-focus.y)<54);
    assert(goal.focus.x==focus.x && goal.goal.y<focus.y);
    assert(interactionSlot(0,0,0)==-1 && interactionSlot(0,0,1)==-1);
    assert(interactionSlot(1,0,0)==1 && interactionSlot(0,1,0)==2);
    assert(interactionSlot(1,0,1)==0 && interactionSlot(0,1,1)==1);
    p=camera(NAN);
    assert(!p.enabled);
    beginPicking(&p,NULL,NULL);
    assert(!p.enabled);
    return 0;
}
