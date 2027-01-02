/* Mods 010 y 014. Las teclas se envían únicamente con el juego en primer plano. */
enum { TECLADO, XBOX, SONY, NINTENDO, GENERICO, RATON };
static int perfil, dispositivo, raton, ayuda, pad, panel, unidad, palX, palY;
static DWORD ahora, ultimoPad, alPulsar;
static int px, py, menu, abierto, mundo, pulsado, anterior, dere, derAnterior;
static int andando, corriendo, mantener, apuntando, runOnClick;
static int fairyGuide,fairyHints,callFairy,guiding,guideForward,guideInterrupted;
#include "sprint.h"
static SprintInput sprint;
static int sprintEnabled,mouseStride,sprintClick;
static float mouseRoom;
#include "camera_motion.h"
#include "analog.h"
#include "orbit.h"
#include "wall_slide.h"
static int wallSlide;
static Orbit orbit;
/* 090. The manual view lasts beyond button-up, including while Simon
   follows a route. Fixed and scripted shots still own their transforms. */
static struct { int held,moved,manual,x,y,originX,originY,hand;DWORD since; } drag;
static struct { int active,primed,x,y,originX,originY,exitPending; } sight;
static int mouseViewAvailable,eyePress;
static PlayerGait gait;
static int analogMovement;
#include "boulder.h"
static int slowerBoulder;
static int cameraControls,stickActive,stickReady,stickX,stickY,stickMode;
static int rightX,rightY,lookHeld;
static CameraMotion motion;
static float destinoX,destinoY;
static BYTE enviadas[256], necesarias[256];
static DWORD hasta[256];
static Surf *barra, *paleta, *cursor;
static DWORD color=0xff00ff;

static int limitar(int x,int a,int b) {return x<a?a:x>b?b:x;}
static int opcion(const char *nombre) {
    char v[16]={0};
    return GetEnvironmentVariableA(nombre,v,sizeof v)?atoi(v):0;
}
static void pulsar(int tecla) {hasta[tecla]=ahora+95;}
static void emitir(void) {
    for (int i=1;i<256;i++) {
        int activa=necesarias[i] || (hasta[i] && (LONG)(hasta[i]-ahora)>0);
        necesarias[i]=0;
        if (enviadas[i]==activa) continue;
        INPUT ev={0};
        ev.type=INPUT_KEYBOARD;
        ev.ki.wScan=MapVirtualKeyW(i,MAPVK_VK_TO_VSC);
        ev.ki.dwFlags=KEYEVENTF_SCANCODE|(activa?0:KEYEVENTF_KEYUP);
        if (i>=VK_LEFT && i<=VK_DOWN) ev.ki.dwFlags|=KEYEVENTF_EXTENDEDKEY;
        if (SendInput(1,&ev,sizeof ev)) enviadas[i]=(BYTE)activa;
    }
}

static int modelo(DWORD n,int layout) {
    if (layout>0 && layout<=GENERICO) return layout;
    typedef DWORD (WINAPI *Fn)(DWORD,DWORD,DWORD,XINPUT_CAPABILITIES_EX*);
    union { FARPROC direccion; Fn consulta; } ex;
    ex.direccion=GetProcAddress(GetModuleHandleA("xinput1_4.dll"),MAKEINTRESOURCEA(108));
    XINPUT_CAPABILITIES_EX datos={0};
    if (ex.consulta && !ex.consulta(1,n,0,&datos)) {
        if (datos.VendorId==0x054c) return SONY;
        if (datos.VendorId==0x057e) return NINTENDO;
        if (datos.VendorId==0x045e) return XBOX;
    }
    return GENERICO;
}
static int firstPersonInput(void) {
    return nativeDirections(&motion,CAMPO(BYTE,0x2fc) || inChakaraMode(juego),
                            CAMPO(BYTE*,0x294),CAMPO(BYTE*,0x4f0),CAMPO(BYTE*,0x50c));
}
static void detectar(int escapeDown) {
    static DWORD proximo;
    static int conectado=-1, tipo,ultimoPerfil=-1;
    XINPUT_STATE estado;
    stickMode=0;
    sprint.moving=0;
    rightX=rightY=0;
    lookHeld=1;
    if (pad && conectado<0 && (LONG)(ahora-proximo)>=0) {
        proximo=ahora+600;
        for (DWORD i=0;i<XUSER_MAX_COUNT;i++)
            if (!XInputGetState(i,&estado)) {conectado=i; ultimoPerfil=-1;break;}
    }
    if (conectado>=0) {
        if (ultimoPerfil!=perfil) {tipo=modelo(conectado,perfil);ultimoPerfil=perfil;}
        if (XInputGetState(conectado,&estado)) {
            conectado=-1;
            sprint.pad=sprint.armed=0;
            stickReady=stickActive=0;
            if (dispositivo!=RATON) dispositivo=TECLADO;
        } else {
            XINPUT_GAMEPAD *p=&estado.Gamepad;
            int x=!!(p->wButtons&XINPUT_GAMEPAD_DPAD_RIGHT)-!!(p->wButtons&XINPUT_GAMEPAD_DPAD_LEFT);
            int y=!!(p->wButtons&XINPUT_GAMEPAD_DPAD_UP)-!!(p->wButtons&XINPUT_GAMEPAD_DPAD_DOWN);
            int relative=cameraControls && !firstPersonInput();
            stickActive=relative && analogMovement?
                analogEngaged(p->sThumbLX,p->sThumbLY,stickActive):
                stickEngaged(p->sThumbLX,p->sThumbLY,stickActive);
            if (!x && !y && !stickActive) stickReady=1;
            rightX=p->sThumbRX;rightY=p->sThumbRY;
            lookHeld=p->bLeftTrigger>80;
            if (sprintEnabled)
                sprintButton(&sprint,!!(p->wButtons&XINPUT_GAMEPAD_LEFT_THUMB),
                             mundo && !lookHeld && !panel && !apuntando && !inChakaraMode(juego),
                             x || y || stickActive,p->bRightTrigger>80);
            if (relative && stickReady && !(p->wButtons&(XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_B)) &&
                !lookHeld) {
                if (x || y) {stickMode=MOVE_DPAD;stickX=x;stickY=y;}
                else if (stickActive) {stickMode=MOVE_STICK;stickX=p->sThumbLX;stickY=p->sThumbLY;}
            }
            if (stickMode || p->wButtons || p->bLeftTrigger>80 || p->bRightTrigger>80 ||
                abs(p->sThumbLX)>14500 || abs(p->sThumbLY)>14500 ||
                abs(p->sThumbRX)>14500 || abs(p->sThumbRY)>14500 ||
                (freeCamera && relative && orbitInput(rightX,rightY))) {
                ultimoPad=ahora;
                if (guiding) guideInterrupted=1;
                dispositivo=tipo;
                andando=panel=mantener=apuntando=0;
                return;
            }
        }
    }
    if (ahora-ultimoPad<150) return;
    const unsigned char keys[]={VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_SPACE,VK_RETURN,
        VK_ESCAPE,VK_LCONTROL,VK_LMENU,VK_TAB,VK_BACK,VK_LSHIFT,'C','X','Z','Y','N'};
    for (unsigned i=0;i<sizeof keys;i++) {
        int k=keys[i];
        /* Escape also closes the popup. Use the same sample as its edge
           detector so a late press cannot close it and then open Saves. */
        if (!enviadas[k] && (k==VK_ESCAPE?escapeDown:(GetAsyncKeyState(k)&0x8000))) {
            dispositivo=TECLADO;
            if (guiding) guideInterrupted=1;
            andando=panel=mantener=apuntando=0;
            break;
        }
    }
}

/* Use the rendered view to resolve the visible surface before
   considering a flat-plane fallback. */
#include "pathfinding.h"
#include "guide_places.h"
#include "guide_path.h"
static DWORD inicio, progreso,turnTick;
static int fastTurn;
/* Mod 032. Only the mouse's autopilot controls yaw here. Use the same
   update as the game when it turns Simon towards a point. No global
   speed or camera settings change, and movement still uses collisions. */
