#include <assert.h>
#include <stddef.h>
#include "recursos/plus/camera_motion.h"
#include "recursos/plus/camera_peek.h"
static int closeTo(float x,float y) {return fabsf(x-y)<.0001f;}
int main(void) {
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
