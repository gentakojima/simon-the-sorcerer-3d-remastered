#include <assert.h>
#include "recursos/plus/chakara_pose.h"

int main(void) {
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
