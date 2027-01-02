/* 078. Keep the game in its own Map state. Read the current points every
   frame so scripts can hide landmarks, change a description or open a booth.
   No pointer into a script, map or save is retained across frames. */
#include "travel_layout.h"
typedef struct {
    TravelPoint points[TR_MAX];
    int count,focus,home,city,moving;
    WCHAR caption[96];
} TravelView;
typedef struct {
    Surf *base,*page;
    TravelLayout layout;
    TravelView displayed;
    int device,hot,buttons,pending;
    DWORD sent;
    RECT go,cancel;
} TravelScreen;
static TravelScreen travel;
static int travelEnabled;

static void endTravel(void) {
    if (!travelEnabled) return;
    *(BYTE*)0x690478=*(BYTE*)0x690479=0;
    if (travel.page) IDirectDrawSurface4_Release(travel.page);
    if (travel.base) IDirectDrawSurface4_Release(travel.base);
    travel=(TravelScreen){0};travelWheel=travelActive=0;
}

static int travelRead(BYTE *map,TravelView *v) {
    BYTE **points=*(BYTE***)(map+4),**end=*(BYTE***)(map+8);
    if (!points || !end || (DWORD)end<=(DWORD)points ||
        (DWORD)end-(DWORD)points>TR_MAX*sizeof(*points)) return 0;
    v->count=(int)(end-points);
    v->focus=v->home=-1;
    /* Both scripts begin with a fixed set of destinations. The map can be
       shown during a transition, when the chapter alone is ambiguous. */
    if (!points[0]) return 0;
    v->city=!_stricmp((const char*)points[0],"Inn");
    if (!v->city && _stricmp((const char*)points[0],"TEMPLEGROUNDS")) return 0;
    for (int i=0;i<v->count;i++) {
        BYTE *p=points[i];
        if (!p) return 0;
        TravelPoint *pin=&v->points[i];
        pin->kind=*(int*)(p+0x28);
        pin->u=*(float*)(p+0x20);
        pin->v=*(float*)(p+0x24);
        if (pin->kind<TR_HIDDEN || pin->kind>TR_LANDMARK ||
            !(pin->u>=0 && pin->u<=.98f && pin->v>=.02f && pin->v<=1)) return 0;
        travelPlace(&travel.layout,pin);
        if (pin->kind==TR_HIDDEN) continue;
        if (pin->u==*(float*)(map+0x44) && pin->v==*(float*)(map+0x48)) v->focus=i;
        if (pin->u==*(float*)(map+0x4c) && pin->v==*(float*)(map+0x50)) v->home=i;
    }
    int origin=travel.displayed.home;
    if (travelActive && v->city==travel.displayed.city && v->count==travel.displayed.count &&
        travelInMotion(v->points,v->count,origin,*(float*)(map+0x4c),*(float*)(map+0x50))) {
        v->moving=1;
        v->home=origin;
    }
    return v->home>=0 && v->focus>=0;
}
static void travelName(BYTE *map,TravelView *v) {
    const BYTE *p=(*(BYTE***)(map+4))[v->focus];
    const char *description=(const char*)p+0x2c;
    int n=0;
    while (n<80 && description[n]) n++;
    int size=MultiByteToWideChar(scriptEncoding(),0,description,n,v->caption,95);
    v->caption[size]=0;
    if (spanishRevision && size) reviseSpanish(v->caption,size,96);
    if (!size) localized(v->caption,96,travelAllowed(v->points[v->focus].kind)?
                         "Telephone box":"Point of interest");
}
static void travelFocus(BYTE *map,TravelView *v,int point) {
    if (point<0 || point>=v->count || v->points[point].kind==TR_HIDDEN) return;
    v->focus=point;
    /* Coordinates are compared for exact equality by IfMapPoint. Use the
       live floats verbatim, not rounded pixel coordinates. */
    *(float*)(map+0x44)=v->points[point].u;
    *(float*)(map+0x48)=v->points[point].v;
}

#include "travel_draw.h"

