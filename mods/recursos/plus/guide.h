/* 102. The guide owns the click route, never Simon's transform or story
   state. Only the two paths through the cliff may continue after a load. */
#include "guide_dialogue.h"

static struct {
    int destination,land,transfer,crossing,nearExit,legs,pending;
    DWORD changed,flight,said,missing;
    NavPoint fairy,previous;
    const char *line;
} escort;

static int canCallFairy(void) {
    return fairyGuide && mundo && !menu && !libro && !choosing && !apuntando &&
           !drag.held && !skip.fast && playableScene() && !firstPersonInput() &&
           !CAMPO(BYTE,0x6cb) && CAMPO(BYTE*,0x59c) && CAMPO(BYTE*,0x5a0) &&
           CAMPO(BYTE*,0x294) && guideLand();
}

static void guideMessage(const char *text) {
    escort.said=ahora;
    escort.line=text;
    escort.pending=text==guideBye;
    guideRemember("Fairy",text);
}
static void guideStop(const char *text) {
    guiding=guideForward=guideInterrupted=andando=corriendo=0;
    route.index=route.used=route.turning=0;
    escort.crossing=0;
    guideMessage(text);
}
static void guideSuspend(int loading) {
    callFairy=0;
    if (!guiding) return;
    if (loading && escort.nearExit && !guideInterrupted) {
        if (!escort.crossing) escort.changed=ahora;
        escort.crossing=1;
        guideForward=andando=0;
    } else guideStop(guideBye);
}

static void guideFarewell(void) {
    if (!escort.line || guiding) return;
    DWORD age=ahora-escort.said;
    if (menu || age>(escort.pending?30000u:escort.line==guideArrived?1900u:3800u)) {
        escort.line=NULL;return;
    }
    if (!mundo || !playableScene() || panel || choosing || speechVisible || skip.fast ||
        !CAMPO(BYTE*,0x294) || !guideLand()) return;
    /* A scripted interruption can own the subtitle strip for several
       seconds. Start the goodbye when the player can read it. */
    if (escort.pending) {
        escort.pending=0;
        escort.said=ahora;
        age=0;
    }
    if (age<990 && escort.land==FLAG(242)) {
        NavPoint p=escort.fairy;
        BYTE *simon=CAMPO(BYTE*,0x59c);
        if (simon) {
            NavPoint feet;
            memcpy(&feet,simon+0x30,sizeof feet);
            p=offsetPoint(p,minusPoint(guideBeside(feet),p),navMin(1,age/280.f));
        }
        float t=navClamp(age/990.f,0,1);
        p.z+=70*t*t;
        drawGuideFairy(p,0,navMin(1,(1-t)*2));
    }
    if (guideText(escort.line,0,0)) drawSpeech();
}
static int guideStart(NavPoint feet,int land) {
    escort.land=land;
    escort.transfer=guideTransfer(land,escort.destination);
    escort.nearExit=escort.crossing=guideForward=andando=escort.legs=0;
    escort.missing=0;
    cameraGate.valid=cameraGate.eyeValid=0;
    escort.flight=ahora;
    escort.fairy=guideBeside(feet);
    escort.previous=feet;
    NavPoint goals[GUIDE_MAX_GOALS];
    int count=guideGoals(land,escort.destination,goals),chosen;
    if (!guidePlan(feet,goals,count,&chosen)) {
        guideStop(guideBlocked);return 0;
    }
    guiding=1;
    return 1;
}
static void guideFly(NavPoint feet) {
    BYTE *cam=CAMPO(BYTE*,0x294);
    float adjusted[12];
    const float *c=viewBasis(juego,cam,adjusted);
    /* Look down the next section of the actual path. At a bend the
       fairy rounds the corner ahead of Simon, staying within sight. */
    NavPoint aim=feet;
    float left=139;
    for (int i=route.index;i<route.used && left>0;i++) {
        float length=routeLength(aim,route.way[i]);
        if (length>left) {
            aim=offsetPoint(aim,minusPoint(route.way[i],aim),left/length);
            break;
        }
        aim=route.way[i];left-=length;
    }
    NavPoint direction=flatUnit(minusPoint(aim,feet));
    if (outdoorScene(juego,cam) && dotPoint(direction,direction)>.5f) {
        orbitTurn(&orbit,c,0,0,ahora);
        float target=atan2f(direction.x,direction.y);
        float turn=remainderf(target-orbit.yaw,6.283185307f);
        orbit.pan=navClamp(5*turn,-4,4);
        orbit.yaw+=orbit.dt*orbit.pan;
        orbit.pitch+=(.31f-orbit.pitch)*orbit.dt*3;
    }
    aim.x+=48*c[9];aim.y+=48*c[10];
    aim.z=navClamp(aim.z,feet.z-32,feet.z+32);
    float dt=navMin(100,ahora-escort.flight);
    escort.flight=ahora;
    escort.fairy=offsetPoint(escort.fairy,minusPoint(aim,escort.fairy),1-expf(-dt*.017f));
    drawGuideFairy(escort.fairy,1,1);
    if (escort.line && ahora-escort.said<1500 && guideText(escort.line,0,0)) drawSpeech();
}

