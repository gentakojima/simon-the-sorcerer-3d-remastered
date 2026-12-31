/* Run the engine's remaining-distance calculation with the adapter active. */
#include <assert.h>
#include <stddef.h>
#include "recursos/plus/camera_glide.h"

static void simulate(int fps, float start, float length) {
    CameraGlide g={0};
    float previous=start,end=start+length;
    double travelled=0;
    for (int i=1;previous<end;i++) {
        float now=fminf(end,start+(4800.f*i+(i%3)*3)/fps);
        float deadline=glideDeadline(&g,&g,previous,now,end);
        assert(deadline>=now);
        double before=travelled;
        travelled+=(1.-travelled)*(now-previous)/(deadline-previous);
        assert(travelled>=before && travelled<=1.);
        double ramp=fmin(.32,1.05*4800./length);
        assert(fabs(travelled-glideDistance((now-start)/length,ramp))<.002);
        previous=now;
    }
    assert(travelled==1. && !g.target);
}

int main(void) {
    const int rates[]={30,45,60,100,230};
    for (int i=0;i<5;i++) {
        simulate(rates[i],0,4800);
        simulate(rates[i],48000,14400);
        simulate(rates[i],480000,48000);
    }

    assert(fabs(glideDistance(.25,.32)-.137)<.001);
    assert(fabs(glideDistance(.5,.32)-.5)<1e-10);
    CameraGlide g={0};
    int a=1,b=2;
    assert(glideDeadline(&g,&a,0,80,4800)>4800);
    assert(glideDeadline(&g,&a,80,80,4800)==4800 && g.start==0);
    glideDeadline(&g,&b,80,160,4800);
    assert(g.start==80);
    glideDeadline(&g,&b,160,240,6000);
    assert(g.start==160);
    glideDeadline(&g,&b,600,700,6000);
    assert(g.start==600);
    assert(glideDeadline(&g,&b,700,699,6000)==6000 && !g.target);
    assert(glideDeadline(&g,&a,0,50,160)==160);
    assert(glideDeadline(&g,&a,50,161,160)==160 && !g.target);
    assert(glideDeadline(&g,NULL,0,80,4800)==4800 && !g.target);
    assert(glideDeadline(&g,&b,0,NAN,4800)==4800 && !g.target);
    return 0;
}
