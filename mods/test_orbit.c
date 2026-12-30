/* Synthetic collision tests. No game files or controller required. */
#include <assert.h>
#include <stddef.h>
#include "recursos/plus/orbit.h"

static int near(float a,float b) {return fabsf(a-b)<.002f;}
static int clear(OrbitFan *fan) {(void)fan;return 1;}
static int invalid(OrbitFan *fan) {(void)fan;return 0;}
static int booth(OrbitFan *fan) {
    NavPoint a={-42,-26,0},b={52,-26,0},c={52,-26,225},d={-42,-26,225};
    orbitFace(fan,a,b,c,1);
    orbitFace(fan,d,c,a,1); /* opposite winding */
    return 1;
}
static void rotation(void) {
    const float forward[12]={[9]=1},back[12]={[9]=-1},broken[12]={[10]=NAN};
    Orbit view={0};
    orbitTurn(&view,broken,0,0,0);
    assert(!view.active);
    orbitTurn(&view,forward,0,0,0);
    assert(view.active && !view.yaw);
    /* A native 180 degree turn does not turn the player's view. */
    orbitTurn(&view,back,5000,5000,16);
    assert(!view.yaw && !view.pan);
    orbitTurn(&view,back,32767,0,32);
    assert(near(view.yaw,.016f*2.88f));
    float heading=view.yaw;
    orbitTurn(&view,back,0,0,2000);
    assert(view.yaw==heading && !view.pan);
    for (int i=0;i<30;i++) orbitTurn(&view,back,0,-32768,2000+40*i);
    assert(near(view.pitch,1.15f));
    for (int i=0;i<30;i++) orbitTurn(&view,back,0,32767,3400+40*i);
    assert(near(view.pitch,-.16f));
    const int fps[]={30,45,60,100,230,400};
    for (unsigned j=0;j<sizeof fps/sizeof *fps;j++) {
        view=(Orbit){0};
        for (int i=0;i<=fps[j];i++) orbitTurn(&view,forward,32767,0,1000*i/fps[j]);
        assert(near(view.yaw,2.88f));
        float pose[12];
        assert(orbitPlace(&view,(NavPoint){0},0,clear,pose));
        for (int k=0;k<3;k++) for (int n=0;n<3;n++) {
            float dot=0;
            for (int row=3;row<12;row+=3) dot+=pose[row+k]*pose[row+n];
            assert(near(dot,k==n));
        }
        assert(near(pose[5],cosf(view.yaw)) && near(pose[8],-sinf(view.yaw)));
    }
}
static void collision(void) {
    NavPoint start={0,0,106},back={0,-1,0},away={0,1,0};
    assert(near(armLength(NULL,booth,start,back,326),10));
    assert(near(armLength(NULL,booth,start,away,326),326));
    /* A sign registered only in Simon's collision list can sit above
       him. A dedicated camera barrier in the same place must still win. */
    OrbitFan sign={.sample={orbitSweep(start,back,326,16)},.extent=342};
    NavPoint a={-20,-45,72},b={20,-45,72},c={0,-45,140};
    orbitFace(&sign,a,b,c,ORBIT_BODY_WALL);
    assert(near(sign.sample[0].distance,326));
    orbitFace(&sign,a,b,c,1);
    assert(near(sign.sample[0].distance,29));
    /* With the eye above a low hedge, the player remains visible. */
    a=(NavPoint){-80,-50,0};b=(NavPoint){80,-50,0};c=(NavPoint){0,-50,130};
    OrbitFan hedge={.sample={orbitSweep(start,orbitDirection(0,.3f),326,16)},.extent=342};
    orbitFace(&hedge,a,b,c,ORBIT_BODY_WALL);
    assert(near(hedge.sample[0].distance,326));
    hedge.sample[0]=orbitSweep(start,back,326,16);
    orbitFace(&hedge,a,b,c,ORBIT_BODY_WALL);
    assert(near(hedge.sample[0].distance,34));
    /* The near plane would hit a corner that the centre line misses. */
    start.x=60;
    assert(near(armLength(NULL,booth,start,back,326),26-sqrtf(16*16-8*8)));
    start.x=70;
    assert(near(armLength(NULL,booth,start,back,326),326));
    Orbit view={.dt=.016f,.arm=326,.pitch=.30f};
    float out[12];
    assert(!orbitPlace(&view,(NavPoint){NAN,0,0},0,clear,out));
    assert(!orbitPlace(&view,(NavPoint){0},0,invalid,out));
    assert(orbitPlace(&view,(NavPoint){0},0,booth,out));
    assert(out[1]>=-10.01f && out[2]>300 && out[9]<-.9f);
    assert(orbitPlace(&view,(NavPoint){0},0,clear,out));
    assert(view.arm>10 && view.arm<55);
    for (int k=0;k<100;k++) assert(orbitPlace(&view,(NavPoint){0},0,clear,out));
    assert(view.arm>325);
    /* Sweep around the booth at full speed. Anticipate its edge and
       avoid snapping the eye hundreds of units in one frame. */
    NavPoint old={0};
    view=(Orbit){.dt=1.f/60,.arm=326,.pitch=.30f,.pan=2.88f};
    for (int k=0;k<100;k++) {
        view.yaw=-2.35f+k*view.dt*view.pan;
        assert(orbitPlace(&view,(NavPoint){0},0,booth,out));
        NavPoint p={out[0],out[1],out[2]},d=minusPoint(p,old);
        assert(!k || dotPoint(d,d)<60*60);
        old=p;
    }
}
static void mouse(void) {
    Orbit a={.active=1,.pitch=.3f,.dt=.033f},b=a,c={0};
    orbitDrag(&a,360,-72,720);
    for (int i=0;i<60;i++) {
        b.dt=1.f/230;
        orbitDrag(&b,12,-2,1440);
    }
    orbitDrag(&b,0,-24,1440);
    assert(near(a.yaw,1.5708f) && near(a.yaw,b.yaw) && near(a.pitch,b.pitch));
    orbitDrag(&a,720,900,720);
    assert(near(a.yaw,-1.5708f) && near(a.pitch,1.15f));
    orbitDrag(&a,0,-720,720);
    assert(near(a.pitch,-.16f));
    orbitDrag(&c,33,66,720);
    assert(!c.active && !c.yaw && !c.pitch);
}
int main(void) {
    rotation();
    mouse();
    collision();
    return 0;
}
