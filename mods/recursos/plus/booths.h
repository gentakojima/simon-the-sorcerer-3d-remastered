/* 084. Use the engine's own time divisor for the duration of a phone
   sequence. Let the scripts drive the door, walking, opacity, sound,
   camera and map setup in order, including all cleanup on arrival. */
#include "booth_timing.h"
static int fastBooths;

static int phoneSequence(float **deadline) {
    if (!CAMPO(BYTE,0x6c9)) return BOOTH_OFF;
    BYTE **entry=CAMPO(BYTE**,0x2650);
    int waiting=BOOTH_OFF;
    for (int i=0;entry && i<512;i++,entry=(BYTE**)entry[1]) {
        BYTE *task=entry[0];
        if (!task) continue;
        int phase=boothTask(*(const char**)(task+0x1c));
        if (!phase) continue;
        if (task[0x15]) {waiting=BOOTH_DOOR;continue;}
        *deadline=(float*)(task+4);
        return phase;
    }
    return waiting;
}
static int updateBooth(void) {
    static BoothTiming timing;
    if (!canSkip && !fastBooths) return 0;
    int phase=BOOTH_OFF;
    float *deadline=NULL;
    if (!loadingFrame() && !libro && !CAMPO(BYTE,0x6c8)) {
        BYTE *map=CAMPO(BYTE*,0x2c44);
        phase=map && map[0x14]?BOOTH_MAP:phoneSequence(&deadline);
    }
    if (fastBooths) {
        int active=GetForegroundWindow()==*(HWND*)0x68f1c8;
        boothTiming(&timing,active?phase:BOOTH_OFF,CAMPO(float,0x2cc),
                    &CAMPO(float,0x2dc),deadline,&FLAG(1));
    }
    if (phase==BOOTH_OFF) return 0;
    /* The generic cutscene shortcut breaks the scripted key-up and
       alpha restore. Require a fresh press after returning to play. */
    if (canSkip) {
        skip.fast=skip.down=skip.opening=skip.consumed=0;
        skip.previous=1;
        skip.owner=NULL;
        *(BYTE*)0x690460=0;
    }
    return 1;
}
