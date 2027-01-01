/* 102. Share the reply strip, input layout and transcript with conversations.
   The dialogue owns no quest flag, inventory item or saved scene object. */
static const char guideFollow[]="Follow me, Simon!";
static const char guideBye[]="See you, Simon! Call me again if you need me.";
static const char guideBlocked[]="I can’t get you there from here. Call me again if you need me.";
static const char guideBridge[]="Poliganis is across the bridge. You’ll have to cross it yourself.";
static const char guideArrived[]="Here we are!";
static const char *const guideNearby[]={
    "You’re already here, Simon. Shall I teach you how to look around again?",
    "Clever boy! You’ve arrived before I’ve even taken you there.",
    "You’re already here. I’ll tell Calypso it was an exhausting trip."
};

static void guideRemember(const char *speaker,const char *text) {
    if (!historyEnabled) return;
    WCHAR line[LINE_LEN];
    localized(line,LINE_LEN,text);
    rememberLine(speaker,line,0);
}
#include "guide_topics.h"

static int guideText(const char *line,const FairyTalk *talk) {
    Speech *s=&speech;
    int count=talk?talk->count:1,selected=talk?talk->selected:0;
    int shade=max(2,shadeIndex),list=line?0:2;
    int dirty=s->count!=count || s->selected!=selected || s->isList!=list ||
              s->size!=sizeIndex || s->shade!=shade || s->width!=ancho || s->height<=0;
    for (int i=0;i<count;i++) {
        WCHAR text[LINE_LEN];
        localized(text,LINE_LEN,talk?talk->row[i]:line);
        if (!i && talk && talk->pages>1) {
            WCHAR suffix[32];
            wsprintfW(suffix,L"  (%d/%d)",talk->number,talk->pages);
            if (lstrlenW(text)+lstrlenW(suffix)<LINE_LEN) lstrcatW(text,suffix);
        }
        if (lstrcmpW(s->lines[i],text)) {lstrcpyW(s->lines[i],text);dirty=1;}
    }
    if (dirty) {
        s->count=count;s->selected=selected;s->isList=list;
        s->size=sizeIndex;s->shade=shade;s->width=ancho;
        if (!composeSpeech()) {s->count=0;return 0;}
    }
    speechVisible=1;
    return 1;
}
static NavPoint guideBeside(NavPoint feet) {
    BYTE *cam=CAMPO(BYTE*,0x294);
    float adjusted[12];
    const float *c=viewBasis(juego,cam,adjusted);
    NavPoint beside={feet.x+69*c[9]+28*c[3],feet.y+69*c[10]+28*c[4],feet.z};
    FairyProjection p;
    NavPoint center=beside;
    center.z+=135;
    if (!firstPersonInput() && fairyProjection(center,&p) && p.x>.12f*ancho &&
        p.x<.88f*ancho && p.y>.15f*alto && p.y<.41f*alto) return beside;
    /* A close-up, a fixed camera or crawling inside the tree can put
       the normal shoulder position outside the shot or under replies.
       Unproject a spot in the visible upper third for this conversation. */
    const float *fr=(const float*)(cam+0x160);
    if (!(fr[1]>fr[0] && fr[2]>fr[3])) return beside;
    float ray[3],zoom=*(float*)(cam+0xc0);
    screenRay(ray,c,fr,zoom,.68f,.33f);
    float depth=360.f/((fr[2]-fr[3])*pickScale(zoom));
    return offsetPoint((NavPoint){c[0],c[1],c[2]-135},(NavPoint){ray[0],ray[1],ray[2]},depth);
}
static int guideReplyHit(POINT pt) {
    if (pt.x<0 || pt.x>=ancho) return 0;
    int y=pt.y-speech.top;
    for (int i=1;i<speech.count;i++)
        if (y>=speech.start[i] && y<speech.start[i+1]) return i;
    return 0;
}

/* Keep the shot still, as in the journal. Pump the window queue during
   the fairy's hover animation. No key used for a reply reaches Simon. */