static int travelControls(BYTE *map,TravelView *v) {
    enum { CLICK=1, CANCEL=2, CYCLE=4 };
    POINT pt={px,py};
    int inside=gameCursor(&pt) &&
               pt.x>=0 && pt.x<ancho && pt.y>=0 && pt.y<alto;
    int moved=inside && (px!=pt.x || py!=pt.y);
    int left=!!(GetAsyncKeyState(VK_LBUTTON)&0x8000);
    int right=!!(GetAsyncKeyState(VK_RBUTTON)&0x8000);
    int cancel=(right && inside) || (GetAsyncKeyState(VK_ESCAPE)&0x8000) ||
        (GetAsyncKeyState(VK_BACK)&0x8000) ||
        ((GetAsyncKeyState(VK_LMENU)&0x8000) && !(GetAsyncKeyState(VK_F4)&0x8000));
    int down=(left?CLICK:0)|(cancel?CANCEL:0)|((GetAsyncKeyState(VK_TAB)&0x8000)?CYCLE:0);
    int press=travelActive?down&~travel.buttons:0;
    travel.buttons=down;
    pulsado=anterior=left;dere=derAnterior=right;
    if (inside) {px=pt.x;py=pt.y;}
    detectar(!!(GetAsyncKeyState(VK_ESCAPE)&0x8000));
    int pin=inside?travelHit(&travel.layout,v->points,v->count,px,py):-1;
    if (inside && (moved || press&CLICK || right || travelWheel)) dispositivo=RATON;
    int hot=0;
    if (inside && dispositivo==RATON) {
        if (PtInRect(&travel.go,pt)) hot=1;
        if (PtInRect(&travel.cancel,pt)) hot=2;
    }
    if (travel.pending && ahora-travel.sent>=650) travel.pending=0;
    if (!travel.pending) {
        if (travelActive && dispositivo==RATON && (moved || press&CLICK) && pin>=0)
            travelFocus(map,v,pin);
        int delta=(press&CYCLE)?(GetAsyncKeyState(VK_SHIFT)&0x8000?-1:1):0;
        if (abs(travelWheel)>=WHEEL_DELTA) {
            delta=travelWheel>0?-1:1;
            travelWheel+=delta*WHEEL_DELTA;
        }
        if (delta) travelFocus(map,v,travelCycle(v->points,v->count,v->focus,delta));
        int action=-1;
        if ((press&CANCEL) || (press&CLICK && hot==2)) action=v->home;
        else if (press&CLICK && (pin>=0 || (hot==1 && v->focus!=v->home))) action=v->focus;
        if (action>=0 && travelAllowed(v->points[action].kind)) {
            travel.pending=action+1;travel.sent=ahora;
        }
    }
    if (travel.pending && travel.pending<=v->count) travelFocus(map,v,travel.pending-1);
    if (hot==1 && (v->focus==v->home || !travelAllowed(v->points[v->focus].kind))) hot=0;
    return hot;
}
static int travelFrame(int foreground) {
    if (!travelEnabled) return 0;
    BYTE *map=CAMPO(BYTE*,0x2c44);
    if (!map || !map[0x14] || libro || CAMPO(BYTE,0x6c8)) {
        if (travelActive) endTravel();
        return 0;
    }
    TravelView view={0};
    travel.layout=travelLayout(ancho,alto);
    if (!travelRead(map,&view)) {endTravel();return 0;}
    if (travelActive && travel.displayed.city!=view.city) {
        endTravel();travel.layout=travelLayout(ancho,alto);
    }
    if (!travel.base && !travelPaper(view.city)) {endTravel();return 0;}
    mundo=menu=abierto=andando=panel=mantener=apuntando=0;
    alPulsar=focusWheel=sprint.pending=0;
    motion.device=0;peek=(CameraPeek){0};
    skip.down=0;skip.previous=1;
    if (canSkip) *(BYTE*)0x690460=0;
    memset(hasta,0,sizeof hasta);memset(necesarias,0,sizeof necesarias);emitir();
    if (!foreground || view.moving) {travel.buttons=7;travel.pending=travelWheel=0;}
    int hot=foreground && !view.moving?travelControls(map,&view):0;
    travelName(map,&view);
    if ((!travelActive || travel.device!=dispositivo || travel.hot!=hot ||
        memcmp(&view,&travel.displayed,sizeof view)) && !travelPaint(&view,hot)) {
        endTravel();return 0;
    }
    if (FAILED(ss.Blt(back,NULL,travel.page,NULL,DDBLT_WAIT,NULL))) {endTravel();return 0;}
    travelActive=1;
    *(BYTE*)0x690478=1;
    *(BYTE*)0x690479=travel.pending?128:0;
    if (view.moving) travelMarker(*(float*)(map+0x4c),*(float*)(map+0x50));
    else if (foreground && dispositivo==RATON) puntero();
    return 1;
}
