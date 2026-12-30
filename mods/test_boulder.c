#include <assert.h>
#include "recursos/plus/boulder.h"

int main(void) {
    /* Check how the engine sees the original start, the trapdoor drop,
       a point partway through the chase and the OnFinish boundary. */
    const int fps[]={30,45,60,100,230,379};
    for (unsigned i=0;i<sizeof(fps)/sizeof(*fps);i++) {
        BoulderClock track={0};
        const float initial=1405027.75f;
        float start=initial,previous=0.f;
        for (int j=0;j<=10*fps[i];j++) {
            float t=initial+4800.f*j/fps[i];
            start=boulderStart(&track,start,t);
            float elapsed=t-start;
            assert(elapsed>=previous);
            if (t-initial<=BOULDER_DROP) assert(start==initial);
            if (j==3*fps[i]) assert(elapsed==12000);
            if (j<10*fps[i]) assert(elapsed<BOULDER_END);
            previous=elapsed;
        }
        assert(previous==BOULDER_END);
        /* Starting again after a reload at a different engine time. */
        assert(boulderStart(&track,800,860)==800);
        assert(boulderStart(&track,800,5600)==1280);
        assert(boulderStart(&track,1280,5600)==1280);
    }
    return 0;
}
