#include <assert.h>
#include <strings.h>
#define strnicmp strncasecmp
#define stricmp strcasecmp
#include "recursos/plus/detector_signal.h"

int main(void) {
    const DetectorSite *field=detectorSite("Z2CHECKTREASUREPILE3DISTANCE");
    const DetectorSite *stones=detectorSite("z2checktreasureholedistance.txt");
    assert(field && field->sample==213 && field->cleared==426);
    assert(stones && stones->sample==210 && stones->cleared==352);
    assert(!detectorSite(NULL));
    assert(!detectorSite("Z2USEMETALDETECTOR"));
    assert(!detectorSite("Z2CHECKTREASUREPILE2DISTANCE_EXTRA"));
    assert(!detectorSite("Z2CHECKTREASUREPILE5DISTANCE"));
    assert(detectorSite("Z2CHECKTREASUREPILE1DISTANCE")->sample==211);
    assert(detectorSite("Z2CHECKTREASUREPILE2DISTANCE")->sample==212);
    assert(detectorSite("Z2CHECKTREASUREPILE4DISTANCE")->sample==211);
    DetectorBeat b={0};
    /* The field script waits for 14 frames at 1486 units, then waits for
       another two. The second wait must not produce an extra pulse. */
    DetectorReading on=detectorReading(&b,field,1486,0,10,2240);
    assert(on.pulse==1 && on.bars>2 && on.bars<3);
    DetectorReading walk=detectorReading(&b,field,1300,360,10,2240);
    assert(walk.pulse==.25f && walk.bars>on.bars);
    assert(!detectorReading(&b,field,1200,2240,20,2560).pulse);
    assert(detectorReading(&b,field,1100,2560,10,4320).pulse==1);
    /* A low frame rate may skip the short wait. */
    assert(detectorReading(&b,field,900,4640,10,6080).pulse==1);
    assert(detectorReading(&b,stones,3500,5000,90,10600).pulse==1);
    assert(detectorReading(&b,stones,130,100,90,260).pulse==1);
    for (unsigned i=0;i<sizeof detectorSites/sizeof *detectorSites;i++) {
        const DetectorSite *site=detectorSites+i;
        float last=0;
        for (float d=site->range+50;d>=site->found;d--) {
            float bars=detectorReading(&b,site,d,101,90,260).bars;
            assert(bars>=1 && bars<=7 && bars>=last);
            last=bars;
        }
        assert(last==7);
    }
    assert(!detectorReading(&b,NULL,500,130,0,0).bars && !b.site);
    assert(!detectorReading(&b,stones,NAN,130,0,0).bars);
    assert(!detectorReading(&b,stones,-1,130,0,0).bars);
    return 0;
}
