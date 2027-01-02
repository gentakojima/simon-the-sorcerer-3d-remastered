#include <assert.h>
#include "recursos/plus/chakara_pose.h"
#include "recursos/plus/detector_aim.h"

int main(void) {
    /* Aiming from the near side of the pit, as in slot 20. Both the
       exposed housing and the handle lie beyond the usual 300 units. */
    NavPoint camera={13221.27f,11332.78f,2233.46f},answer;
    NavPoint box={13259.14f,11492.98f,1947.67f},grip={13259.09f,11502.f,1958.18f};
    NavPoint straight={.11506f,.48558f,-.86659f},handle={.11712f,.52000f,-.84610f};
    assert(detectorDirection(camera,straight,box,grip,&answer));
    assert(detectorDirection(camera,handle,box,grip,&answer));
    assert(dotPoint(answer,straight)>.9999f);
    assert(fabsf(dotPoint(answer,answer)-1)<1e-5f);
    float reach=dotPoint(minusPoint(box,camera),answer);
    assert(reach>DETECTOR_NORMAL && reach<DETECTOR_REACH);
    assert(!detectorDirection(camera,(NavPoint){0,1,0},box,grip,&answer));
    assert(!detectorDirection(camera,(NavPoint){0,.5f,-.866025f},box,grip,&answer));
    assert(!detectorDirection(camera,(NavPoint){NAN,0,1},box,grip,&answer));
    assert(!detectorDirection(offsetPoint(camera,straight,-100),straight,box,grip,&answer));
    assert(!detectorDirection(camera,straight,box,(NavPoint){0,NAN,0},&answer));

    float eye[]={2,3,7, 0,-1,0, 0,0,1, -1,0,0},m[9];
    assert(chakaraAxes(m,eye));
    for (int i=0;i<9;i++) assert(m[i]==(i%4==0));
    eye[3]=.8f;eye[4]=-.6f;eye[9]=-.6f;eye[10]=-.8f;
    assert(chakaraAxes(m,eye));
    assert(m[0]==.6f && m[3]==.8f && m[1]==-.8f && m[4]==.6f);
    eye[11]=NAN;
    assert(!chakaraAxes(m,eye));
    assert(chakaraPose(0,35200)==CHAKARA_READY);
    assert(chakaraPose(0,36320)==36320);
    assert(chakaraPose(3,36320)==36320);
    assert(chakaraPose(3,37760)==36475);
    for (int t=35200;t<=37760;t++) {
        assert(chakaraPose(1,t)==t && chakaraPose(2,t)==t);
        if (t<=36320) assert(chakaraPose(0,t)>=36075 && chakaraPose(0,t)<=36320);
        if (t>=36320) assert(chakaraPose(3,t)>=36320 && chakaraPose(3,t)<=36475);
    }
    return 0;
}
