/* Mod 025. Let the game finish messages and run script cleanup normally.
   A tap expires only the current line. Holding also shortens the timed
   waits of the active scene, never a resource or procedure dependency. */
static struct {
    DWORD down,started;
    int previous,fast,consumed,opening;
    BYTE *owner;
} skip;
static int skipRing;
enum { RING_DELAY_MS=300, RING_HOLD_MS=1250, ORIGINAL_HOLD_MS=500 };
static DWORD holdDuration(void) {
    return skipRing ? RING_HOLD_MS : ORIGINAL_HOLD_MS;
}
#include "skip_camera.h"
static int cinematicTask(BYTE *task,const char *camera) {
    if (task==skip.owner || task==*(BYTE**)0x690468) return 1;
    const char *name=*(char**)(task+0x1c);
    return name && (!strnicmp(name,"OPENSEQUENCE",12) || !stricmp(name,"OpeningStart") ||
        !stricmp(name,"Z1R1CutScene") || !stricmp(name,"Z1R1FirstFairy") ||
        !strnicmp(name,"Z1FairyByLever",14) || cameraWait(FLAG(512),name,camera));
}
/* The first temple light rises by 0.0005 per rendered frame. Finishing
   the script in a few frames would otherwise leave the playable room in
   darkness. Complete just this one-shot ramp at its scripted endpoint. */
static void finishTombLight(void) {
    BYTE *light=sceneLight("Z1R1LIGHT5");
    if (!light) return;
    float *dimmer=(float*)(light+0xbc);
    if (*dimmer>=0 && *dimmer<1.f) {
        *dimmer=1.f;
        light[0xfc]=1;
    }
}
static void finishLine(int advance) {
    BYTE *line=CAMPO(BYTE*,0x624),*speaker=CAMPO(BYTE*,0x2590);
    float now=CAMPO(float,0x2cc);
    int speaking=CAMPO(BYTE,0x6bc) && line;
    if (speaking) {
        markSkipped();
        if (!speaker) speaker=messageOwner;
        CAMPO(float,0x650)=now-1.f;
        *(float*)(line+0x4c)=now-1.f;
        if (speaker) skip.owner=speaker;
    }
    /* The engine queues procedures started inside the book separately
       (437968). End the speaking task's wait in that same queue, or the
       caption will vanish while the inventory still waits for the voice. */
    int inBook=CAMPO(BYTE,0x6c8);
    BYTE *cam=advance && !inBook ? CAMPO(BYTE*,0x294) : NULL;
    const char *camera=cam?*(const char**)(cam+8):NULL;
    BYTE **entry=CAMPO(BYTE**,inBook?0x2668:0x2650);
    for (int i=0;entry && i<512;i++,entry=(BYTE**)entry[1]) {
        BYTE *task=entry[0];
        if (!task || task[0x15]) continue;
        if ((speaking && task==speaker) ||
            (!inBook && (advance || (speaking && !speaker)) && cinematicTask(task,camera))) {
            float *deadline=(float*)(task+4);
            const char *name=*(char**)(task+0x1c);
            if (advance && FLAG(512)==5 && name && !stricmp(name,"Z1R1CutScene"))
                finishTombLight();
            if (*deadline>now) *deadline=now;
        }
    }
}
static void skipInput(int mouseDown) {
    if (!canSkip) return;
    static int wasChoosing;
    int key=(!enviadas[VK_RETURN] && (GetAsyncKeyState(VK_RETURN)&0x8000)) ||
            (!enviadas[VK_LCONTROL] && (GetAsyncKeyState(VK_LCONTROL)&0x8000));
    int down=key || mouseDown;
    int pressed=down && !skip.previous;
    if (wasChoosing && !CAMPO(BYTE,0x634)) {
        /* Confirming an answer can start its spoken line before this
           frame reaches Flip. Wait for a separate, deliberate tap. */
        pressed=0;skip.consumed=down;
    }
    wasChoosing=CAMPO(BYTE,0x634);
    skip.previous=down;
    if (!down) skip.down=skip.consumed=0;
    if (key && skip.consumed) *(BYTE*)0x66c1b8=0;
    int intro=FLAG(512)==2;
    int speechNow=CAMPO(BYTE,0x6bc) && CAMPO(BYTE*,0x624);
    /* Keep a held input from selecting the first response or performing
       an action when control returns to Simon. */
    if (menu || abierto || CAMPO(BYTE,0x634) || CAMPO(BYTE,0x6bd) ||
        (skip.fast && ahora-skip.started>25000) ||
        (!intro && !speechNow && !CAMPO(BYTE,0x6c9) && !(skip.opening && !mundo))) {
        skip.fast=skip.down=skip.opening=0;skip.owner=NULL;
        return;
    }
    if (!skip.fast && (libro || !FLAG(512))) return;
    if (pressed && !skip.consumed) {
        skip.consumed=1;skip.down=ahora;
        if (key) *(BYTE*)0x66c1b8=0;
        if (speechNow) finishLine(0);
    }
    if (skip.down && ahora-skip.down>=holdDuration() && !skip.fast) {
        skip.fast=1;skip.started=ahora;skip.opening=intro;
    }
    if (skip.fast && !libro) finishLine(1);
}
#include "skip_ring.h"
#include "skip_frame.h"
static void skipStatus(void) {
    if (!skip.fast && (!skip.down || ahora-skip.down<(skipRing?RING_DELAY_MS:160u))) return;
    if (libro || menu || !canSkip) return;
    if (skipRing && !skip.fast) {
        drawSkipRing((float)(ahora-skip.down-RING_DELAY_MS)/(RING_HOLD_MS-RING_DELAY_MS));
        return;
    }
    DDBLTFX fx={0};fx.dwSize=sizeof fx;
    RECT box={ancho-alto/3,alto/22,ancho-alto/22,alto/22+max(4,alto/125)};
    if (skip.fast) {
        /* controles() has already excluded loads and unfocused windows. */
        int reusable=!CAMPO(BYTE,0x6c8);
        if (reuseSkipFrame(reusable,ahora)) return;
        fx.dwFillColor=0x100c19;
        HRESULT fill=ss.Blt(back,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
        HDC dc;
        if (SUCCEEDED(IDirectDrawSurface4_GetDC(back,&dc))) {
            rotulo(dc,(RECT){0,0,ancho,alto},"Skipping...",alto/28,RGB(246,207,137));
            HRESULT label=IDirectDrawSurface4_ReleaseDC(back,dc);
            if (reusable && SUCCEEDED(fill) && SUCCEEDED(label)) skipFrame=NEW_SKIP_FRAME;
        }
    } else {
        fx.dwFillColor=0x241827;
        ss.Blt(back,&box,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
        box.right=box.left+(box.right-box.left)*(ahora-skip.down)/ORIGINAL_HOLD_MS;
        fx.dwFillColor=0xffd26c;
        ss.Blt(back,&box,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
    }
}
