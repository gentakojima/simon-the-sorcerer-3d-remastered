#include <assert.h>
#include <stddef.h>
#include "recursos/plus/camera_motion.h"
#include "recursos/plus/camera_peek.h"
#include "recursos/plus/analog.h"
#include "recursos/plus/view_axes.h"
static int closeTo(float x,float y) {return fabsf(x-y)<.0001f;}
static void analogStick(void) {
    assert(!analogEngaged(5600,5600,0) && analogEngaged(5700,5700,0));
    assert(!analogEngaged(7900,0,0) && analogEngaged(7900,0,1));
    assert(!analogEngaged(0,-6700,1) && analogEngaged(-32768,-32768,0));
    PlayerGait g={0};
    float previous=0;
    for (int r=8000;r<=32000;r+=100) {
        float speed=stickSpeed(&g,r,0,0);
        assert(speed>previous && g.running==(r>=20900));
        previous=speed;
    }
    assert(closeTo(previous,1.50f));
    assert(closeTo(stickPace(19400.f),.08f+1.02f*.5f*.825f));
    assert(closeTo(stickSpeed(&g,-32768,32767,0),previous));
    stickSpeed(&g,0,18400,0);
    assert(g.running);
    stickSpeed(&g,0,18200,0);
    assert(!g.running);
    stickSpeed(&g,20000,0,0);
    assert(!g.running);
    float full=stickSpeed(&g,32500,0,1);
    assert(!g.running && closeTo(gaitRate(GAIT_WALK,full,1),1));
    assert(closeTo(gaitRate(GAIT_WALK,.3f,0),.9f));
    assert(closeTo(gaitRate(GAIT_RUN,full,0),1.50f));
    assert(closeTo(gaitRate(GAIT_SPRINT,full,0),1.60f));
    assert(closeTo(gaitRate(GAIT_OTHER,full,0),1));
    /* Keyboard and D-pad top out at the same speed as full deflection.
       A mouse route eases off on its last approach. */
    for (int clip=GAIT_RUN;clip<=GAIT_SPRINT;clip++) {
        float rate=gaitRate(clip,full,0);
        assert(closeTo(digitalRate(clip,0,0,0),rate));
        assert(closeTo(digitalRate(clip,0,1,160),rate));
        assert(closeTo(digitalRate(clip,0,1,80),(rate+1.f)*.5f));
        assert(digitalRate(clip,0,1,20)==1);
        assert(digitalRate(clip,1,0,0)==1 && digitalRate(clip,1,1,800)==1);
    }
    assert(digitalRate(GAIT_WALK,0,0,0)==1 && digitalRate(GAIT_OTHER,0,1,500)==1);
    assert(gaitFrame(2480,160,4640,9600,3520)==11360);
    assert(gaitFrame(11360,9600,3520,160,4640)==2480);
    assert(gaitFrame(13120,9600,3520,160,4640)==160);
    assert(gaitFrame(5000,160,4640,9600,3520)<0);
    assert(gaitFrame(160,160,0,9600,3520)<0);
    /* A large single-precision game clock must still preserve the
       accumulated change in cadence, regardless of the frame limit. */
    const int fps[]={30,45,60,100,230,400};
    for (unsigned j=0;j<sizeof fps/sizeof *fps;j++) {
        g=(PlayerGait){0};
        const float base=18000000.f;
        float start=base-1000;
        for (int i=0;i<=fps[j];i++) {
            float now=base+(float)i*4800/fps[j];
            start=gaitStart(&g,now,start,GAIT_RUN,1.50f);
        }
        assert(fabsf(start-(base-3400))<=2);
        float old=start;
        assert(gaitStart(&g,base+4880,start,GAIT_WALK,.4f)==old);
        assert(gaitStart(&g,base+5880,start,GAIT_WALK,.4f)==old);
        assert(gaitStart(&g,base,start,GAIT_WALK,.4f)==old);
        assert(gaitStart(&g,base+80,start,GAIT_OTHER,.4f)==old);
    }
}
static void crouchControls(void) {
    float hall[12]={[9]=1},room[12]={[10]=1},x,y;
    int crawl,head;
    for (int device=MOVE_KEYS;device<=MOVE_DPAD;device++) {
        CameraMotion m={0};
        assert(!nativeDirections(&m,0,hall,&crawl,&head));
        assert(cameraVector(&m,hall,10,5,device,0,1,&x,&y) && closeTo(y,1));
        m.followPan=1;
        /* R3/Z changes posture before the camera switches. Stay in
           tank mode as long as either signal is still present. */
        assert(nativeDirections(&m,1,hall,&crawl,&head));
        assert(!m.device && !m.followPan);
        assert(nativeDirections(&m,1,&crawl,&crawl,&head));
        assert(nativeDirections(&m,1,NULL,NULL,NULL));
        assert(nativeDirections(&m,0,&crawl,&crawl,&head));
        /* Even a held input on the next step uses the standing view. */
        assert(!nativeDirections(&m,0,room,&crawl,&head));
        assert(cameraVector(&m,room,90,5,device,0,1,&x,&y));
        assert(closeTo(x,-1) && closeTo(y,0));
        assert(nativeDirections(&m,0,&head,&crawl,&head));
        assert(!m.device && !nativeDirections(&m,0,NULL,NULL,NULL));
    }
}

