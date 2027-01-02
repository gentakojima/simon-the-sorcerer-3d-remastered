#include <assert.h>
#include "recursos/plus/desk_pan.h"

static void checkDesk(int panel,int view) {
    int center=(panel-view)/2,prev=center;
    for (unsigned ms=0;ms<=DESK_TRAVEL_MS;ms++) {
        DeskWindow a=deskWindow(panel,view,ms,1);
        DeskWindow b=deskWindow(panel,view,DESK_TRAVEL_MS-ms,0);
        assert(a.journalWidth==b.journalWidth && a.guideWidth==b.guideWidth);
        assert(a.journalX==b.journalX && a.guideX==b.guideX);
        assert(a.journalX>=0 && a.journalX+a.journalWidth<=panel);
        assert(a.guideX>=0 && a.guideX+a.guideWidth<=panel);
        assert(a.journalWidth>=0 && a.guideWidth>=0 && a.journalWidth+a.guideWidth==view);
        if (a.journalWidth && a.guideWidth)
            assert(a.journalX+a.journalWidth==panel && a.guideX==0);
        int start=a.journalWidth?a.journalX:panel+a.guideX;
        assert(start>=prev);
        if (!ms) assert(start==center);
        if (ms==DESK_TRAVEL_MS/2) assert(a.guideWidth>=view/2-1 && a.guideWidth<=view/2+1);
        prev=start;
    }
    assert(prev==panel+center);
    assert(deskWindow(panel,view,50000,0).journalX==center);
    assert(deskWindow(panel,view,50000,1).guideX==center);
}

int main(void) {
    checkDesk(1280,1280); /* no wide artwork */
    checkDesk(1728,1280);
    checkDesk(2593,2560);
    checkDesk(3457,3440);
    checkDesk(5185,3840);
    return 0;
}