static float turnTo(float angle,int following) {
    DWORD elapsed=ahora-turnTick;
    turnTick=ahora;
    if (!isfinite(angle) || !isfinite(CAMPO(float,0x27f8))) return angle;
    float limit=.007854f*min(80u,elapsed); /* 450 degrees per second */
    /* A moving route already has its angular limit from bendSteer. */
    float step=following?angle:fmaxf(-limit,fminf(limit,angle));
    if (fabsf(angle)<.012f || !step) return angle;
    CAMPO(float,0x27f8)=remainderf(CAMPO(float,0x27f8)-step,6.283185307f);
    ((void (__attribute__((thiscall)) *)(BYTE*))0x474930)(juego);
    return angle-step;
}
static float ultimoX,ultimoY;
static int crossThreshold;
static int getCutTrigger(const char *name,NavPoint *p) {
    BYTE *(__attribute__((thiscall)) *find)(BYTE*,const char*)=(void*)0x411540;
    BYTE *node=find(juego,name);
    if (!node || *(DWORD*)node!=0x5bba70) return 0;
    BYTE *world=*(BYTE**)(node+0x10);
    if (!world) return 0;
    memcpy(p,world+8,sizeof(*p));
    return navFinite(*p);
}
static void startWalking(float *p,int correr) {
    ultimoX=p[0];ultimoY=p[1];
    inicio=progreso=ahora;
    turnTick=ahora-16;
    andando=1;
    corriendo=correr;
}
static void caminar(int x,int y,int correr) {
    BYTE *cam=CAMPO(BYTE*,0x294), *simon=CAMPO(BYTE*,0x59c);
    if (!cam || !simon || !mundo) return;
    float basis[12];
    const float *c=viewBasis(juego,cam,basis),*fr=(float*)(cam+0x160);
    float *p=(float*)(simon+0x30);
    float dir[3];
    screenRay(dir,c,fr,*(float*)(cam+0xc0),(float)x/ancho,(float)y/alto);
    route.attempts=route.turning=0;route.zone=FLAG(512);
    route.target=(NavTarget){0};
    route.goal=(NavPoint){p[0],p[1],p[2]};
    cameraGate.valid=crossThreshold && usePaths && doorways && route.zone==5 &&
        getCutTrigger("Z1R1TRIG7A",&cameraGate.a) && getCutTrigger("Z1R1TRIG7B",&cameraGate.b);
    cameraGate.eyeValid=crossThreshold && usePaths && doorways && route.zone==5 &&
        getCutTrigger("Z1R4TRIG3A",&cameraGate.eye);
    EdgeClick edge={0};
    const char *shot=*(const char**)(cam+8);
    cameraGate.trailing=route.zone==5 && shot && !strcmp(shot,"ShoulderCam");
    int adjusted=0,faith=0;
    if (usePaths && longRoutes && route.zone==5 && shot) {
        const char *exitName=corridorExit(shot,x,y,ancho,alto);
        if (exitName && getCutTrigger(exitName,&route.goal)) {
            route.goal.x+=170;
            adjusted=1;
        } else if (corridorShot(shot)) edge=corridorClick(c,x,y,ancho,alto);
        else if (doorways && crossThreshold && !strcmp(shot,"Z1ALCOVECAM"))
            adjusted=alcoveClick(&route.goal,c,dir);
        else if (p[0]>=280 && p[0]<=1675 && fabsf(p[2]+2094.63f)<32 &&
                 (!strcmp(shot,"Z1R3CAM1") || !strcmp(shot,"Z1R3CAM2") ||
                  !strcmp(shot,"GlidingCam")) && guideRegistryHas(CAMPO(BYTE*,0x610),"Z1R3SPECIALFLOOR")) {
            faith=1;
            adjusted=faithClick(&route.goal,c,dir);
        }
    }
    int result=adjusted?planRoute(p,NULL,NULL,(EdgeClick){0}):planRoute(p,c,dir,edge);
    if (!result || (faith && result<0)) {andando=0;return;}
    /* Jogging and sprinting into the invisible boundary trigger an
       immediate fall. Walk the crossing, but allow running on dry land. */
    if (faith && navMin(p[0],route.goal.x)<1380 && navMax(p[0],route.goal.x)>580) correr=0;
    if (result>0) {destinoX=route.way[0].x;destinoY=route.way[0].y;}
    else if (usePaths) {
        if (!nav || !nav->pick.hit[FLOOR_MESH].t) return;
        destinoX=nav->pick.hit[FLOOR_MESH].point.x;
        destinoY=nav->pick.hit[FLOOR_MESH].point.y;
    } else {
        if (fabsf(dir[2])<.001f) return;
        float t=(p[2]-c[2])/dir[2];
        if (t<=0 || !isfinite(t)) return;
        destinoX=c[0]+dir[0]*t;destinoY=c[1]+dir[1]*t;
    }
    startWalking(p,correr);
}
static void avanzar(void) {
    BYTE *simon=CAMPO(BYTE*,0x59c), *cuerpo=CAMPO(BYTE*,0x5a0);
    if (!mundo || !simon || !cuerpo || ahora-inicio>(longRoutes?75000u:16000u) || ahora-progreso>2200) {
        andando=0;return;
    }
    float *p=(float*)(simon+0x30), *m=(float*)(cuerpo+0x3c);
    float dx=destinoX-p[0], dy=destinoY-p[1];
    float distancia=hypotf(dx,dy);
    if (route.zone!=FLAG(512) || !isfinite(distancia)) {andando=0;return;}
    NavPoint feet={p[0],p[1],p[2]};
    while (!route.turning && (distancia<=(route.index+1<route.used?10.f:13.f) || passedBend(feet))) {
        if (++route.index>=route.used) {
            if (!faceTargets || !route.target.face) {andando=0;return;}
            route.turning=1;progreso=ahora;
            break;
        }
        destinoX=route.way[route.index].x;destinoY=route.way[route.index].y;
        dx=destinoX-p[0];dy=destinoY-p[1];distancia=hypotf(dx,dy);
        route.best=1.e8f;route.changed=ahora;
    }
    if (route.turning) {
        /* Use the actual stopping point, not the last waypoint. Decelerating
           or changing cameras can otherwise leave Simon facing the corner. */
        dx=route.target.focus.x-p[0];dy=route.target.focus.y-p[1];
        float angle=atan2f(m[4]*dx-m[1]*dy,-m[1]*dx-m[4]*dy);
        if (hypotf(dx,dy)<2 || fabsf(angle)<.045f) andando=0;
        else if (fastTurn) turnTo(angle,0);
        else necesarias[angle>0?VK_LEFT:VK_RIGHT]=1;
        return;
    }
    if (hypotf(p[0]-ultimoX,p[1]-ultimoY)>3) {
        ultimoX=p[0];ultimoY=p[1];progreso=ahora;
    }
    if (route.curved && route.index+1<route.used) {
        NavPoint aim=routeAim(feet,distancia,corriendo);
        dx=aim.x-p[0];dy=aim.y-p[1];
    }
    float angulo=atan2f(m[4]*dx-m[1]*dy,-m[1]*dx-m[4]*dy);
    if (usePaths && route.used) {
        if (distancia<route.best-3 || fabsf(angulo)>.5f) {
            route.best=distancia;route.changed=ahora;
        } else if (ahora-route.changed>670 && route.attempts<3) {
            /* A moving character or a door may now block a previously
               valid segment. Replan from Simon's actual position. */
            float reach=37.f/navMax(1.f,hypotf(dx,dy));
            route.blocks[route.attempts++]=(NavPoint){p[0]+reach*dx,p[1]+reach*dy,p[2]+30};
            if (planRoute(p,NULL,NULL,(EdgeClick){0})<=0) {andando=0;return;}
            destinoX=route.way[0].x;destinoY=route.way[0].y;
            progreso=ahora;
            return;
        }
    }
    if ((guiding || (fastTurn && dispositivo==RATON)) && !CAMPO(BYTE,0x6c9) && !CAMPO(BYTE,0x2b08)) {
        int following=route.curved && (guiding?guideForward:enviadas[VK_UP]);
        if (following)
            angulo=bendSteer(feet,-m[1],-m[4],angulo,ahora-turnTick,CAMPO(BYTE,0x2e8),
                            analogMovement && corriendo && !CAMPO(BYTE,0x2fc));
        angulo=turnTo(angulo,following);
    } else if (fabsf(angulo)>.10f) necesarias[angulo>0?VK_LEFT:VK_RIGHT]=1;
    if (fabsf(angulo)<(route.used?.28f:.42f)) {
        necesarias[VK_UP]=1;
        /* Shift is the game's WALK modifier. Keep it through every
           waypoint, including short segments and the final approach. */
        if (!corriendo) necesarias[VK_LSHIFT]=1;
        mouseStride=sprintStride(corriendo,distancia);
        mouseRoom=distancia;
    }
}
static Surf *lienzo(int w,int h) {
    DDSURFACEDESC2 ds={0};
    ds.dwSize=sizeof ds;
    ds.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
    ds.dwWidth=w;ds.dwHeight=h;
    ds.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN;
    Surf *s=NULL;
    dd4.CreateSurface(driver,&ds,&s,NULL);
    return s;
}
static int hatCursor,litHat;
static int drawHatCursor(void);
static void puntero(void) {
    if (hatCursor && drawHatCursor()) return;
    int l=unidad;
    if (!cursor) {
        BYTE plano[4][1024];
        FILE *f=fopen("Icons/mouse.rgba","rb");
        if (!f) return;
        /* SGI RGBA sin compresión, por canales, origen inferior izquierdo. */
        int ok=fseek(f,512,SEEK_SET)==0 && fread(plano,1,sizeof plano,f)==sizeof plano;
        fclose(f);
        if (!ok || !(cursor=lienzo(l,l))) return;
        DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
        if (FAILED(IDirectDrawSurface4_Lock(cursor,NULL,&ds,DDLOCK_WAIT,NULL))) return;
        if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int y=0;y<l;y++) {
            DWORD *fila=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
            for (int x=0;x<l;x++) {
                int i=(31-y*32/l)*32+x*32/l;
                fila[x]=plano[3][i]<96?color:RGB(plano[2][i],plano[1][i],plano[0][i]);
            }
        }
        IDirectDrawSurface4_Unlock(cursor,NULL);
        DDCOLORKEY k={color,color};
        IDirectDrawSurface4_SetColorKey(cursor,DDCKEY_SRCBLT,&k);
    }
    RECT t={0,0,min(l,ancho-px),min(l,alto-py)},r={px,py,px+t.right,py+t.bottom};
    if (t.right>0 && t.bottom>0) ss.Blt(back,&r,cursor,&t,DDBLT_KEYSRC|DDBLT_WAIT,NULL);
}

