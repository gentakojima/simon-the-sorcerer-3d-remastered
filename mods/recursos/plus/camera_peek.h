/* 069. Rotate the shoulder view for one draw. Keep the eye position,
   distance, field of view and the scene's tracking targets unchanged. */
#include <math.h>
#include <stdint.h>
typedef struct {
    float x,y;
    uint32_t last;
    int ready;
} CameraPeek;

static void updatePeek(CameraPeek *p,int enabled,int x,int y,uint32_t now) {
    if (!enabled) {
        *p=(CameraPeek){0};
        return;
    }
    float length=hypotf((float)x,(float)y);
    if (length<=9500.f) p->ready=1;
    if (!p->ready) return;
    float scale=length<=9500.f ? 0 : fminf(1,(length-9500.f)/(32767.f-9500.f))/length;
    float dt=fminf((float)(now-p->last),64.f);
    float ease=1.f-expf(-dt*(scale>0?.015f:.021f));
    p->last=now;
    p->x+=(x*scale-p->x)*ease;
    p->y+=(y*scale-p->y)*ease;
    if (fabsf(p->x)<.0008f) p->x=0;
    if (fabsf(p->y)<.0008f) p->y=0;
}

static int rotateView(const CameraPeek *p,float *m) {
    if (!p->x && !p->y) return 0;
    for (int i=0;i<9;i++) if (!isfinite(m[i])) return 0;
    float yaw=.174532925f*p->x,pitch=.087266463f*p->y;
    float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);
    /* Columns are forward, up and right. Apply yaw, then local pitch. */
    for (int i=0;i<9;i+=3) {
        float f=m[i],u=m[i+1],r=m[i+2];
        float ahead=f*cy+r*sy;
        m[i]=ahead*cp+u*sp;
        m[i+1]=u*cp-ahead*sp;
        m[i+2]=r*cy-f*sy;
    }
    return 1;
}
