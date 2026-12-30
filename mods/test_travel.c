/* Input and layout tests for the two travel maps and the sprint actions. */
#include <assert.h>
#include <stddef.h>
#include "recursos/plus/travel_layout.h"
#include "recursos/plus/sprint.h"
#ifndef _WIN32
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#endif
#include "recursos/plus/booth_timing.h"
static void boothTests(void) {
    assert(boothTask("Z2PHONEBOXSEQUENCEENTER")==BOOTH_DOOR);
    assert(boothTask("Z2PhoneBoxSequenceExit.txt")==BOOTH_EXIT);
    assert(boothTask("Z3ActionPhoneBox")==BOOTH_DOOR);
    assert(boothTask("Z3_ExitTelephoneBox")==BOOTH_DOOR);
    assert(boothTask("Z2CHEESYSIMONSPIN2")==BOOTH_SPIN);
    assert(!boothTask(NULL) && !boothTask("Z2EXAMINEPHONEBOX"));
    assert(!boothTask("Z2CULLPHONEGENERIC") && !boothTask("Z2CHEESYSIMONSPIN3"));
    BoothTiming b={0};
    float time=1,deadline=16000;
    short turn=1;
    boothTiming(&b,BOOTH_EXIT,1600,&time,&deadline,&turn);
    assert(time==.2f && turn==1 && deadline==4000);
    boothTiming(&b,BOOTH_SPIN,5000,&time,NULL,&turn);
    assert(turn==3);
    turn=4;
    boothTiming(&b,BOOTH_SPIN,6000,&time,NULL,&turn);
    assert(turn==4);
    turn=7;
    boothTiming(&b,BOOTH_SPIN,15400,&time,NULL,&turn);
    assert(turn==7);
    boothTiming(&b,BOOTH_SPIN,15601,&time,NULL,&turn);
    assert(turn==9);
    turn=10;
    boothTiming(&b,BOOTH_SPIN,16200,&time,NULL,&turn);
    assert(turn==10);
    boothTiming(&b,BOOTH_MAP,17100,&time,NULL,NULL);
    assert(time==1 && !b.fadeStart);
    boothTiming(&b,BOOTH_DOOR,18000,&time,NULL,NULL);
    assert(time==.2f);
    boothTiming(&b,BOOTH_OFF,18200,&time,NULL,NULL);
    assert(time==1);
    boothTiming(&b,BOOTH_DOOR,19000,&time,NULL,NULL);
    time=.6f;
    boothTiming(&b,BOOTH_OFF,19500,&time,NULL,NULL);
    assert(time==.6f);
}
int main(void) {
    boothTests();
    const int screens[][2]={{640,480},{800,600},{1024,768},{1280,720},{1920,1080},
                            {3440,1440},{3840,2160},{5120,1440},{1280,1024}};
    for (size_t s=0;s<sizeof screens/sizeof screens[0];s++) {
        int w=screens[s][0],h=screens[s][1];
        TravelLayout r=travelLayout(w,h);
        assert(r.left>=0 && r.left+r.width<=w && r.top>=0 && r.top+r.height<=r.topBar);
        assert(w-r.width-r.left==r.left || w-r.width-r.left==r.left+1);
        assert(r.width*3-4*r.height>=0 && r.width*3-4*r.height<4);
        assert(r.leftEnd>0 && r.rightEnd<=w && r.bottomBar<h);
        assert(r.rightEnd-r.leftEnd>r.button*4);
        TravelPoint p[]={{.u=.55f,.v=.58f,.kind=TR_OPEN},{.u=.53f,.v=.7f,.kind=TR_LANDMARK},
            {.u=.72f,.v=.7f,.kind=TR_HIDDEN},{.u=.74f,.v=.77f,.kind=TR_FLASH},
            {.u=.76f,.v=.34f,.kind=TR_CLOSED},{.u=.73f,.v=.33f,.kind=TR_OPEN}};
        for (int i=0;i<6;i++) travelPlace(&r,&p[i]);
        for (int i=0;i<6;i++) {
            int hit=travelHit(&r,p,6,p[i].x,p[i].y);
            assert(hit==(i==2?-1:i));
            assert(travelAllowed(p[i].kind)==(i==0 || i==3 || i==5));
        }
        assert(travelHit(&r,p,6,0,r.topBar)==-1);
        assert(travelHit(&r,p,6,p[0].x+r.hit,p[0].y)==0);
        assert(travelHit(&r,p,6,p[0].x+r.hit+1,p[0].y)==-1);
        assert(travelCycle(p,6,0,-1)==5 && travelCycle(p,6,1,1)==3);
        assert(travelCycle(p,6,3,-1)==1 && travelCycle(p,6,5,1)==0);
        assert(travelCycle(p,0,0,1)==-1);
        assert(!travelInMotion(p,6,-1,.4f,.55f));
        assert(!travelInMotion(p,6,0,p[0].u,p[0].v));
        assert(!travelInMotion(p,6,0,NAN,p[0].v));
        for (int i=1;i<=30;i++) {
            float t=i/30.f;
            assert(travelInMotion(p,6,0,p[0].u+t*(p[3].u-p[0].u),p[0].v+t*(p[3].v-p[0].v)));
        }
        assert(travelInMotion(p,6,0,p[3].u,p[3].v));
    }
    SprintInput state={0};
    sprintButton(&state,1,1,1,0);assert(!state.pad);
    sprintButton(&state,0,0,0,0);
    sprintButton(&state,1,0,0,0);assert(!state.pad);
    sprintButton(&state,0,1,1,0);
    sprintButton(&state,1,1,1,0);assert(state.pad && state.moving);
    sprintButton(&state,1,1,1,1);assert(state.pad && state.walk);
    sprintButton(&state,0,1,1,0);assert(state.pad && !state.walk);
    sprintButton(&state,1,1,0,0);assert(!state.pad);
    assert(!sprintStride(0,200) && !sprintStride(1,200));
    assert(sprintStride(2,200) && !sprintStride(2,45));
    assert(sprintGesture(&state,1,1,1,100)==0);
    assert(sprintGesture(&state,0,1,1,180)==1);
    assert(sprintGesture(&state,1,1,1,200)==0);
    assert(sprintGesture(&state,1,1,1,630)==-1);
    assert(sprintGesture(&state,0,1,1,790)==0);
    assert(sprintGesture(&state,1,0,1,850)==-1);
    assert(sprintGesture(&state,0,1,1,900)==0);
    assert(sprintGesture(&state,1,1,0,950)==1);
    assert(sprintGesture(&state,0,1,0,975)==0);
    assert(sprintGesture(&state,1,1,1,UINT32_MAX-40)==0);
    assert(sprintGesture(&state,0,1,1,25)==1);
    return 0;
}