static void facePhone(NavPoint feet) {
    /* Use the actual door that the script placed on this visit. Leave
       the action to the player. A broken or hidden booth has no target. */
    BYTE **entry=(BYTE**)(juego+0x2644);
    for (int i=0;entry && i<4096;i++,entry=(BYTE**)entry[1]) {
        BYTE *ctrl=*entry;
        if (!ctrl || !ctrl[0x10] || !*(BYTE**)ctrl) continue;
        const char *name=*(const char**)(*(BYTE**)ctrl+8);
        NavPoint p;
        if (!name || stricmp(name,"PHONE_bustdoor01") || !objectFocus(ctrl,&p) ||
            routeLength(feet,p)>125) continue;
        NavPoint d=minusPoint(p,feet);
        const float *m=(const float*)(CAMPO(BYTE*,0x5a0)+0x3c);
        float angle=atan2f(m[4]*d.x-m[1]*d.y,-m[1]*d.x-m[4]*d.y);
        turnTo(angle,1);
        return;
    }
}
static void guideAdvance(NavPoint feet) {
    /* Change legs while still running. Otherwise Simon brakes and
       restarts his run on every boundary between search grids. */
    if (andando && route.index+1==route.used && guideTrail.index+1<guideTrail.length &&
        routeLength(feet,route.way[route.index])<48) andando=0;
    if (!andando) {
        /* Bound retries if a newly streamed obstacle blocks this leg. */
        if (++escort.legs>2 && routeLength(feet,escort.previous)<20) {
            guideStop(guideBlocked);return;
        }
        if (routeLength(feet,escort.previous)>65) {
            escort.legs=0;escort.previous=feet;
        }
        route.zone=FLAG(512);
        int next=guideLeg(feet);
        if (next<=0) {
            if (!next && !escort.transfer) {
                int bridge=escort.destination==GUIDE_POLIGANIS && guideCityBridge();
                if (escort.destination==GUIDE_PHONE) facePhone(feet);
                guideStop(bridge?guideBridge:guideArrived);
            } else guideStop(guideBlocked);
            return;
        }
        destinoX=route.way[0].x;destinoY=route.way[0].y;
        startWalking((float*)(CAMPO(BYTE*,0x59c)+0x30),2);
    }
    escort.nearExit=escort.transfer && routeLength(feet,guideTrail.goal)<620;
    int paths=usePaths,wide=longRoutes;
    usePaths=longRoutes=guidingWalkway=1;
    avanzar();
    usePaths=paths;longRoutes=wide;guidingWalkway=0;
    guideForward=necesarias[VK_UP] && andando;
    necesarias[VK_UP]=0;
    if (andando) {
        if (route.index+1==route.used && guideTrail.index+1<guideTrail.length) {
            mouseRoom+=160;
            mouseStride=1;
        }
        guideFly(feet);
    }
}
static int guideFrame(SHORT left,SHORT right,int escape) {
    static int held;
    int summoned=teclaPulsada('G',&held);
    if (!guiding && !callFairy && (!summoned || panel)) return 0;
    int request=callFairy || (!guiding && summoned);
    callFairy=0;
    if (request && canCallFairy()) {
        clearObjects();
        andando=mantener=alPulsar=apuntando=0;
        memset(hasta,0,sizeof hasta);
        memset(necesarias,0,sizeof necesarias);
        emitir();
        memset(&escort,0,sizeof escort);
        escort.land=guideLand();
        NavPoint feet;
        memcpy(&feet,CAMPO(BYTE*,0x59c)+0x30,sizeof feet);
        escort.fairy=guideBeside(feet);
        escort.destination=guideDialogue(escort.fairy);
        guideInterrupted=0;
        if (escort.destination<0) guideStop(guideBye);
        else if (guideStart(feet,escort.land)) guideMessage(guideFollow);
        if (!guiding) {guideFarewell();return 1;}
    }
    if (!guiding) return 0;
    if (!request && (escape || guideInterrupted || summoned || ((left|right)&0x8001) ||
        middleDown() || sprintClick || (GetAsyncKeyState(VK_F2)&0x8000))) {
        int click=!!((left|right)&0x8001) || middleDown() || sprintClick;
        guideStop(guideBye);
        if (click) {
            pulsado=anterior=!!(left&0x8000);
            dere=derAnterior=!!(right&0x8000);
            alPulsar=sprint.pending=0;
            guideFarewell();return 1;
        }
        return 0;
    }
    int land=guideLand();
    /* Z2GNOMETRIGIN removes the ground and only adds the contest floor
       after WaitFrames. Stop stepping for this gap in the registry. */
    if (!land && !escort.crossing && mundo && playableScene() &&
        FLAG(512)==6 && FLAG(242)==escort.land) {
        if (!escort.missing) escort.missing=ahora;
        if (ahora-escort.missing<350) {guideForward=0;return 1;}
    } else escort.missing=0;
    if (escort.nearExit && (land!=escort.land || !mundo || !playableScene())) guideSuspend(1);
    if (escort.crossing) {
        if (ahora-escort.changed>30000 || menu || libro || (FLAG(512) && FLAG(512)!=6)) {
            guideStop(guideBye);return 0;
        }
        if (!mundo || land!=escort.transfer || !canCallFairy()) return 0;
    } else if (land!=escort.land || !canCallFairy()) {
        guideStop(guideBye);return 0;
    }
    NavPoint feet;
    memcpy(&feet,CAMPO(BYTE*,0x59c)+0x30,sizeof feet);
    if (escort.crossing && !guideStart(feet,land)) return 0;
    guideAdvance(feet);
    if (!guiding) guideFarewell();
    return 1;
}
