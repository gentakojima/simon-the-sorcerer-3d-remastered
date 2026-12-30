/* 056. Keep only the screen basis for the current gesture. The character
   and camera nodes themselves can disappear between two input samples. */
#include <math.h>
#include <stdint.h>
typedef struct {
    float rightX,rightY,anchorX,anchorY;
    uint32_t last;
    int device,zone,followPan;
} CameraMotion;
enum { MOVE_KEYS=1, MOVE_STICK, MOVE_DPAD };
/* The posture flag and the camera can switch on different frames. Stop
   tracking the old stick direction throughout both transitions, even
   when crouching briefly or loading a save with a fixed camera. */
static int nativeDirections(CameraMotion *motion,int crouching,const void *camera,
                            const void *crawl,const void *head) {
    if (!crouching && (!camera || (camera!=crawl && camera!=head))) return 0;
    *motion=(CameraMotion){0};
    return 1;
}

static int sameGesture(const CameraMotion *motion,int device,float x,float y) {
    float length=hypotf(x,y);
    return device && device==motion->device && length>.001f && isfinite(length) &&
           motion->anchorX*x+motion->anchorY*y>=length*.92387953f;
}

/* Y is positive towards the top of the display. Flatten the camera right
   vector, then rotate it in the ground plane. This also handles a camera
   looking nearly straight down, where its look vector has no XY length. */
static int cameraVector(CameraMotion *motion,const float *c,uint32_t now,
                        int zone,int device,float x,float y,float *dx,float *dy) {
    float length=hypotf(x,y);
    if (!device || !isfinite(length) || length<.001f || !c) {
        motion->device=0;
        return 0;
    }
    x/=length;y/=length;
    /* A shoulder change or a 180 degree fixed camera cut must not reverse
       the player. Keep small stick corrections continuous. Re-anchor at
       22.5 degrees, halfway to the next digital direction. */
    if (motion->followPan || zone!=motion->zone || now-motion->last>200 ||
        !sameGesture(motion,device,x,y)) {
        float rightX=c[9],rightY=c[10];
        length=hypotf(rightX,rightY);
        if (!isfinite(length) || length<.01f) {motion->device=0;return 0;}
        motion->rightX=rightX/length;motion->rightY=rightY/length;
        motion->anchorX=x;motion->anchorY=y;
        motion->device=device;motion->zone=zone;
    }
    motion->last=now;
    *dx=motion->rightX*x-motion->rightY*y;
    *dy=motion->rightY*x+motion->rightX*y;
    return 1;
}

static int stickEngaged(int x,int y,int previous) {
    /* Radial hysteresis also lets diagonal movement start and stop at
       the same displacement as movement on a principal axis. */
    float r=previous?9500.f:14500.f;
    return (float)x*x+(float)y*y>=r*r;
}