static const char *leyenda(void) {
    static const char *jugar[]={
        "Arrows  Move    Enter  Action    X  Examine    Alt  Use    C  Item    Tab  Look    Shift  Walk    Z  Crouch    Space  Book",
        "Xbox    A  Action    X  Examine    B  Use    LB/RB  Items    LT  Look    RT  Walk    RS  Crouch    Y  Book",
        "PlayStation    Cross  Action    Square  Examine    Circle  Use    L1/R1  Items    L2  Look    R2  Walk    R3  Crouch    Triangle  Book",
        "Nintendo    B  Action    Y  Examine    A  Use    L/R  Items    ZL  Look    ZR  Walk    R3  Crouch    X  Book",
        "Gamepad    A  Action    X  Examine    B  Use    LB/RB  Items    LT  Look    RT  Walk    R3  Crouch    Y  Book"};
    static const char *navegar[]={
        "Arrows  Choose     Enter  Confirm     Space  Book     Esc  Back     Backspace  Advance",
        "Xbox     D-pad  Choose     A  Confirm     Y  Book     Menu  Back     View  Advance",
        "PlayStation     D-pad  Choose     Cross  Confirm     Triangle  Book     Options  Back     Create  Advance",
        "Nintendo     D-pad  Choose     B  Confirm     X  Book     +  Back     −  Advance",
        "Gamepad     D-pad  Choose     A  Confirm     Y  Book     Start  Back     Back  Advance"};
    if (dispositivo==RATON) {
        if (menu && !CAMPO(BYTE,0x6ed)) return "Click  Show menu";
        if (abierto) return "Click  Choose";
        if (!mundo) return "Click  Choose      Right click  Controls";
        if (apuntando) return "Move the mouse to look around      Click to stop";
        if (mouseCamera) return mouseViewAvailable?"Click  Move     Hold left  Actions     Right drag  Camera":
                                                 "Click  Move     Hold left  Actions";
        if (andando) return "Click  New destination      Right click  Stop / Actions";
        return runOnClick?"Click  Run     Double click  Walk     Hold or right click  Actions":
                          "Click  Walk     Double click  Run     Hold or right click  Actions";
    }
    return (mundo?jugar:navegar)[dispositivo];
}