static void eyeDirection(void) {
    /* After standing behind the column, the camera node's last column
       points almost straight up. The actual screen right points west. */
    const float node[]={-302,1999,-2493, -.17677f,-.98179f,-.0695f,
                        .98417f,-.17725f,.00072f, -.01302f,-.06829f,.99758f};
    const float normal[]={.17677f,.98179f,.0695f};
    const float up[]={-.01232f,-.06841f,.99758f},right[]={-.98418f,.1772f,0};
    const float back[]={-.67621f,.00105f,.73671f};
    const float rise[]={.73671f,-.00115f,.67621f},across[]={-.00156f,-1,0};
    float basis[12],x,y;
    for (int device=MOVE_KEYS;device<=MOVE_DPAD;device++) {
        CameraMotion m={.followPan=1};
        assert(renderedBasis(basis,node,normal,up,right));
        assert(cameraVector(&m,basis,100,5,device,0,1,&x,&y));
        assert(x<-.17f && y<-.98f);
        /* Rebirth reuses GlidingCam. A held input must follow the
           corridor, even when the previous view was rolled. */
        assert(renderedBasis(basis,node,back,rise,across));
        assert(cameraVector(&m,basis,116,5,device,0,1,&x,&y));
        assert(x>.999f && fabsf(y)<.002f);
        assert(cameraVector(&m,basis,133,5,device,1,0,&x,&y));
        assert(fabsf(x)<.002f && y<-.999f);
    }
    assert(!renderedBasis(basis,node,normal,up,up));
    assert(!renderedBasis(basis,node,normal,up,(float[]){NAN,0,0}));
    assert(!renderedBasis(basis,node,normal,(float[]){0,0,0},right));
}

