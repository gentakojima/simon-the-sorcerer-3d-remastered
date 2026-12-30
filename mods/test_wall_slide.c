/* 085. All geometry is synthetic. Positive Y points down a corridor. */
#include <assert.h>
#include "recursos/plus/wall_slide.h"
static void wall(WallProbe *w,float x1,float y1,float x2,float y2,float z) {
    NavPoint a={x1,y1,z},b={x2,y2,z},c={x2,y2,z+180},d={x1,y1,z+180};
    wallFace(w,a,b,c,1);
    wallFace(w,c,d,a,1);
}

static void approach(int fps,int sprint,int direction) {
    float speed=sprint?1200:540,step=speed/fps;
    float x=0,y=0;
    int sliding=0;
    for (int i=0;i<fps;i++) {
        float u=.6f,v=direction*.8f;
        WallProbe w=wallProbe((NavPoint){x,y,0},u,v,4800.f/fps,sprint,sprint?1.6f:1.5f);
        wall(&w,80,-2000,80,2000,0);
        int result=wallDirection(&w,&u,&v);
        assert(result!=SLIDE_STOP && fabsf(hypotf(u,v)-1)<.001f);
        if (result==SLIDE_STEER) sliding++;
        assert(v*direction>=.79f && u>=-.001f);
        x+=u*step;
        y+=v*step;
        assert(x<=35.1f);
    }
    assert(x>34 && sliding>fps/2);
    /* Once the rail ends the intended diagonal is available again. */
    float u=.6f,v=direction*.8f;
    WallProbe w=wallProbe((NavPoint){x,y,0},u,v,4800.f/fps,sprint,sprint?1.6f:1.5f);
    wall(&w,80,-40,80,40,0);
    assert(wallDirection(&w,&u,&v)==SLIDE_CLEAR);
}

/* A slanted panel leads into a straight wall at the bend in the temple.
   The same held direction should carry Simon across the join. */
static void bend(int fps,int direction) {
    float x=0,y=-105;
    WallGlide last={0};
    for (int i=0;i<fps;i++) {
        float u=.9998f,v=.02f*direction;
        WallProbe w=wallProbe((NavPoint){x,y*direction,0},u,v,4800.f/fps,0,1.5f);
        wallFollow(&w,last);
        wall(&w,60,-230*direction,100,0,0);
        wall(&w,100,0,100,550*direction,0);
        int result=wallDirection(&w,&u,&v);
        assert(result!=SLIDE_STOP);
        last=result==SLIDE_STEER?(WallGlide){w.dx,w.dy,u,v}:(WallGlide){0};
        x+=u*540.f/fps;
        y+=v*direction*540.f/fps;
        assert(x<55.1f);
    }
    assert(y>230);
    assert(continuingSlide(last,1,0) && !continuingSlide(last,0,1));
    assert(!continuingSlide((WallGlide){0},1,0));
    /* A fresh press toward the same wall has no preferred side. */
    float u=1,v=0;
    WallProbe w=wallProbe((NavPoint){70,0,0},u,v,80,0,1.f);
    wall(&w,100,-500,100,500,0);
    assert(wallDirection(&w,&u,&v)==SLIDE_STOP);
}

int main(void) {
    const int fps[]={30,45,60,100,230,400};
    for (int i=0;i<6;i++) for (int sprint=0;sprint<=1;sprint++) {
        approach(fps[i],sprint,1);
        approach(fps[i],sprint,-1);
        bend(fps[i],sprint?1:-1);
    }
    float dx=1,dy=0;
    WallProbe w=wallProbe((NavPoint){0},dx,dy,80,0,1.f);
    wall(&w,30,-100,30,100,0);
    assert(wallDirection(&w,&dx,&dy)==SLIDE_STOP);
    w=wallProbe((NavPoint){0},-1,0,80,0,1.f);
    wall(&w,25,-100,25,100,0);
    assert(wallDirection(&w,&dx,&dy)==SLIDE_CLEAR);
    /* A corner should not cause alternating left and right turns. */
    w=wallProbe((NavPoint){0},.6f,.8f,80,0,1.f);
    wall(&w,27,-100,27,100,0);
    wall(&w,100,27,-100,27,0);
    assert(wallDirection(&w,&dx,&dy)==SLIDE_STOP);
    /* An open doorway with a lintel, two posts and a low threshold. */
    for (int y=-80;y<=80;y++) {
        w=wallProbe((NavPoint){0,y,0},0,1,80,0,1.f);
        wall(&w,-200,0,-28,0,0);
        wall(&w,28,0,200,0,0);
        wall(&w,-28,0,28,0,150);
        wall(&w,-28,0,28,0,-175);
        assert(wallDirection(&w,&dx,&dy)==SLIDE_CLEAR);
    }
    return 0;
}
