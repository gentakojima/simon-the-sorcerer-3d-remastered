/* 102. The guide owns the click route, never Simon's transform or story
   state. Only the two paths through the cliff may continue after a load. */
#include "guide_dialogue.h"

static struct {
    int destination,land,transfer,crossing,nearExit,legs,pending,departing;
    DWORD changed,flight,said,missing;
    NavPoint fairy,previous;
    const char *line;
} escort;

/* Some landmarks have no persistent script bit until Simon interacts.
   Remember a close view during play, never carry it into another save. */
static uint64_t guideVisited;
static void guideNotice(void) {
    static DWORD checked;
    if (!mundo || !juego || menu || libro || choosing || ahora-checked<120 ||
        hintChapter()!=2 || FLAG(512)!=6 || !CAMPO(BYTE*,0x59c)) return;
    checked=ahora;
    NavPoint feet;
    memcpy(&feet,CAMPO(BYTE*,0x59c)+0x30,sizeof feet);
    for (int i=GUIDE_BRIDGE;i<GUIDE_STOP_COUNT;i++) {
        const GuideStop *s=&guideStops[i];
        if (s->land!=FLAG(242) || (guideVisited&guideVisit(i)) ||
            fabsf(s->feet.z-feet.z)>65 || fabsf(s->feet.x-feet.x)>205 ||
            routeLength(feet,s->feet)>205) continue;
        FairyProjection p;
        NavPoint look={s->lookX,s->lookY,s->feet.z+20};
        if (fairyProjection(look,&p) && p.x>=0 && p.x<ancho && p.y>=0 && p.y<alto &&
            guideLand()==s->land) guideVisited|=guideVisit(i);
    }
}

static int fairyAdvice(void) {
    return fairyHints && hintChapter()>=2;
}
static int canCallFairy(void) {
    return (fairyGuide || fairyHints) && mundo && !menu && !libro && !choosing && !apuntando &&
           !drag.held && !skip.fast && playableScene() &&
           (!firstPersonInput() || (!guiding && fairyAdvice() &&
              crawlCamera(juego,CAMPO(BYTE*,0x294)) && !(GetAsyncKeyState(VK_TAB)&0x8000))) &&
           !CAMPO(BYTE,0x6cb) && CAMPO(BYTE*,0x59c) && CAMPO(BYTE*,0x5a0) &&
           CAMPO(BYTE*,0x294) && (fairyAdvice() || (fairyGuide && guideLand()));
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
    if (loading) guideVisited=0;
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
        !CAMPO(BYTE*,0x294) || (!fairyAdvice() && !guideLand())) return;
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
    if (guideText(escort.line,NULL)) drawSpeech();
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
    /* Continue looking down the broad path when the fine grid runs
       out. Waiting at each leg boundary would let Simon catch her. */
    NavPoint aim=feet;
    float look=274,travelled=0;
    int extra=guideTrail.length-guideTrail.index-1;
    for (int i=route.index;i<route.used+extra && travelled<look;i++) {
        NavPoint next=i<route.used?route.way[i]:
            guideTrail.points[guideTrail.index+1+i-route.used];
        float length=routeLength(aim,next);
        NavPoint delta=minusPoint(next,aim);
        if (length>look-travelled) next=offsetPoint(aim,delta,(look-travelled)/length);
        /* Ease up before disappearing around a corner, without pausing
           directly over the player's hat at every little bend. */
        if (i>route.index && look>168 && !clearChord(feet,next)) {
            look=168;
            if (travelled>=look) break;
            if (length>look-travelled) next=offsetPoint(aim,delta,(look-travelled)/length);
        }
        aim=next;travelled+=length;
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
    /* Drift to the side in open areas. Keep her over the path at gates
       and sample the hillside between distant nodes. */
    NavPoint across={c[9],c[10],0};
    for (int side=45;side>0;side-=15) {
        NavPoint p=offsetPoint(aim,across,side);
        if (clearChord(aim,p) && clearChord(feet,p)) {aim=p;break;}
    }
    int floor=cellAt(aim);
    if (floor>=0 && isfinite(nav->cell[floor].z)) aim.z=nav->cell[floor].z;
    aim.z=navClamp(aim.z,feet.z-48,feet.z+72)+23;
    float dt=navMin(100,ahora-escort.flight);
    escort.flight=ahora;
    escort.fairy=offsetPoint(escort.fairy,minusPoint(aim,escort.fairy),1-expf(-dt*.023f));
    drawGuideFairy(escort.fairy,1,1);
    if (escort.line && ahora-escort.said<1500 && guideText(escort.line,NULL)) drawSpeech();
}

static void guideFace(NavPoint feet,float x,float y) {
    float dx=x-feet.x,dy=y-feet.y;
    const float *m=(const float*)(CAMPO(BYTE*,0x5a0)+0x3c);
    turnTo(atan2f(m[4]*dx-m[1]*dy,-m[1]*dx-m[4]*dy),1);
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
        guideFace(feet,p.x,p.y);
        return;
    }
}
static void guideFinish(NavPoint feet,int nearby) {
    int stop=escort.destination;
    int bridge=stop==GUIDE_POLIGANIS && guideCityBridge();
    if (bridge) stop=GUIDE_BRIDGE;
    if (stop==GUIDE_PHONE) facePhone(feet);
    else {
        guideVisited|=guideVisit(stop);
        guideFace(feet,guideStops[stop].lookX,guideStops[stop].lookY);
    }
    if (nearby) {
        static unsigned quip;
        guideStop(guideNearby[quip++%(sizeof guideNearby/sizeof *guideNearby)]);
    } else guideStop(bridge?guideBridge:guideArrived);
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
        /* Proximity alone can mean the opposite side of a wall. Only
           shorten a direct first leg, never a transfer or the last leg
           of a longer trip. Don't promise to lead before this test. */
        if (escort.departing && !escort.transfer && (!next ||
            (next>0 && guideTrail.index+1==guideTrail.length &&
             routeLength(feet,guideTrail.goal)<130 && fabsf(feet.z-guideTrail.goal.z)<48 &&
             clearChord(feet,guideTrail.goal)))) {
            guideFinish(feet,1);return;
        }
        if (next<=0) {
            if (!next && !escort.transfer) guideFinish(feet,0);
            else guideStop(guideBlocked);
            return;
        }
        if (escort.departing) {escort.departing=0;guideMessage(guideFollow);}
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
    static int held,padHeld;
    if (!guiding) guideNotice();
    int summoned=teclaPulsada('G',&held);
    if (pad && teclaPulsada(VK_F8,&padHeld)) summoned=1;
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
        /* The gnome village is entered on all fours. Hints still work
           there, but walking routes must always start standing up. */
        int travel=fairyGuide && escort.land && !firstPersonInput();
        escort.destination=guideDialogue(escort.fairy,travel,fairyAdvice(),guideVisited);
        guideInterrupted=0;
        if (escort.destination<0) guideStop(guideBye);
        else if (guideStart(feet,escort.land)) escort.departing=1;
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