#include "strings.inc"
static int langIndex;
static const char *translated(const char *text) {
    if (langIndex) for (size_t i=0;i<sizeof catalog/sizeof catalog[0];i++)
        if (!strcmp(text,catalog[i][0])) return catalog[i][langIndex];
    return text;
}
static void localized(WCHAR *out,int n,const char *s) {
    if (!MultiByteToWideChar(CP_UTF8,0,translated(s),-1,out,n)) out[0]=0;
}
static UINT scriptEncoding(void) {
    return langIndex==6?1251:langIndex==5?1250:1252;
}
static void rotulo(HDC dc,RECT caja,const char *s,int altoTexto,COLORREF tinta) {
    WCHAR texto[256];
    localized(texto,256,s);
    int h=altoTexto;
    for (;;) {
        HFONT fuente=CreateFontW(-h,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Tahoma");
        HGDIOBJ viejo=SelectObject(dc,fuente);
        SIZE medida;
        GetTextExtentPoint32W(dc,texto,lstrlenW(texto),&medida);
        int cabe=medida.cx<=caja.right-caja.left-8 || h<=9;
        if (cabe) {
            SetBkMode(dc,TRANSPARENT);SetTextColor(dc,tinta);
            DrawTextW(dc,texto,-1,&caja,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        }
        SelectObject(dc,viejo);DeleteObject(fuente);
        if (cabe) break;
        h--;
    }
}
static void fondo(HDC dc,RECT r,COLORREF colorFondo) {
    HBRUSH b=CreateSolidBrush(colorFondo);FillRect(dc,&r,b);DeleteObject(b);
}
static void indicadores(void) {
    static const char *ultimo;
    const char *s=leyenda();
    int w=min(ancho,unidad*35);
    if (!barra) barra=lienzo(w,unidad);
    if (!barra) return;
    if (ultimo!=s) {
        HDC dc;
        if (FAILED(IDirectDrawSurface4_GetDC(barra,&dc))) return;
        fondo(dc,(RECT){0,0,w,unidad},RGB(22,18,33));
        fondo(dc,(RECT){0,0,w,2},RGB(204,157,72));
        rotulo(dc,(RECT){5,1,w-5,unidad},s,unidad/2,RGB(255,235,194));
        IDirectDrawSurface4_ReleaseDC(barra,dc);
        ultimo=s;
    }
    int x=(ancho-w)/2;
    RECT r={x,alto-unidad,x+w,alto};
    ss.Blt(back,&r,barra,NULL,DDBLT_WAIT,NULL);
}

enum { CERRAR=256, MIRAR, ANTERIOR, CORRER };
#include "action_layout.h"
static int compactActions,actionDrag,actionDirty,menuPress,menuChoice;
static int objectActions;
static int hudInventory,hudExamine,hudHover,focusCount;
static ActionLayout popup;
static int pointerVerb;
static int boundVerbs(void);
static int canCallFairy(void);
static void requestAction(int action,int speed);
static int actionMenu(void) {return compactActions && (panel==1 || panel==3);}
static void dismissActions(void) {
    panel=actionDrag=eyePress=menuPress=0;
    alPulsar=0;
    *(BYTE*)0x67c4ed=0;
}
static int usableItem(void) {return !CAMPO(BYTE,0x2fc) && CAMPO(BYTE*,0x28c8)!=NULL;}
static void drawActions(void);
typedef struct { const char *texto; int tecla; } Accion;
static const Accion acciones[]={
    {"Action",VK_RETURN},{"Examine",'X'},{"Use",VK_LMENU},{"Book",VK_SPACE},
    {"Previous",ANTERIOR},{"Item +",'C'},{"Crouch",'Z'},{"Look",MIRAR},
    {"Turn left",VK_LEFT},{"Forward",VK_UP},{"Turn right",VK_RIGHT},{"Run",CORRER},
    {"Confirm",VK_LCONTROL},{"Back up",VK_DOWN},{"Skip line",VK_BACK},{"Menu",VK_ESCAPE},
    {"Yes",'Y'},{"No",'N'},{"Close",CERRAR}};
enum { PALETTE_COUNT=sizeof acciones/sizeof acciones[0],PALETTE_ROWS=(PALETTE_COUNT+3)/4 };
static int columnas(int row) {return min(4,PALETTE_COUNT-4*row);}
static int anchoPaleta(void) {return min(ancho,unidad*13);}
static void abrir(int n) {
    panel=n;
    andando=mantener=apuntando=0;
    if (actionMenu()) {
        int verbs=n==1?boundVerbs():0;
        if (n==1 && canCallFairy()) {
            if (!verbs && canOfferActions(objectActions,0,focusCount)) verbs=VERB_ACTION|VERB_EXAMINE;
            if (verbs && usableItem()) verbs|=VERB_USE;
            popup=verbLayout(ancho,alto,px,py,verbs|VERB_FAIRY);
        } else popup=verbs?verbLayout(ancho,alto,px,py,verbs|(usableItem()?VERB_USE:0)):
                           actionLayout(ancho,alto,px,py,n==3,usableItem());
        menuPress=0;
        actionDrag=dere?2:pulsado?1:0;
        actionDirty=1;
        return;
    }
    palX=limitar(px-anchoPaleta()/2,0,ancho-anchoPaleta());
    palY=limitar(py-unidad*PALETTE_ROWS/2,0,alto-(PALETTE_ROWS+1)*unidad);
}
static int casilla(void) {
    if (actionMenu()) return actionHit(&popup,px,py);
    int x=px-palX, y=py-palY;
    if (x<0 || y<0 || x>=anchoPaleta() || y>=PALETTE_ROWS*unidad) return -1;
    return y/unidad*4+x*columnas(y/unidad)/anchoPaleta();
}
static void dibujarPanel(void) {
    if (actionMenu()) {drawActions();return;}
    static int previo=-1;
    int w=anchoPaleta(), h=PALETTE_ROWS*unidad, i=casilla();
    int codigo=panel*100+i;
    if (!paleta) paleta=lienzo(w,h);
    if (!paleta) return;
    if (codigo!=previo) {
        HDC dc;
        if (FAILED(IDirectDrawSurface4_GetDC(paleta,&dc))) return;
        fondo(dc,(RECT){0,0,w,h},RGB(174,132,67));
        for (int k=0;k<PALETTE_COUNT;k++) {
            int x=k%4,y=k/4,cols=columnas(y);
            RECT r={x*w/cols+1,y*unidad+1,(x+1)*w/cols-1,(y+1)*unidad-1};
            fondo(dc,r,k==i?RGB(122,62,41):RGB(32,25,48));
            rotulo(dc,r,acciones[k].texto,unidad*43/100,RGB(255,235,194));
        }
        IDirectDrawSurface4_ReleaseDC(paleta,dc);
        previo=codigo;
    }
    RECT dst={palX,palY,palX+w,palY+h}, src={0,0,w,h};
    ss.Blt(back,&dst,paleta,&src,DDBLT_WAIT,NULL);
}
static void elegir(int i) {
    if (i<0) {dismissActions();return;}
    if (actionMenu()) {
        int targeted=panel==1 && boundVerbs();
        dismissActions();
        if (i==ACT_FAIRY) callFairy=canCallFairy();
        else if (targeted) requestAction(i,runOnClick);
        else if (i==ACT_INTERACT) pulsar(VK_RETURN);
        else if (i==ACT_EXAMINE) pulsar('X');
        else if (i==ACT_USE && usableItem()) pulsar(VK_LMENU);
        else if (i==ACT_LOOK) apuntando=2;
        else if (i==ACT_CROUCH) pulsar('Z');
        return;
    }
    int t=acciones[i].tecla;
    panel=0;
    if (t==MIRAR) apuntando=1;
    if (t==ANTERIOR) {pulsar(VK_LSHIFT);pulsar('C');}
    if (t==CORRER) {mantener=VK_UP;corriendo=1;}
    if (t<256) {
        pulsar(t);
        if ((t>=VK_LEFT && t<=VK_DOWN) || t=='Z') {mantener=t;corriendo=0;}
    }
}

static int escLibro, fijo, textos, ampliado;
#include "overlay.h"
#include "dialogue.h"
#include "menu.h"
#include "pointer.h"
static int historyEnabled;
static BYTE *messageOwner;
static void markSkipped(void);
static void showHistory(void);
static int historyDown(void);
#include "hint_state.h"
#include "control_progress.h"
#include "hints.h"
#include "skip.h"
#include "credits.h"
#include "loading.h"
#include "fps.h"
static int compactHints;
#include "tabs.h"
#include "hud_input.h"
#include "object_actions.h"
static int boundVerbs(void) {return pressedObject.verbs;}
#include "eye_camera.h"

/* Find just the rolling path in the current scene's animation list.
   Save files retain the normal script and models. Never carry a pointer
   across a load or alter the clock used by Simon, the camera or audio. */
static void templeBoulder(void) {
    static BoulderClock clock;
    if (!slowerBoulder || FLAG(512)!=5 || libro || CAMPO(BYTE,0x6c8)) {
        clock=(BoulderClock){0};
        return;
    }
    BYTE **entry=(BYTE**)(juego+0x25ec);
    for (int i=0;entry && i<512;i++,entry=(BYTE**)entry[1]) {
        BYTE *a=entry[0];
        if (!a || !a[0x3c] || *(int*)(a+0x40)!=2 ||
            *(float*)(a+0x50)!=0 || *(float*)(a+0x54)!=BOULDER_END) continue;
        BYTE *node=*(BYTE**)(a+0x38);
        if (!node || *(DWORD*)node!=0x5bd4f0) continue;
        const char *name=*(char**)(node+8);
        if (!name || stricmp(name,"Z1C2DUMMNY")) continue;
        float *start=(float*)(a+0x48);
        *start=boulderStart(&clock,*start,CAMPO(float,0x2cc));
        return;
    }
    clock=(BoulderClock){0};
}

/* The boulder cut switches from a fixed camera to a shoulder camera
   facing the other way. Retain the previous basis only while the same
   physical input stays down. A release during the movie must count. */
static int heldScan(DWORD scan) {
    if (!scan || scan>=256) return 0;
    UINT key=MapVirtualKeyW(scan<128?scan:0xe000|(scan&127),MAPVK_VSC_TO_VK_EX);
    return key && (GetAsyncKeyState(key)&0x8000);
}
static int keepTrapDirection(void) {
    if (!motion.device || motion.zone!=5 || FLAG(512)!=5 || libro ||
        CAMPO(BYTE,0x6c8) || CAMPO(BYTE,0x634) || ahora-motion.last>200) return 0;
    /* Z1C2TRIG2A uses this fixed camera throughout the cut. The scene
       owns the camera, so resolve its identity again after each load. */
    BYTE *(__attribute__((thiscall)) *find)(BYTE*,const char*)=(void*)0x411540;
    BYTE *camera=CAMPO(BYTE*,0x294);
    if (!camera || camera!=find(juego,"Z1C2CAM2S")) return 0;
    if (stickMode) return sameGesture(&motion,stickMode,stickX,stickY);
    const DWORD *mainKeys=(const DWORD*)(juego+0x724),*alt=(const DWORD*)(juego+0x758);
    int held[4];
    for (int j=0;j<4;j++) held[j]=heldScan(mainKeys[j]) || heldScan(alt[j]);
    return sameGesture(&motion,MOVE_KEYS,held[3]-held[2],held[0]-held[1]);
}

/* Only take over the player-follow camera in the outdoor world.
   The same node also tracks ladders and the scripted temple chase. */
static int outdoorScene(BYTE *game,BYTE *cam) {
    if (game!=juego || !game || !cam ||
        cam!=CAMPO(BYTE*,0x4ec) || FLAG(512)!=6 || !CAMPO(BYTE*,0x59c) ||
        !CAMPO(BYTE*,0x5a0) || CAMPO(BYTE*,0x508)!=CAMPO(BYTE*,0x5a0) ||
        !mundo || !playableScene() || CAMPO(BYTE,0x6cb) || CAMPO(BYTE,0x2fc) ||
        menu || libro || choosing || apuntando || skip.fast || inChakaraMode(game) ||
        loadingFrame() || (GetAsyncKeyState(VK_TAB)&0x8000) ||
        GetForegroundWindow()!=*(HWND*)0x68f1c8) return 0;
    BYTE *driver=*(BYTE**)(cam+0xc);
    return driver && *(WORD*)(driver+0x34)==1;
}
static int outdoorCamera(BYTE *game,BYTE *cam) {
    return (guiding || drag.manual || (freeCamera && cameraControls && pad && !lookHeld &&
            !panel && !andando)) && outdoorScene(game,cam);
}
static int outdoorCollisions(OrbitFan *fan) {
    SceneGeometry scene={.face=orbitFace,.context=fan};
    visitRegistry(&scene,CAMPO(BYTE*,0x60c),WALL_MESH);
    visitRegistry(&scene,CAMPO(BYTE*,0x608),ORBIT_BODY_WALL);
    visitRegistry(&scene,CAMPO(BYTE*,0x610),FLOOR_MESH);
    return !scene.exhausted;
}
static int placeOutdoorView(BYTE *game,BYTE *cam,float *transform) {
    if (!orbit.active || !outdoorCamera(game,cam)) return 0;
    NavPoint feet;
    memcpy(&feet,CAMPO(BYTE*,0x59c)+0x30,sizeof feet);
    if (orbitPlace(&orbit,feet,CAMPO(BYTE,0x2fc),outdoorCollisions,transform)) return 1;
    orbit.active=0;
    return 0;
}

/* Match both the first frame and loop length from Simon's live motion
   table. Leave entry, stop, crouch, interaction and scripted clips alone. */
static int activeGait(void) {
    float first=CAMPO(float,0x30c);
    int period=CAMPO(int,0x314);
    if (period<=0) return GAIT_OTHER;
    if (first==CAMPO(float,0x31c) && period==CAMPO(int,0x324)) return GAIT_WALK;
    if (first==CAMPO(float,0x34c) && period==CAMPO(int,0x354)) return GAIT_RUN;
    if (first==CAMPO(float,0x3e4) && period==CAMPO(int,0x3ec)) return GAIT_SPRINT;
    return GAIT_OTHER;
}

static int matchStride(int clip) {
    int next=gait.running?GAIT_RUN:GAIT_WALK;
    BYTE *tracks=CAMPO(BYTE*,0x620);
    if (clip==next || (clip!=GAIT_WALK && clip!=GAIT_RUN) ||
        !tracks || gait.clip!=clip || CAMPO(float,0x2cc)-gait.tick>600.f ||
        CAMPO(float,0x2cc)<gait.tick || CAMPO(BYTE,0x2e8) ||
        !!CAMPO(BYTE,0x2e7)!=(clip==GAIT_RUN)) return clip;
    int offset=gait.running?0x34c:0x31c;
    float first=CAMPO(float,offset),end=CAMPO(float,offset+4);
    int length=CAMPO(int,offset+8);
    if (!(first>0 && first<end && end<1.e7f) || end-first!=length) return clip;
    int frame=gaitFrame(CAMPO(int,0x308),(int)CAMPO(float,0x30c),CAMPO(int,0x314),
                        (int)first,length);
    if (frame<0) return clip;
    /* Use the game's loop setter. Move the previous frame and the
       start tick together, so no distance is added across the cut. */
    ((void (__attribute__((thiscall)) *)(BYTE*,float,float))0x404160)(tracks,first,end);
    CAMPO(BYTE,0x2e7)=(BYTE)gait.running;
    CAMPO(float,0x30c)=first;
    CAMPO(int,0x314)=length;
    CAMPO(int,0x308)=frame;
    CAMPO(float,0x304)=gait.tick-frame;
    gait.clip=next;
    gait.carry=0;
    return next;
}

/* 083. The same stride clock drives all player input. Only the analog
   stick selects a gait itself. Digital movement keeps the engine's
   walk modifier and native transitions in both control schemes. */
static void playerStride(PlayerGait previous,BYTE *walk,int stick,int mouse) {
    if (!analogMovement || !walk || CAMPO(BYTE,0x2fc)) return;
    /* A trigger and a digital direction can arrive in the same frame,
       before the controller helper has sent the walk key. */
    if (sprint.moving && sprint.walk && dispositivo>=XBOX && dispositivo<=GENERICO) *walk=1;
    int forced=*walk || CAMPO(BYTE,0x300);
    int clip=activeGait();
    float rate;
    if (stick) {
        gait=previous;
        float speed=stickSpeed(&gait,stickX,stickY,forced);
        *walk=(BYTE)!gait.running;
        if (*walk) CAMPO(BYTE,0x2f7)=0;
        clip=matchStride(clip);
        rate=gaitRate(clip,speed,forced);
    } else {
        rate=digitalRate(clip,forced,mouse,mouseRoom);
        if (rate==1.f) return;
        gait=previous;
        gait.running=1;
    }
    CAMPO(float,0x304)=gaitStart(&gait,CAMPO(float,0x2cc),CAMPO(float,0x304),clip,rate);
}

static WallGlide glide;
static int steerWalls(float *dx,float *dy,WallGlide last,int walking) {
    BYTE *node=CAMPO(BYTE*,0x59c);
    if (!wallSlide || !node || CAMPO(BYTE,0x2fc) || CAMPO(BYTE,0x6cb)) return SLIDE_CLEAR;
    NavPoint feet;
    memcpy(&feet,node+0x30,sizeof feet);
    if (!navFinite(feet)) return SLIDE_CLEAR;
    float elapsed=CAMPO(float,0x2cc)-CAMPO(float,0x2c4);
    int runningFast=CAMPO(BYTE,0x2f7) || CAMPO(BYTE,0x2e8);
    float rate=1.f;
    if (analogMovement && !walking && !CAMPO(BYTE,0x300)) {
        int clip=runningFast?GAIT_SPRINT:GAIT_RUN;
        if (cameraControls && stickMode==MOVE_STICK && !sprint.walk)
            rate=gaitRate(clip,stickPace(hypotf((float)stickX,(float)stickY)),0);
        else rate=digitalRate(clip,0,0,0);
    }
    WallProbe probe=wallProbe(feet,*dx,*dy,elapsed,runningFast,rate);
    wallFollow(&probe,last);
    SceneGeometry scene={.face=wallFace,.context=&probe};
    visitRegistry(&scene,CAMPO(BYTE*,0x608),WALL_MESH);
    int result=scene.exhausted?SLIDE_CLEAR:wallDirection(&probe,dx,dy);
    if (result==SLIDE_STEER) glide=(WallGlide){probe.dx,probe.dy,*dx,*dy};
    return result;
}
static void turnPlayer(BYTE *game,float step) {
    if (!isfinite(step) || !isfinite(CAMPO(float,0x27f8)) || fabsf(step)<.0001f) return;
    CAMPO(float,0x27f8)=remainderf(CAMPO(float,0x27f8)-step,6.283185307f);
    ((void (__attribute__((thiscall)) *)(BYTE*))0x474930)(game);
}

/* 056. The original game has already read its DirectInput buffer and
   checked that walking is allowed. Only modify this frame's private copy
   of the four movement keys. No OS key events or rebinding are needed. */
static void WINAPI controllerMovement(BYTE *keys,BYTE *game,BYTE *walk) {
    PlayerGait last=gait;
    WallGlide previous=glide;
    glide=(WallGlide){0};
    gait=(PlayerGait){0};
    /* SimonPadPlus already sends tank directions for the stick and
       D-pad. Preserve those and the keyboard's original scan codes.
       Recheck here because the pose may have changed since detectar. */
    if (game && game==juego && firstPersonInput()) return;
    /* A guide step lives only in this frame's input buffer. Physical
       presses, including Up, remain distinguishable from the autopilot. */
    if (guiding && game && game==juego && mundo && playableScene() &&
        !libro && GetForegroundWindow()==*(HWND*)0x68f1c8) {
        const DWORD *mainKeys=(const DWORD*)(game+0x724),*alt=(const DWORD*)(game+0x758);
        for (int i=0;i<4;i++) {
            if (!mainKeys[i] || mainKeys[i]>=256 || (keys[mainKeys[i]]&128) ||
                (alt[i] && alt[i]<256 && (keys[alt[i]]&128))) guideInterrupted=1;
        }
        if (!guideInterrupted && guideForward && FLAG(512)==route.zone) {
            keys[mainKeys[0]]=128;
            if (walk) *walk=0;
            CAMPO(BYTE,0x2f7)=(BYTE)(mouseStride && !CAMPO(BYTE,0x301) && !CAMPO(BYTE,0xec));
            playerStride(last,walk,0,1);
        }
        motion.device=0;
        return;
    }
    /* The game has already queried the Caps Lock toggle for this frame.
       Supply the same one-frame request, with its three native exclusions.
       Preserve keyboard input and never change the OS lock state. */
    if (sprintEnabled && game==juego && mundo && !libro && !panel && !apuntando && !choosing &&
        playableScene() && GetForegroundWindow()==*(HWND*)0x68f1c8) {
        int mouse=dispositivo==RATON && andando;
        int controller=dispositivo>=XBOX && dispositivo<=GENERICO && sprint.moving;
        if (mouse || controller) {
            int enabled=mouse?mouseStride:sprint.pad && !sprint.walk;
            CAMPO(BYTE,0x2f7)=(BYTE)(enabled && !CAMPO(BYTE,0x301) &&
                                     !CAMPO(BYTE,0x2fc) && !CAMPO(BYTE,0xec));
        }
    }
    if (game==juego && (!mundo || !playableScene())) return;
    if ((!cameraControls && !wallSlide && !analogMovement) || game!=juego || libro ||
        apuntando || choosing || panel || (keys[0x0f]&128) ||
        GetForegroundWindow()!=*(HWND*)0x68f1c8) {
        motion.device=0;
        return;
    }
    if (andando || enviadas[VK_UP] || enviadas[VK_DOWN] || enviadas[VK_LEFT] || enviadas[VK_RIGHT]) {
        /* Pathfinding owns the heading, including turns in place. */
        if (andando && corriendo && enviadas[VK_UP]) playerStride(last,walk,0,1);
        motion.device=0;
        return;
    }
    BYTE *cam=CAMPO(BYTE*,0x294),*body=CAMPO(BYTE*,0x5a0);
    if (!cam || !body) {motion.device=0;return;}
    /* Primary and alternate bindings, in the engine's forward, back,
       left, right order. Scan code zero means unassigned. */
    const DWORD *mainKeys=(const DWORD*)(game+0x724),*alt=(const DWORD*)(game+0x758);
    int pressed[4]={0};
    for (int i=0;i<4;i++) {
        if (!mainKeys[i] || mainKeys[i]>=256) {motion.device=0;return;}
        pressed[i]=!!(keys[mainKeys[i]]&128);
        if (alt[i] && alt[i]<256) pressed[i]|=!!(keys[alt[i]]&128);
    }
    int x=pressed[3]-pressed[2],y=pressed[0]-pressed[1],mode=MOVE_KEYS;
    const float *m=(const float*)(body+0x3c);
    if (!cameraControls) {
        /* In tank mode leave native turning and reverse intact. Only
           steer an actual forward step that would run into a wall. */
        motion.device=0;
        if (y>0) {
            float dx=-m[1],dy=-m[4];
            int slide=steerWalls(&dx,&dy,(WallGlide){0},walk && *walk);
            if (slide==SLIDE_STOP) {
                keys[mainKeys[0]]=0;
                if (alt[0] && alt[0]<256) keys[alt[0]]=0;
            } else if (slide==SLIDE_STEER) {
                turnPlayer(game,atan2f(m[4]*dx-m[1]*dy,-m[1]*dx-m[4]*dy));
            }
            if (slide!=SLIDE_STOP) playerStride(last,walk,0,0);
        }
        return;
    }
    if (stickMode) {mode=stickMode;x=stickX;y=stickY;}
    DWORD now=GetTickCount(),elapsed=motion.device?now-motion.last:16;
    if (elapsed>150 || motion.device!=mode || motion.zone!=FLAG(512)) previous=(WallGlide){0};
    float dx,dy;
    float adjusted[12];
    const float *basis=viewBasis(game,cam,adjusted);
    float manual[12]={0};
    if (orbit.active && outdoorCamera(game,cam)) {
        manual[9]=cosf(orbit.yaw);manual[10]=-sinf(orbit.yaw);
        basis=manual;
        motion.followPan=1;
    }
    int moving=cameraVector(&motion,basis,now,FLAG(512),mode,x,y,&dx,&dy);
    if (!moving && (x || y)) return;
    for (int i=0;i<4;i++) {
        keys[mainKeys[i]]=0;
        if (alt[i] && alt[i]<256) keys[alt[i]]=0;
    }
    if (!moving) return;
    /* Rotate via the same scene-node update as native turning. Keep the
       engine's normal forward step, collision and trigger paths. */
    int slide=steerWalls(&dx,&dy,previous,walk && *walk);
    float angle=atan2f(m[4]*dx-m[1]*dy,-m[1]*dx-m[4]*dy);
    if (!isfinite(angle) || !isfinite(CAMPO(float,0x27f8))) return;
    float limit=.012566371f*min(65u,elapsed); /* 720 degrees/s */
    int instant=analogMovement && mode!=MOVE_KEYS;
    /* On the first clear step after a slide, restore the held keyboard
       heading without interrupting the native running animation. */
    int resume=slide==SLIDE_CLEAR && continuingSlide(previous,dx,dy);
    float step=instant || slide==SLIDE_STEER || resume?angle:fmaxf(-limit,fminf(limit,angle));
    if (fabsf(angle)>.002f) turnPlayer(game,step);
    if (slide==SLIDE_STOP) return;
    if (instant || fabsf(angle-step)<.31f) {
        keys[mainKeys[0]]=128;
        playerStride(last,walk,mode==MOVE_STICK,0);
    }
}

static void WINAPI cameraMovement(BYTE *keys,BYTE *game) {
    controllerMovement(keys,game,NULL);
}

static int canPeek(BYTE *game,BYTE *cam) {
    return peekEnabled && game==juego && game && cam && CAMPO(BYTE*,0x4ec)==cam &&
           pad && !lookHeld && mundo && !CAMPO(BYTE,0x2fc) && !apuntando && !andando && !choosing && !panel &&
           !libro && !menu && !skip.fast && !loadingFrame() && playableScene() &&
           !(GetAsyncKeyState(VK_TAB)&0x8000) && GetForegroundWindow()==*(HWND*)0x68f1c8;
}

static int warpGamePointer(int x,int y) {
    HWND window=*(HWND*)0x68f1c8;
    if (!window || window!=GetForegroundWindow()) return 0;
    POINT client=mapWindowPoint((POINT){x,y},1),screen=client;
    if (!ClientToScreen(window,&screen) || !SetCursorPos(screen.x,screen.y)) return 0;
    /* A downscaled window may not have a pixel at the exact render
       center. Track the reachable position to avoid idle camera drift. */
    POINT landed=mapWindowPoint(client,0);
    px=landed.x;py=landed.y;
    return 1;
}
static void endDrag(int restore) {
    if (restore && drag.moved) warpGamePointer(drag.originX,drag.originY);
    drag.held=drag.moved=drag.hand=0;
}
#include "mouse_look.h"
static void releaseMouseView(void) {
    if (mouseCamera) interruptRight();
    else endDrag(0);
    endSight(0);
    crawlPitch=0;
    drag.manual=mouseViewAvailable=eyePress=0;
}
static void moveMouseView(void) {
    int dx=px-drag.x,dy=py-drag.y;
    if (!drag.moved && abs(dx)+abs(dy)<max(3,alto/320)) return;
    drag.hand=0;
    BYTE *cam=CAMPO(BYTE*,0x294);
    int crawl=crawlCamera(juego,cam);
    if (!crawl && !drag.manual) {
        orbitTurn(&orbit,(float*)(cam+0xcc),0,0,ahora);
        if (!orbit.active) {endDrag(0);return;}
        drag.manual=1;
    }
    drag.moved=1;
    if (crawl) {
        /* Here Simon's body is the camera mount. A previous click must
           not steer him back while the player turns to look elsewhere. */
        cancelOrder();
        andando=mantener=0;
        turnPlayer(juego,-3.141592654f*dx/alto);
        crawlPitch=crawlTilt(crawlPitch,dy,alto);
    } else orbitDrag(&orbit,dx,dy,alto);
    drag.x=px;drag.y=py;
    /* Recenter only at an edge. A turn is unlimited even in a window,
       and releasing the button returns the cursor to its original spot. */
    if ((px<3 || px>=ancho-3 || py<3 || py>=alto-3) && warpGamePointer(ancho/2,alto/2)) {
        drag.x=px;drag.y=py;
    }
}

static void manejar(POINT pt,SHORT left,SHORT right,TitleInput title) {
    static DWORD doble;
    static int sx,sy,ultimoClicX,ultimoClicY,seleccion,aimEdges,keepBend;
    int xViejo=px, yViejo=py;
    px=limitar(pt.x,0,ancho-1);
    py=limitar(pt.y,0,alto-1);
    anterior=pulsado;derAnterior=dere;
    pulsado=!!(left&0x8000);
    dere=!!(right&0x8000);
    /* A held button isn't fresh mouse input. In particular a lost release
       must not take the controls back from the keyboard or controller. */
    if ((px!=xViejo || py!=yViejo || (pulsado && !anterior) || (dere && !derAnterior) || sprintClick) &&
        pt.x>=0 && pt.y>=0 &&
        pt.x<ancho && pt.y<alto && xViejo>=0) dispositivo=RATON;
    if (!pulsado) {
        *(BYTE*)0x67c4ed=0;
        if (!anterior) seleccion=0;
    }
    if (mouseLook && viewMouse(pt)) {
        doble=alPulsar=andando=panel=mantener=seleccion=focusWheel=eyePress=0;
        return;
    }
    if ((mundo || (galleryAim(juego) && playableScene())) && !choosing && inChakaraMode(juego)) {
        clearObjects();
        /* Don't start a route, examine the old target or reopen Actions
           while aiming. Leave the launch point still until mouse motion. */
        doble=alPulsar=andando=apuntando=panel=mantener=seleccion=focusWheel=0;
        if (dispositivo!=RATON || CAMPO(BYTE,0x6cc)) {aimEdges=0;return;}
        if (dere && !derAnterior && !enviadas[VK_RETURN] && !galleryAim(juego)) pulsar(VK_LMENU);
        else if (pulsado && !anterior && !dere && !(GetAsyncKeyState(VK_LMENU)&0x8000))
            pulsar(VK_RETURN);
        else if (!pulsado && !dere) {
            if (px!=xViejo || py!=yViejo) aimEdges=1;
            if (aimEdges && pt.x>=0 && pt.y>=0 && pt.x<ancho && pt.y<alto) {
                if (abs(px-ancho/2)>ancho*3/8) necesarias[px<ancho/2?VK_LEFT:VK_RIGHT]=1;
                if (abs(py-alto/2)>alto*3/8) necesarias[py<alto/2?VK_UP:VK_DOWN]=1;
            }
        }
        return;
    }
    aimEdges=0;
    if (drag.held) {
        if (abs(px-drag.originX)+abs(py-drag.originY)>=max(3,alto/320)) drag.hand=0;
        if (mouseViewAvailable) moveMouseView();
        int use=!dere && handTap(drag.hand,hitQuad(HUD_HAND,px,py),drag.moved,ahora-drag.since);
        if (!dere || (!mouseViewAvailable && !drag.hand)) endDrag(mouseViewAvailable);
        hudHover=focusCount=focusWheel=itemWheel=0;
        if (use && mundo && playableScene() && usableItem() && !pulsado) {
            clearObjects();
            andando=mantener=0;
            pulsar(VK_LMENU);
            return;
        }
        if (andando) avanzar();
        return;
    }
    hudInput();
    int inside=pt.x>=0 && pt.y>=0 && pt.x<ancho && pt.y<alto;
    hoverAt(inside,pulsado && !anterior);
    if (!mundo || dispositivo!=RATON || panel || apuntando || dere) doble=0;
    int inicioIzq=pulsado&&!anterior, finIzq=!pulsado&&anterior;
    int titleX=pt.x,titleY=pt.y;
    if (menuHD && menu && !libro && !panel) {
        inicioIzq=titlePress(title,wheelWindow?&titleMouse:NULL,titleScreen(),
                            !anterior && (left&0x8001),&titleX,&titleY) &&
                  titleX>=0 && titleX<ancho && titleY>=0 && titleY<alto;
        if (inicioIzq) dispositivo=RATON;
    }
    if (dispositivo!=RATON) return;
    if (abierto && bookTabs) {
        nativeMouse(inicioIzq,editingName());
        return;
    }
    if (choosing) {
        alPulsar=andando=mantener=apuntando=panel=0;
        chooseReply(px!=xViejo || py!=yViejo,inicioIzq);
        return;
    }
    if (!mundo) {andando=apuntando=eyePress=0;alPulsar=0;}
    if (actionMenu() && !menuPress && !actionDrag && !pulsado && !dere &&
        !anterior && !derAnterior && ((left|right)&1)) {
        /* Best-effort fallback for a tap entirely between frames in
           DirectInput mode. Never start a walk from the low bit. */
        menuPress=1;
        menuChoice=right&1?-1:casilla();
    }
    if (actionMenu() && menuPress) {
        /* A click can start and finish between two rendered frames. Use
           its press position even if the pointer has already moved on. */
        menuPress=actionDrag=0;
        seleccion=pulsado;
        elegir(menuChoice);
        return;
    }
    if (dere && !derAnterior && (mundo || (!contextOnly && !compactActions))) {
        alPulsar=eyePress=0;
        if (!mouseCamera && !panel) pressedObject.verbs=0;
        if (panel || apuntando) {dismissActions();apuntando=0;}
        else if (!mouseCamera && compactActions && hudHover==HUD_HAND && usableItem()) {
            andando=mantener=0;
            pulsar(VK_LMENU);
        }
        else if (mouseCamera) {
            int hand=compactActions && hudHover==HUD_HAND && usableItem();
            if ((mouseViewAvailable || hand) && !pulsado && pt.x>=0 && pt.y>=0 &&
                pt.x<ancho && pt.y<alto) {
                drag.held=1;
                drag.hand=hand;
                drag.since=ahora;
                drag.x=drag.originX=px;
                drag.y=drag.originY=py;
            }
        } else if (compactActions && hudHover==HUD_EYE) {
            if (CAMPO(BYTE,0x2fc)) {andando=mantener=0;pulsar('Z');}
            else abrir(3);
        }
        else abrir(1);
    }
    if (panel) {
        if (pulsado) *(BYTE*)0x67c4ed=1;
        if (inicioIzq) {seleccion=1;elegir(casilla());}
        else if (actionMenu() && ((actionDrag==1 && finIzq) || (actionDrag==2 && !dere))) {
            actionDrag=0;
            int hit=casilla();
            if (hit>=0) elegir(hit);
        }
    } else if (apuntando) {
        if (inicioIzq) {apuntando=0;seleccion=1;}
        else {
            necesarias[VK_TAB]=1;
            if (apuntando==2 && px==xViejo && py==yViejo) return;
            apuntando=1;
            if (abs(px-ancho/2)>ancho/9) necesarias[px<ancho/2?VK_LEFT:VK_RIGHT]=1;
            if (abs(py-alto/2)>alto/9) necesarias[py<alto/2?VK_UP:VK_DOWN]=1;
        }
    } else if (menu && !libro && CAMPO(BYTE,0x6bd)) {
        if (inicioIzq) pulsar(VK_RETURN);
    } else if (menu && !libro && !CAMPO(BYTE,0x6bd)) {
        /* El menú principal es otro escenario 3D. Su índice de selección
           es Flag 197 y los cinco renglones están en coordenadas relativas. */
        if (!CAMPO(BYTE,0x6ed)) {
            if (inicioIzq) pulsar(VK_RETURN);
        } else if (!CAMPO(BYTE,0x719) && !CAMPO(BYTE,0x718)) {
            if (menuHD) {
                int row=menuHit(titleX,titleY);
                if (row>=0 && !titleMouse.pressed && (px!=xViejo || py!=yViejo || inicioIzq)) {
                    FLAG(197)=titleChoice(FLAG(197),row,inicioIzq);
                    if (inicioIzq && FLAG(197)!=TITLE_BOOK) pulsar(VK_RETURN);
                }
                return;
            }
            int y=py*1000/alto;
            if (px>=ancho/4 && px<ancho*7/10 && y>=135 && y<870) {
                int fila=limitar((y-135)/147,0,4);
                if (xViejo!=px || yViejo!=py || inicioIzq) {
                    FLAG(197)=fila+1;
                    for (int i=0;i<5;i++) CAMPO(float,0x6f0+4*i)=i==fila?.75f:.25f;
                }
                if (inicioIzq) pulsar(VK_RETURN);
            }
        }
    } else if (mundo) {
        /* There is no sprint in the crawl view. A middle tap stands up
           anywhere, including over the HUD. Holding still opens History. */
        if (sprintClick && !pulsado && !dere && playableScene() && CAMPO(BYTE,0x2fc)) {
            doble=alPulsar=andando=mantener=eyePress=0;
            clearObjects();
            pulsar('Z');
            return;
        }
        if (sprintClick && !pulsado && !dere && !hudHover && playableScene()) {
            doble=alPulsar=mantener=0;
            clearObjects();
            caminar(px,py,2);
        }
        if (mouseCamera && dere) {
            if (andando) avanzar();
            return;
        }
        if (inicioIzq) {
            cancelOrder();
            pressedObject=hoverObject;
        }
        if (inicioIzq && hudHover) {
            doble=0;
            if (mouseCamera && compactActions && hudHover==HUD_EYE) {
                andando=mantener=0;
                alPulsar=ahora;eyePress=1;
            } else pressHud();
            return;
        }
        if (eyePress) {
            if (!alPulsar || (!pulsado && !finIzq)) {eyePress=0;return;}
            if (finIzq) {
                eyePress=alPulsar=0;
                if (hudHover==HUD_EYE) pressHud();
            } else if (ahora-alPulsar>=350) {
                eyePress=alPulsar=0;
                if (CAMPO(BYTE,0x2fc)) pulsar('Z');
                else abrir(3);
            }
            return;
        }
        if (inicioIzq) {
            /* The floor under this same pixel swings to the other arm of
               the bend mid-turn. A repeat can still change pace. */
            keepBend=andando && route.target.corner && !pressedObject.verbs &&
                     abs(px-ultimoClicX)<=alto/18 && abs(py-ultimoClicY)<=alto/18;
            if (!keepBend) andando=0;
            alPulsar=ahora;sx=px;sy=py;
        }
        if (alPulsar && pulsado && ahora-alPulsar>=350) {
            andando=0;
            if (canOfferActions(objectActions,pressedObject.verbs,focusCount) || canCallFairy()) abrir(1);
            alPulsar=doble=0;
        }
        if (finIzq && alPulsar && !seleccion) {
            /* A second click toggles the chosen speed at this target only. */
            int threshold=max(9,alto/48);
            int twice=doble && alPulsar-doble<=GetDoubleClickTime() &&
                    abs(sx-ultimoClicX)<=threshold && abs(sy-ultimoClicY)<=threshold;
            if (pressedObject.verbs)
                requestAction(pressedObject.verbs&VERB_ACTION?ACT_INTERACT:ACT_EXAMINE,twice!=runOnClick);
            else if (keepBend) corriendo=twice!=runOnClick;
            else caminar(sx,sy,twice!=runOnClick);
            doble=twice?0:alPulsar;ultimoClicX=sx;ultimoClicY=sy;alPulsar=0;
        }
    }
    if (pulsado && mantener) {
        necesarias[mantener]=1;
        if (mantener==VK_UP && !corriendo) necesarias[VK_LSHIFT]=1;
    }
    if (!pulsado) mantener=seleccion=0;
    if (andando) avanzar();
    if (panel && pulsado) *(BYTE*)0x67c4ed=1;
    if (abierto || menu) {
        int w=abierto?alto*4/3:ancho;
        *(float*)0x67c1f8=limitar((px-(ancho-w)/2)*baseX/w,1,baseX-1);
        *(float*)0x67c1fc=limitar(py*baseY/alto,1,baseY-1);
    }
}

static int teclaPulsada(int vk, int *previo) {
    int t=!!(GetAsyncKeyState(vk)&0x8000);
    int nuevo=t && !*previo;
    *previo=t;
    return nuevo;
}
#include "libro.h"
#include "history.h"
#include "journal.h"
#include "action_draw.h"
#include "object_draw.h"
#include "travel_map.h"
#include "booths.h"
#include "guide_fairy.h"
#include "fairy_hints.h"
#include "guide.h"

static void controles(void) {
    /* Disarm before any modal loop or early return, including the book,
       loading and focus loss. Only the next displayed title can rearm it. */
    TitleInput title=titleMouse;
    titleMouse=(TitleInput){0};
    static int listo;
    if (!listo) {
        langIndex=limitar(opcion("SIMON_LANGUAGE"),0,LANGUAGE_COUNT-1);
        spanishRevision=langIndex==4 && opcion("SIMON_SPANISH_REVISION");
        menuHD=opcion("SIMON_MENU_HD");
        compactHints=opcion("SIMON_COMPACT_HINTS");
        compactActions=opcion("SIMON_COMPACT_ACTIONS");
        fairyGuide=opcion("SIMON_FAIRY_GUIDE");
        fairyHints=opcion("SIMON_FAIRY_HINTS");
        contextOnly=opcion("SIMON_CONTEXT");
        canSkip=opcion("SIMON_SKIP");
        fastBooths=opcion("SIMON_FAST_BOOTHS");
        skipRing=opcion("SIMON_SKIP_RING");
        loadingArt=opcion("SIMON_LOADING_ART");
        chapterOne=opcion("SIMON_CHAPTER_ONE");
        chapterCards=opcion("SIMON_CHAPTER_CARDS");
        publisherEmblem=opcion("SIMON_PUBLISHER_EMBLEM");
        showFPS=opcion("SIMON_FPS");
        hudHD=opcion("SIMON_HUD_HD");
        inventoryHD=opcion("SIMON_INVENTORY_HD");
        if (inventoryHD) loadInventoryIcons();
        if (opcion("SIMON_WORLD_ICONS")) loadWorldIcons();
        hudInventory=opcion("SIMON_HUD_INVENTORY");
        hudExamine=opcion("SIMON_HUD_EXAMINE");
        minimumLoad=opcion("SIMON_MINIMUM_LOAD");
        silentLoad=opcion("SIMON_LOAD_SILENCE");
        modernCredits=opcion("SIMON_CREDIT_AUTHORS");
        historyEnabled=opcion("SIMON_HISTORY");
        if (canSkip || historyEnabled) *(void (WINAPI **)(const char*,const char*,BYTE*))0x690464=recordDialogue;
        journalOn=opcion("SIMON_JOURNAL");
        paperTabs=opcion("SIMON_PAPER_TABS");
        wideJournal=opcion("SIMON_WIDE_JOURNAL");
        wideSplash=opcion("SIMON_WIDE_SPLASH");
        bookTabs=opcion("SIMON_BOOK_TABS");
        deskEnabled=bookTabs && !journalOn;
        shortcuts=opcion("SIMON_SHORTCUTS");
        usePaths=opcion("SIMON_PATHFINDING");
        fastTurn=opcion("SIMON_FAST_TURN");
        smoothRoutes=fastTurn && opcion("SIMON_SMOOTH_ROUTES");
        faceTargets=opcion("SIMON_FACE_TARGETS");
        doorways=opcion("SIMON_DOORWAYS");
        longRoutes=opcion("SIMON_LONG_ROUTES");
        crossThreshold=opcion("SIMON_CROSS_THRESHOLD");
        escLibro=opcion("SIMON_ESC");
        fijo=opcion("SIMON_VISIBLE");
        textos=opcion("SIMON_SUBTITULOS");
        ampliado=opcion("SIMON_LIBRO");
        customChoices=opcion("SIMON_CHOICES");
        sizeIndex=limitar(opcion("SIMON_SUBTITLE_SIZE"),0,2);
        shadeIndex=limitar(opcion("SIMON_SUBTITLE_BACKGROUND"),0,3);
        ayuda=opcion("SIMON_GUIA");
        perfil=opcion("SIMON_PERFIL");
        raton=opcion("SIMON_RATON");
        objectActions=raton && compactActions && usePaths && faceTargets && opcion("SIMON_OBJECT_ACTIONS");
        hatCursor=opcion("SIMON_HAT_CURSOR");
        pauseFlyby=opcion("SIMON_PAUSE_FLYBY");
        runOnClick=opcion("SIMON_RUN_ON_CLICK");
        cameraControls=opcion("SIMON_CAMERA_CONTROLS");
        wallSlide=opcion("SIMON_WALL_SLIDE");
        sprintEnabled=opcion("SIMON_SPRINT");
        travelEnabled=opcion("SIMON_TRAVEL_MAP") &&
            !memcmp((void*)0x5b9eb4,"\xa0\x78\x04\x69\x00\xfe\xc8\x22\x41\x14\xc3",11) &&
            !memcmp((void*)0x5b9fe1,"\xa0\x79\x04\x69\x00\x0a\x84\x24\xb0\x00\x00\x00\xa8\x80\xc3",15);
        slowerBoulder=opcion("SIMON_SLOWER_BOULDER");
        eyeCamera=opcion("SIMON_EYE_CAMERA");
        if (!memcmp((void*)0x5b9fc0,"\x60\xa1\x6c\x04\x69\x00\x85\xc0\x74\x0f",10)) {
            analogMovement=opcion("SIMON_ANALOG_MOVEMENT");
            *(void (WINAPI **)(BYTE*,BYTE*,BYTE*))0x69046c=controllerMovement;
        } else if (!memcmp((void*)0x5b9fc0,"\x83\x3d\x6c\x04\x69\x00\x00",7))
            *(void (WINAPI **)(BYTE*,BYTE*))0x69046c=cameraMovement;
        pad=opcion("SIMON_PAD");
        unidad=limitar(alto/24,25,76);
        px=-1;listo=1;
    }
    if (!alto || !ancho) return;
    listenForWheel();
    hudHover=HUD_NONE;
    focusCount=0;
    drawLoading();
    ahora=GetTickCount();
    int inBooth=updateBooth();
    if (!mundo || libro || loadingFrame()) gait=(PlayerGait){0};
    mouseStride=0;mouseRoom=0;
    if (loadingFrame()) {
        guideSuspend(1);
        if (travelActive) endTravel();
        clearObjects();
        releaseMouseView();
        orbit=(Orbit){0};
        sprint.pending=0;sprint.middle=1;
        peek=(CameraPeek){0};
        motion.device=0;
        focusWheel=itemWheel=0;
        mundo=menu=abierto=andando=panel=mantener=apuntando=0;
        alPulsar=0;
        memset(hasta,0,sizeof hasta);emitir();
        return;
    }
    templeBoulder();
    DWORD pid=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    if (travelFrame(pid==GetCurrentProcessId())) {guideSuspend(0);clearObjects();releaseMouseView();orbit.active=0;return;}
    if (pid!=GetCurrentProcessId()) {
        guideSuspend(0);
        gait=(PlayerGait){0};
        clearObjects();
        releaseMouseView();
        if (actionMenu()) dismissActions();
        orbit.active=0;
        sprint.armed=sprint.pending=0;sprint.middle=1;
        peek=(CameraPeek){0};
        motion.device=stickMode=0;
        focusWheel=0;
        memset(hasta,0,sizeof hasta);emitir();
        alPulsar=andando=mantener=apuntando=panel=0;
        skip.down=0;skip.previous=1;
        return;
    }
    abierto=libro && CAMPO(BYTE,0x6c8);
    menu=FLAG(512)==14 && !abierto;
    mundo=!libro && !menu && FLAG(512)!=0;
    if (contextOnly || canSkip || compactActions) {
        mundo=mundo && playableScene();
        if (!mundo) {
            alPulsar=andando=mantener=apuntando=0;
            if (actionMenu()) dismissActions();
            if (contextOnly || actionMenu()) panel=0;
        }
    }
    if (!cameraControls || menu || abierto) motion.device=0;
    templeEye();
    static int previo;
    int escape=teclaPulsada(VK_ESCAPE,&previo);
    if (escape && actionMenu()) {dismissActions();escape=0;}
    if (guiding && (escape || libro || inBooth || menu)) guideSuspend(0);
    if (menu && CAMPO(BYTE,0x6bd)) {
        /* OnKey Any reopens the menu. End the last card as soon as the
           menu is active instead of leaving it over the new selection. */
        *(BYTE*)0x66c1b8=0;
        BYTE *credit=CAMPO(BYTE*,0x628);
        if (credit && CAMPO(BYTE,0x6ed)) *(float*)(credit+0x4c)=CAMPO(float,0x2cc)-1.f;
    }
    if (textos || ampliado) CAMPO(BYTE,0x644)=(BYTE)textos;
    if (menu && fijo && CAMPO(BYTE,0x6ed) && CAMPO(BYTE,0xac8)) {
        if (escape) CAMPO(float,0xac0)=-1;
        else CAMPO(float,0xac4)=CAMPO(float,0x2cc);
    }
    if (!mundo || CAMPO(BYTE,0x6c8)) focusWheel=itemWheel=0;
    if (journalOn && journalBackend()) {
        clearObjects();
        endSight(0);
        endDrag(0);eyePress=0;
        orbit.last=ahora;
        orbit.pan=0;
        peek=(CameraPeek){0};
        return;
    }
    if (historyRequest()) {
        guideSuspend(0);
        clearObjects();
        if (journalOn) requestJournal(HISTORY);
        else showHistory();
        return;
    }
    SHORT left=raton?GetAsyncKeyState(VK_LBUTTON):0;
    SHORT right=raton?GetAsyncKeyState(VK_RBUTTON):0;
    if ((left || right) && !cursorOverGame()) {
        if (!pulsado) left=0;
        if (!dere) right=0;
    }
    /* Never turn a button held through a focus change into a fresh press
       on the item slot or into an exit from first-person view. */
    if (cancelRight) {
        cancelRight=!!(right&0x8000);
        right=0;
    }
    if (!inBooth) skipInput(!!(left&0x8000));
    if (skip.fast) mundo=0;
    if (canSkip) *(BYTE*)0x690460=(BYTE)skip.fast;
    prepareSpeech();
    if (choosing) alPulsar=andando=mantener=apuntando=panel=0;
    detectar(previo);
    if ((fairyGuide || fairyHints) && guideFrame(left,right,escape)) {
        emitir();
        return;
    }
    if (!mundo || choosing || dispositivo!=RATON || escape || skip.fast) clearObjects();
    BYTE *cam=CAMPO(BYTE*,0x294);
    int controller=dispositivo>=XBOX && dispositivo<=GENERICO;
    int crouched=crawlCamera(juego,cam) && mundo && !choosing && !apuntando && playableScene() &&
                 !inChakaraMode(juego) && !(GetAsyncKeyState(VK_TAB)&0x8000);
    if (!CAMPO(BYTE,0x2fc)) crawlPitch=0;
    mouseViewAvailable=mouseCamera && (crouched || outdoorScene(juego,cam));
    if (!mouseViewAvailable || controller || crouched) {
        if (controller || (!crouched && (!drag.hand || !mundo || !playableScene() || choosing || panel)))
            endDrag(0);
        drag.manual=0;
    }
    if (!crouched && mouseViewAvailable && dispositivo==RATON && orbit.active) drag.manual=1;
    if (drag.manual)
        orbitTurn(&orbit,(float*)(cam+0xcc),0,0,ahora);
    else if (controller && outdoorCamera(juego,cam))
        orbitTurn(&orbit,(float*)(cam+0xcc),rightX,rightY,ahora);
    else if (controller && cameraControls && FLAG(512)==6 && (libro || lookHeld || CAMPO(BYTE,0x6c8))) {
        orbit.last=ahora;
        orbit.pan=0;
    } else if (!controller || !cameraControls || FLAG(512)!=6 || ahora-orbit.last>150) {
        /* Releasing LT can precede the engine's return from HeadCam
           by a frame. The first-person view itself remains untouched. */
        orbit.active=0;
    }
    if (peekEnabled) updatePeek(&peek,!orbit.active && canPeek(juego,cam),rightX,rightY,ahora);
    if (!mundo && motion.device) {
        if (keepTrapDirection()) motion.last=ahora;
        else motion.device=0;
    }
    if (escLibro && escape && mundo && !choosing && !CAMPO(BYTE,0x6c8)) {
        if (shortcuts) openPage(DISK);
        pulsar(VK_SPACE);
    }
    if (raton) {
        POINT p;
        if (gameCursor(&p)) manejar(p,left,right,title);
        else if (mouseCamera) interruptRight();
        updateOrder();
    }
    emitir();
    static int prevF,prevX;
    int abrirLibro=teclaPulsada(VK_F2,&prevF);
    int botonX=teclaPulsada('X',&prevX);
    if (abierto && (bookTabs || shortcuts)) {
        if (bookTabs && FLAG(106)==SETTINGS) {
            FLAG(106)=currentPage();
            openPage(SETTINGS);
        }
        if (bookTabs && canTurn() && !editingName() && (abrirLibro || botonX)) openPage(SETTINGS);
        if (requestedPage==HISTORY && canTurn()) {requestedPage=0;showHistory();return;}
        if (handlePage()) {verLibro();return;}
    }
    if (menuHD && menu && !CAMPO(BYTE,0x6bd) && CAMPO(BYTE,0x6ed) && !CAMPO(BYTE,0x719)) {
        if (FLAG(197)==TITLE_BOOK || abrirLibro || botonX) {
            FLAG(197)=TITLE_SETTINGS;
            if (journalOn) requestJournal(SETTINGS);
            else verLibro();
            return;
        }
    } else if (enlaceVisible() && !CAMPO(BYTE,0x6bd)) {
        int encima=dispositivo==RATON && sobreOpciones();
        if (encima) *(BYTE*)0x67c4ed=1;
        if ((encima && pulsado && !anterior) || abrirLibro || botonX) {
            if (journalOn) requestJournal(SETTINGS);
            else verLibro();
            return;
        }
        accesoLibro();
    } else if (ampliado && abrirLibro && !panel && (mundo || (menu && !CAMPO(BYTE,0x6bd)))) {
        if (journalOn) requestJournal(SETTINGS);
        else verLibro();
        return;
    }
    drawMenu();
    drawCredits();
    titleMouse.screen=titleScreen();
    if (!skip.fast) drawSpeech();
    if (fairyGuide || fairyHints) guideFarewell();
    skipStatus();
    drawPointedObject();
    if (ayuda && compactHints && mundo && !choosing && !panel) drawGuide();
    if (ayuda && !compactHints && !choosing && !CAMPO(BYTE,0x6bd) && (mundo || (!contextOnly && (abierto || menu)))) indicadores();
    if (bookTabs && abierto) {
        facingPage();
        int hover=overTab(0);
        if (!hover && CAMPO(int,0x28fc)>=1 && CAMPO(int,0x28fc)<=3) hover=CAMPO(int,0x28fc);
        drawTabs(0,hover);
    }
    if (panel) dibujarPanel();
    if (dispositivo==RATON && !drag.moved && !sight.active && !(mouseLook && (apuntando || inChakaraMode(juego))) &&
        (panel || (abierto && bookTabs) || (!abierto && (!contextOnly || mundo || choosing ||
        (menu && !libro && !CAMPO(BYTE,0x6bd) && CAMPO(BYTE,0x6ed)))))) {
        litHat=!panel && previewObject()!=NULL;
        puntero();
        litHat=0;
    }
}
