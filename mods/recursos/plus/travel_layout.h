/* 078. A point is the lower left of a 2% square, measured from the
   lower left of the original map. Use the same centre for art and input. */
#include <math.h>
enum { TR_HIDDEN,TR_OPEN,TR_CLOSED,TR_FLASH,TR_LANDMARK,TR_MAX=64 };
typedef struct {
    int w,h,left,top,width,height,radius,hit;
    int bar,leftEnd,topBar,rightEnd,bottomBar,button;
} TravelLayout;
typedef struct { float u,v; int kind,x,y; } TravelPoint;

static TravelLayout travelLayout(int w,int h) {
    int unit=w*3<4*h?w*3/4:h;
    int width=unit*868/1000*4/3;
    int band=unit*153/100;
    if (band>w-unit/32) band=w-unit/32;
    int bottom=h-unit/80,top=bottom-unit*112/1000;
    int height=width*3/4;
    return (TravelLayout){w,h,(w-width)/2,(top-height)/2,width,height,
        (unit*15+500)/1000,(unit*25+500)/1000,unit,(w-band)/2,top,(w+band)/2,bottom,unit*22/100};
}
static int travelAllowed(int kind) {
    return kind==TR_OPEN || kind==TR_FLASH;
}
/* The origin fields become the moving marker for the duration of a
   trip. Preserve the departure booth even as the marker crosses a pin
   or reaches the exact coordinates of the destination. */
static int travelInMotion(const TravelPoint *points,int count,int origin,float u,float v) {
    return origin>=0 && origin<count && u>=0 && u<=1 && v>=0 && v<=1 &&
        (points[origin].u!=u || points[origin].v!=v);
}
static void travelPlace(const TravelLayout *r,TravelPoint *p) {
    p->x=r->left+(int)lroundf((p->u+.01f)*r->width);
    p->y=r->top+(int)lroundf((.99f-p->v)*r->height);
}
static int travelHit(const TravelLayout *r,const TravelPoint *points,int count,int x,int y) {
    int closest=r->hit*r->hit+1,hit=-1;
    for (int i=0;i<count;i++) if (points[i].kind!=TR_HIDDEN) {
        int dx=x-points[i].x,dy=y-points[i].y,d=dx*dx+dy*dy;
        if (d<closest) {closest=d;hit=i;}
    }
    return hit;
}
static int travelCycle(const TravelPoint *points,int n,int from,int delta) {
    for (int j=1;j<=n;j++) {
        int i=(from+n+j*delta)%n;
        if (points[i].kind!=TR_HIDDEN) return i;
    }
    return -1;
}
