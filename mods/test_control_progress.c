#include <assert.h>
#include <string.h>
#include <strings.h>

typedef unsigned char BYTE;
static BYTE *juego;
#define CAMPO(type,offset) (*(type*)(juego+(offset)))
#define FLAG(n) CAMPO(short,0xc18+2*(n))
#define stricmp strcasecmp
#include "recursos/plus/hint_state.h"
#include "recursos/plus/control_progress.h"

int main(void) {
    assert(!controlProgress(0));
    _Alignas(void*) BYTE scene[0x3000]={0};
    juego=scene;
    FLAG(198)=1;
    BYTE *bits=scene+0x2388;
    const unsigned temple=CONTROL_SPRINT|CONTROL_LOOK|CONTROL_CROUCH;
    const unsigned forest=temple|CONTROL_FAIRY;

    /* Tutorial bytes from before sprint, the boulder, the bridge and the eye.
       Unrelated flags share this byte. */
    bits[126]=0x10;
    assert(!controlProgress(1));
    bits[126]=0x13;
    assert(controlProgress(1)==CONTROL_SPRINT);
    bits[126]=0x17;
    assert(controlProgress(1)==(CONTROL_SPRINT|CONTROL_LOOK));
    bits[126]=0x37;
    assert(controlProgress(1)==temple);

    FLAG(198)=2;
    FLAG(500)=20;
    bits[126]=0; /* Later starts can bypass the tutorial. */
    assert(hintGroats()==20 && controlProgress(1)==forest);
    BYTE chakara[4+sizeof(char*)]={0},detector[sizeof chakara]={0};
    const char *name="YoYo";
    memcpy(chakara+4,&name,sizeof name);
    name="MetalDetector";
    memcpy(detector+4,&name,sizeof name);
    CAMPO(BYTE*,0x28c8)=chakara;
    bits[256/8]=1; /* The hunter has lost it, Simon has not picked it up. */
    assert(controlProgress(1)==(forest|CONTROL_CHAKARA));
    BYTE *head[2]={detector,NULL};
    memcpy(scene+0x26ac,head,sizeof head);
    assert(controlProgress(1)==(forest|CONTROL_CHAKARA|CONTROL_DETECTOR));
    assert(!controlProgress(0)); /* Return to title, old inventory still present. */

    memset(scene,0,sizeof scene);
    FLAG(198)=1;
    assert(!controlProgress(1)); /* Reload an earlier save. */
    return 0;
}
