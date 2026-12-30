#include <assert.h>
#include "recursos/plus/eye_light.h"

int main(void) {
    /* Chapter One, slot 5. The lids settle at a slightly different
       angle after the first cycle. Closed and open should both be steady. */
    float closed=eyeLightGain(-.15643f,.17365f);
    float open=eyeLightGain(-.8005f,.81585f);
    assert(closed>.8f && closed<1 && open>1.5f && open<1.8f);
    assert(closed==eyeLightGain(-.178f,.195f));
    assert(open==eyeLightGain(-.805f,.818f));
    assert(eyeLightGain(-.41738f,.43594f)>1.2f);
    assert(eyeLightGain(NAN,.1f)==1 && eyeLightGain(-.2f,INFINITY)==1);
    assert(eyeLightGain(0,0)==1 && eyeLightGain(.2f,-.2f)==1);

    EyeDimmer lamp={0};
    float val=.058f,last=closed;
    for (int i=0;i<=2000;i++) {
        float t=1.f-fabsf(i*.001f-1.f);
        float gain=eyeLightGain(-.156f-.644f*t,.174f+.642f*t);
        assert(i<=1000?gain>=last:gain<=last);
        assert(fabsf(gain-last)<.002f);
        last=gain;
        if (gain==1) continue;
        assert(eyeDimmer(&lamp,&val,gain,0));
        assert(!eyeDimmer(&lamp,&val,gain,0));
        assert(fabsf(val-.058f*gain)<1e-6f);
        assert(eyeDimmer(&lamp,&val,1,1) && val==.058f);
    }
    /* No stale pointer after a cut, no interference with script changes. */
    assert(eyeDimmer(&lamp,&val,open,0));
    float replacement=val;
    assert(!eyeDimmer(&lamp,&replacement,1,1) && replacement==val);
    assert(!lamp.target && eyeDimmer(&lamp,&val,closed,0));
    val=.03f;
    assert(!eyeDimmer(&lamp,&val,1,1) && val==.03f);
    assert(eyeDimmer(&lamp,&val,open,0));
    assert(!eyeDimmer(&lamp,NULL,1,1) && !lamp.target);
    return 0;
}
