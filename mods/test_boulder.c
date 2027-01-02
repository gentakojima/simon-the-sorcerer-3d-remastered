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
        /* 0.5 seconds of free fall plus 7.6 seconds at 70% speed.
           The first frame at or after 159/14 seconds must finish the roll. */
        int finish=(159*fps[i]+13)/14;
        for (int j=0;j<=finish;j++) {
            float t=initial+4800.f*j/fps[i];
            start=boulderStart(&track,start,t);
            float elapsed=t-start;
            assert(elapsed>=previous);
            if (t-initial<=BOULDER_DROP) assert(start==initial);
            if (j==3*fps[i]) assert(elapsed==10800);
            if (j<finish) assert(elapsed<BOULDER_END);
            previous=elapsed;
        }
        assert(previous>=BOULDER_END);
        assert(previous-BOULDER_END<4800.f/fps[i]);
        /* Starting again after a reload at a different engine time. */
        assert(boulderStart(&track,800,860)==800);
        assert(boulderStart(&track,800,5600)==1520);
        assert(boulderStart(&track,1520,5600)==1520);
    }
    return 0;
}
