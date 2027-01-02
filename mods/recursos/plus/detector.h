/* 105. Limit both the sight and the adjustment to the live OnYoYoHit
   registration in the hunter's field. Re-read it after every load. */
#include "detector_aim.h"

static int detectorAim;

static BYTE *detectorCamera(BYTE *game) {
    if (!detectorAim || !game || game!=juego || !game[0x6cb] || !game[0x6e0] ||
        libro || game[0x6c8] || FLAG(198)!=2 || FLAG(512)!=6 || FLAG(242)!=2 ||
        FLAG(501)!=DETECTOR_NORMAL || hintBit(256)) return NULL;
    BYTE *cam=CAMPO(BYTE*,0x50c),*entry=CAMPO(BYTE*,0x26a4);
    if (!cam || cam!=CAMPO(BYTE*,0x294) || !entry) return NULL;
    BYTE *detector=*(BYTE**)entry;
    if (!detector || detector!=sceneNode("TH_Metal_Detector") || !*(BYTE**)(detector+0x10)) return NULL;
    const float *eye=(const float*)(cam+0xcc);
    const float *p=(const float*)(*(BYTE**)(detector+0x10)+8);
    float dx=p[0]-eye[0],dy=p[1]-eye[1];
    if (!(dx*dx+dy*dy<240.f*240.f)) return NULL;
    return cam;
}

static int detectorAligned(BYTE *cam,NavPoint *direction) {
    BYTE *detector=*(BYTE**)CAMPO(BYTE*,0x26a4);
    const float *m=(const float*)(*(BYTE**)(detector+0x10)+8);
    /* Local coordinates in TH_Metal_Detector, which moves with the arm. */
    NavPoint box=worldPosition(m,(float[]){0,-15.5f,24.5f});
    NavPoint grip=worldPosition(m,(float[]){0,-24.53f,35.02f});
    NavPoint eye,forward;
    memcpy(&eye,cam+0xcc,sizeof eye);
    memcpy(&forward,cam+0xd8,sizeof forward);
    return detectorDirection(eye,forward,box,grip,direction);
}

static void __attribute__((thiscall)) updateThrow(BYTE *game) {
    void (__attribute__((thiscall)) *update)(BYTE*)=(void*)0x4288c0;
    BYTE *cam=*(WORD*)0x66c04c==0?detectorCamera(game):NULL;
    NavPoint direction,original;
    if (!cam || !detectorAligned(cam,&direction)) {
        update(game);
        return;
    }
    /* Only the release calculation sees the extra range. Let the engine
       resolve the nearest collision, play the scene and award the item. */
    memcpy(&original,cam+0xd8,sizeof original);
    memcpy(cam+0xd8,&direction,sizeof direction);
    FLAG(501)=DETECTOR_REACH;
    update(game);
    FLAG(501)=DETECTOR_NORMAL;
    memcpy(cam+0xd8,&original,sizeof original);
}