int main(void) {
    crouchControls();
    eyeDirection();
    analogStick();
    float front[12]={[4]=1,[8]=1,[9]=1},back[12]={[4]=-1,[8]=1,[9]=-1};
    float overhead[12]={[5]=-1,[6]=-1,[10]=1};
    float invalid[12]={0};
    CameraMotion motion={0};
    float x,y;
    assert(!cameraVector(&motion,NULL,0,5,MOVE_KEYS,0,1,&x,&y));
    assert(!cameraVector(&motion,invalid,0,5,MOVE_KEYS,0,1,&x,&y));
    assert(!cameraVector(&motion,front,0,5,MOVE_KEYS,NAN,0,&x,&y));
    for (int i=0;i<8;i++) {
        float u=cosf(i*.7853981634f),v=sinf(i*.7853981634f);
        assert(cameraVector(&motion,front,10,5,MOVE_KEYS,u,v,&x,&y));
        assert(closeTo(x,u) && closeTo(y,v));
        assert(cameraVector(&motion,back,20,5,MOVE_KEYS,u,v,&x,&y));
        assert(closeTo(x,u) && closeTo(y,v));
        assert(!cameraVector(&motion,back,30,5,MOVE_KEYS,0,0,&x,&y));
        assert(cameraVector(&motion,back,45,5,MOVE_KEYS,u,v,&x,&y));
        assert(closeTo(x,-u) && closeTo(y,-v));
    }
    assert(cameraVector(&motion,front,100,5,MOVE_STICK,0,30000,&x,&y));
    assert(sameGesture(&motion,MOVE_STICK,200,21000));
    assert(!sameGesture(&motion,MOVE_STICK,0,0));
    assert(!sameGesture(&motion,MOVE_STICK,21000,200));
    assert(!sameGesture(&motion,MOVE_DPAD,0,1));
    assert(cameraVector(&motion,back,135,5,MOVE_STICK,800,23000,&x,&y));
    assert(x>0 && y>.99f);
    assert(cameraVector(&motion,back,167,5,MOVE_STICK,21000,19000,&x,&y));
    assert(x<-.7f && y<-.65f);
    assert(cameraVector(&motion,overhead,185,5,MOVE_DPAD,0,1,&x,&y));
    assert(closeTo(x,-1) && closeTo(y,0));
    assert(cameraVector(&motion,front,202,9,MOVE_DPAD,0,1,&x,&y));
    assert(closeTo(x,0) && closeTo(y,1));
    assert(cameraVector(&motion,back,490,9,MOVE_DPAD,0,1,&x,&y));
    assert(closeTo(y,-1));
    /* A continuous pan on entering the eye room still moves for over a
       second after input resumes. The camera cut elsewhere stays latched. */
    motion.followPan=1;
    for (int i=0;i<20;i++) {
        float angle=i*.1f;
        float pan[12]={[9]=cosf(angle),[10]=sinf(angle)};
        assert(cameraVector(&motion,pan,510+16*i,5,MOVE_STICK,0,30000,&x,&y));
        assert(closeTo(x,-sinf(angle)) && closeTo(y,cosf(angle)));
    }
    motion.followPan=0;
    assert(cameraVector(&motion,front,840,5,MOVE_STICK,0,30000,&x,&y));
    assert(closeTo(x,-sinf(1.9f)) && closeTo(y,cosf(1.9f)));
    assert(!stickEngaged(12000,0,0) && stickEngaged(12000,0,1));
    assert(stickEngaged(11000,11000,0) && !stickEngaged(6100,5100,1));
    assert(stickEngaged(-32768,-32768,0));
    CameraPeek peek={0};
    float view[]={0,0,1, 1,0,0, 0,1,0};
    updatePeek(&peek,1,32767,0,50);
    assert(!rotateView(&peek,view));  /* stick held across a camera cut */
    updatePeek(&peek,1,6000,6000,60);
    assert(peek.ready && !rotateView(&peek,view));
    for (int i=1;i<=60;i++) updatePeek(&peek,1,32767,0,60+i*16);
    assert(rotateView(&peek,view));
    assert(closeTo(view[0],.17364818f) && closeTo(view[3],.98480775f));
    assert(view[1]==0 && view[4]==0 && view[7]==1);
    for (int i=1;i<=60;i++) updatePeek(&peek,1,-32768,32767,1020+i*16);
    assert(peek.x<0 && peek.y>0 && closeTo(hypotf(peek.x,peek.y),1));
    for (int i=1;i<=60;i++) updatePeek(&peek,1,0,0,1980+i*16);
    assert(!rotateView(&peek,view));
    updatePeek(&peek,1,17000,0,2960);
    assert(peek.x>0 && peek.x<.34f);
    updatePeek(&peek,0,32767,0,2976);
    assert(!rotateView(&peek,view) && !peek.ready);
    peek.y=1;
    assert(rotateView(&peek,view) && closeTo(view[6],.08715574f));
    for (int j=0;j<3;j++) for (int k=0;k<3;k++) {
        float dot=view[j]*view[k]+view[j+3]*view[k+3]+view[j+6]*view[k+6];
        assert(closeTo(dot,j==k));
    }
    return 0;
}
