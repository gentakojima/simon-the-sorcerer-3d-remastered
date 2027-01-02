/* Two adjacent panels form a single desktop. Scroll a screen-sized window
   over them without stretching the spreads or allocating a panoramic surface. */
enum { DESK_TRAVEL_MS=460 };
typedef struct {
    int journalX,journalWidth,guideX,guideWidth;
} DeskWindow;

static DeskWindow deskWindow(int panel,int view,unsigned elapsed,int toGuide) {
    double t=elapsed>=DESK_TRAVEL_MS?1.0:(double)elapsed/DESK_TRAVEL_MS;
    if (!toGuide) t=1.0-t;
    int start=(panel-view)/2+(int)(panel*t*t*(3.0-2.0*t)+.5);
    int left=panel-start;
    if (left<0) left=0;
    if (left>view) left=view;
    return (DeskWindow){left?start:0,left,start>panel?start-panel:0,view-left};
}