static int guideDialogue(NavPoint fairy,int travel,int advice,uint64_t visited) {
    Surf *scene=lienzo(ancho,alto);
    if (!scene) return -1;
    int result=-1;
    if (FAILED(ss.Blt(scene,NULL,back,NULL,DDBLT_WAIT,NULL))) goto close;
    int previous=journalKeys(),finished=0,mouse=raton && dispositivo==RATON;
    DWORD released=0;
    FairyTalk talk={.travel=travel,.advice=advice};
    talkOpen(&talk,visited);
    guideRemember("Fairy",talk.row[0]);
    if (!guideText(NULL,&talk)) goto close;
    guideEntrance=ahora;
    for (;;) {
        MSG msg;
        int tap=0,scroll=0;
        POINT click={0};
        while (PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) {
            if (msg.message==WM_QUIT || msg.message==WM_CLOSE ||
                (msg.message==WM_SYSKEYDOWN && msg.wParam==VK_F4)) {
                PostQuitMessage(0);result=-1;goto close;
            }
            if (msg.message==WM_LBUTTONDOWN && raton) {
                tap=gameCursor(&click);
            } else if (msg.message==WM_RBUTTONDOWN && raton) {
                tap=-1;
            } else if (msg.message==WM_MOUSEWHEEL && raton) {
                scroll=(short)HIWORD(msg.wParam)>0?-1:1;
            } else if (!(msg.message>=WM_KEYFIRST && msg.message<=WM_KEYLAST) &&
                       !(msg.message>=WM_MOUSEFIRST && msg.message<=WM_MOUSELAST))
                DispatchMessageW(&msg);
        }
        DWORD pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        if (pid!=GetCurrentProcessId()) {result=-1;break;}
        ahora=GetTickCount();
        int keys=journalKeys(),pressed=keys&~previous;
        previous=keys;
        if (finished) {
            if (!keys || ahora-released>800) break;
            Sleep(8);continue;
        }
        POINT pt={px,py};
        if (raton && gameCursor(&pt)) {
            if (px!=pt.x || py!=pt.y || (pressed&32)) {
                px=limitar(pt.x,0,ancho-1);py=limitar(pt.y,0,alto-1);
                int row=guideReplyHit(pt);
                if (row) talk.selected=row;
                mouse=1;
            }
        }
        int last=talk.count-1;
        if ((pressed&15) || scroll) {
            int dir=scroll?scroll:(pressed&(1|4))?-1:1;
            talk.selected=(talk.selected-1+last+dir)%last+1;
            mouse=0;
        }
        int reply=0;
        if (tap<0 || (pressed&(64|1024|131072|262144))) reply=last;
        else if (raton && (tap || (pressed&32))) reply=guideReplyHit(tap?click:pt);
        else if (pressed&(16|4096)) reply=talk.selected;
        if (reply) {
            int picked=talkReply(&talk,reply);
            if (picked!=TALK_CONTINUE) {
                result=picked;
                finished=1;released=ahora;
                continue;
            }
        }
        if (!guideText(NULL,&talk) ||
            FAILED(ss.Blt(back,NULL,scene,NULL,DDBLT_WAIT,NULL))) break;
        drawGuideFairy(fairy,0,navClamp((ahora-guideEntrance-60.f)/260.f,.01f,1));
        drawSpeech();
        if (mouse) puntero();
        if (FAILED(flipFrame(primaria,NULL,DDFLIP_WAIT))) break;
        Sleep(14);
    }
    ss.Blt(back,NULL,scene,NULL,DDBLT_WAIT,NULL);
    speechVisible=0;
    ahora=GetTickCount();
    pulsado=anterior=!!(GetAsyncKeyState(VK_LBUTTON)&0x8000);
    dere=derAnterior=!!(GetAsyncKeyState(VK_RBUTTON)&0x8000);
    skip.previous=1;skip.down=0;
    *(BYTE*)0x67c4ed=1;
    *(BYTE*)0x66c1b8=0;
close:
    guideEntrance=0;
    IDirectDrawSurface4_Release(scene);
    return result;
}
