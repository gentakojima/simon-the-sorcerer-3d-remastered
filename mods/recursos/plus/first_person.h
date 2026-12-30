/* 092. Apply relative mouse travel in screen-height units. The head
   camera stores pitch, yaw and four positive angular limits in radians. */
#include <math.h>
#include <stdint.h>
static int headTurn(float *head,int dx,int dy,int height) {
    if (height<=0 || (!dx && !dy)) return 0;
    for (int i=0;i<6;i++) if (!isfinite(head[i])) return 0;
    for (int i=2;i<6;i++) if (head[i]<0 || head[i]>3.142f) return 0;
    float sensitivity=2.f/height;
    float pitch=fmaxf(-head[3],fminf(head[2],head[0]-dy*sensitivity));
    float yaw=fmaxf(-head[4],fminf(head[5],head[1]+dx*sensitivity));
    if (pitch==head[0] && yaw==head[1]) return 0;
    head[0]=pitch;head[1]=yaw;
    return 1;
}
static float crawlTilt(float previous,int dy,int height) {
    if (height<=0) return 0;
    return fmaxf(-1.12f,fminf(1.12f,previous-2.f*dy/height));
}
/* CrawlCam is attached to Simon. Its columns are forward, left, up
   instead of the usual forward, up, right. Preserve the built-in yaw. */
static void tiltCrawlCamera(float *matrix,float pitch) {
    float c=cosf(pitch),s=sinf(pitch);
    for (int i=0;i<9;i+=3) {
        float forward=matrix[i],up=matrix[i+2];
        matrix[i]=forward*c+up*s;
        matrix[i+2]=up*c-forward*s;
    }
}
static void crawlBasis(float *out,const float *world) {
    for (int i=0;i<6;i++) out[i]=world[i];
    for (int i=0;i<3;i++) {
        out[i+6]=world[i+9];
        out[i+9]=-world[i+6];
    }
}
static int handTap(int startedOnHand,int endedOnHand,int dragged,uint32_t elapsed) {
    return startedOnHand && endedOnHand && !dragged && elapsed<=300;
}
