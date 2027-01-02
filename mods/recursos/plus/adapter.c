/* Simon the Sorcerer 3D Remastered · DirectDraw 4 y cámara de NetImmerse.
   Para los ejecutables de GOG y Steam verificados por plus.py, base 0x400000. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <ddraw.h>
#include <d3d.h>
#include <wincodec.h>
#include <xinput.h>
#include <stdio.h>
#include <math.h>

typedef IDirectDrawSurface4 Surf;
/* D7VK añade métodos de C++ tras los públicos de COM. Conservar también
   el prefijo y las entradas adicionales, sin escribir en la tabla de D7VK. */
#define TABLA(tipo, nombre) static struct {void *antes[2]; tipo##Vtbl v; void *extra[64];} nombre
#define COPIAR(tabla, objeto) memcpy(&(tabla), ((void**)(objeto)->lpVtbl)-2, sizeof(tabla))
TABLA(IDirectDraw, inicial);
TABLA(IDirectDraw4, pantalla);
TABLA(IDirectDrawSurface4, superficie);
static IDirectDrawVtbl dd;
static IDirectDraw4Vtbl dd4;
static IDirectDrawSurface4Vtbl ss;
static IDirectDraw4 *driver;
static Surf *back, *copia, *primaria;
static int ancho, alto, baseX, baseY, libro;
static BYTE *juego;
#define CAMPO(tipo, desp) (*(tipo*)(juego + (desp)))
#define FLAG(n) CAMPO(short,0xc18 + 2*(n))

#include "projection.h"
#include "view_axes.h"
#include "camera_peek.h"
#include "chakara.h"
#include "first_person.h"
#include "eye_light.h"

static BYTE *sceneNode(const char *name) {
    return ((BYTE* (__attribute__((thiscall)) *)(BYTE*,const char*))0x411540)(juego,name);
}

/* 110. NiAutoNormalParticles uses square, camera-facing billboards even
   when looking down along the path of a raindrop. Foreshorten the streak
   with the projection of world Z onto the current view plane. */
static int introEdit;
static void projectRain(const BYTE *cam) {
    BYTE *node=sceneNode("OPEN_Spray01");
    if (!node || *(DWORD*)node!=0x5bd040 || *(DWORD*)(node+0x8c)!=1) return;
    BYTE **kids=*(BYTE***)(node+0x84);
    if (!kids || !*kids || *(DWORD*)*kids!=0x5bd40c) return;
    BYTE *emitter=*kids,*drops=*(BYTE**)(emitter+0x17c);
    if (!drops || *(DWORD*)drops!=0x5bc1a0 || *(WORD*)(drops+0x80)!=800) return;
    float z=*(const float*)(cam+0x128);
    float radius=.5f * *(float*)(emitter+0xf0);
    /* A small, nonzero footprint avoids degenerate quads straight down. */
    *(float*)(drops+0xb4)=radius*sqrtf(fmaxf(.025f*.025f,1.f-z*z));
}

static BYTE *sceneLight(const char *name) {
    BYTE *node=sceneNode(name);
    if (!node || *(DWORD*)node!=0x5bba70 || *(DWORD*)(node+0x8c)!=1) return NULL;
    BYTE **children=*(BYTE***)(node+0x84);
    if (!children || !*children || *(DWORD*)*children!=0x5bb9b0) return NULL;
    return *children;
}

static int eyeLight,eyeLit;
static float templeLightGain(void) {
    BYTE **entry=CAMPO(BYTE**,0x2650);
    for (int i=0;entry && i<512;i++,entry=(BYTE**)entry[1]) {
        BYTE *task=entry[0];
        if (!task || task[0x15]) continue;
        const char *name=*(const char**)(task+0x1c);
        if (!name || stricmp(name,"Z1R4Eye")) continue;
        BYTE *top=sceneNode("Z1R4EYELID1"),*bottom=sceneNode("Z1R4EYELID2");
        if (top && bottom && *(DWORD*)top==0x5bd040 && *(DWORD*)bottom==0x5bd040)
            return eyeLightGain(*(float*)(top+0x48),*(float*)(bottom+0x48));
        break;
    }
    return 1.f;
}
static void templeLights(int restore) {
    /* Only these lights illuminate the room. Keep gameplay, saved games
       and the HUD independent of the gain used for this world view. */
    static const char *const names[]={"Z1R4LIGHT1","Z1R4LIGHT2","Z1R4LIGHT3",
                                     "Z1R4LIGHT4","Z1R4LIGHT6","Z1R4LIGHT7"};
    static EyeDimmer lamps[sizeof names/sizeof *names];
    int temple=juego && FLAG(512)==5;
    float gain=temple && !restore?templeLightGain():1.f;
    if (!restore && gain==1.f) return;
    for (unsigned i=0;i<sizeof lamps/sizeof *lamps;i++) {
        BYTE *light=temple?sceneLight(names[i]):NULL;
        if (eyeDimmer(lamps+i,light?(float*)(light+0xbc):NULL,gain,restore)) light[0xfc]=1;
    }
    eyeLit=!restore;
}

/* 062. Fixed cameras can leave the culling planes at 4:3 indefinitely.
   Update the linked world transform just as the game's Frustum command
   does, once per change and before the first view is submitted. */
static int cameraClip,peekEnabled;
static CameraPeek peek;
static BYTE *peekView;
static float restView[12],displayedView[12];
static int canPeek(BYTE *game,BYTE *cam);
static int placeOutdoorView(BYTE *game,BYTE *cam,float *transform);
static int freeCamera,mouseCamera,mouseLook;
static float crawlPitch;
static int crawlCamera(BYTE *game,BYTE *cam) {
    return mouseLook && game && cam && game[0x2fc] && cam==*(BYTE**)(game+0x4f0);
}
static const float *viewBasis(BYTE *game,BYTE *cam,float *adjusted) {
    const float *world=(const float*)(cam+0xcc);
    if (*(DWORD*)cam==0x5bb7f8 &&
        renderedBasis(adjusted,world,(const float*)(cam+0x120),
                      (const float*)(cam+0x138),(const float*)(cam+0x150))) return adjusted;
    if (!crawlCamera(game,cam)) return world;
    crawlBasis(adjusted,world);
    return adjusted;
}
static void refreshView(BYTE *cam) {
    if (*(DWORD*)cam==0x5bb7f8 && *(int*)(cam+0x20)>0) {
        void (__attribute__((thiscall)) *refresh)(BYTE*)=(void*)0x4ac240;
        refresh(cam);
    }
}
static void fitWorldCamera(BYTE *cam) {
    float *fr=(float*)(cam+0x160);
    int changed=fitCamera(fr,ancho,alto);
    if (cameraClip && juego && juego==*(BYTE**)0x68f1c4 && FLAG(512)==2 &&
        cam==sceneNode("open1_introcam1"))
        changed|=portraitLens(fr,(const float*)(cam+0xcc),ancho,alto);
    if (changed && cameraClip) refreshView(cam);
}
static void WINAPI beforeCamera(BYTE *cam) {
    BYTE *game=*(BYTE**)0x68f1c4;
    if (!game || !cam || *(BYTE**)(game+0x294)!=cam || *(DWORD*)cam!=0x5bb7f8 ||
        !baseY || libro || *(game+0x6c8)) return;
    const float *viewport=(const float*)(cam+0x178);
    if (viewport[0]!=0 || viewport[1]!=1 || viewport[2]!=1 || viewport[3]!=0) return;
    if (cameraClip) fitWorldCamera(cam);
    if (introEdit && game==juego && FLAG(512)==2) projectRain(cam);
    if (eyeLight && !eyeLit && game==juego && FLAG(512)==5) templeLights(0);
    if (chakaraEnabled) readyChakara(game,cam);
    if (!peekView && (freeCamera || mouseCamera || crawlPitch || peek.x || peek.y)) {
        float *transform=(float*)(cam+0x30);
        memcpy(restView,transform,sizeof restView);
        int tilt=crawlPitch && crawlCamera(game,cam) && !game[0x6c9];
        if (tilt) tiltCrawlCamera(transform+3,crawlPitch);
        if (tilt || placeOutdoorView(game,cam,transform) ||
            ((peek.x || peek.y) && canPeek(game,cam) && rotateView(&peek,transform+3))) {
            peekView=cam;
            memcpy(displayedView,transform,sizeof displayedView);
            refreshView(cam);
        }
    }
}
static void restoreView(void) {
    /* A camera cut may replace the entire scene. Only touch the same
       live camera and never undo a new scripted transform. */
    if (peekView && juego && (CAMPO(BYTE*,0x4ec)==peekView || CAMPO(BYTE*,0x4f0)==peekView) &&
        !memcmp(peekView+0x30,displayedView,sizeof displayedView)) {
        memcpy(peekView+0x30,restView,sizeof restView);
        refreshView(peekView);
    }
    peekView=NULL;
}

static void camara(void) {
    BYTE *cam = CAMPO(BYTE*,0x294);
    if (!cam || !baseY) return;
    float *fr = (float*)(cam+0x160);
    if (libro && *(float*)(cam+0xe0)<-0.999f) {
        /* La página es 3D, pero comparte coordenadas con el fondo y el
           cursor del libro. Componer primero en el rectángulo original. */
        fitCamera(fr,4,3);
        fr[7]=(float)baseX/ancho;
        fr[9]=1-(float)baseY/alto;
        return;
    }
    if (!libro) fitWorldCamera(cam);
}

static void componer(void) {
    if (!copia) {
        DDSURFACEDESC2 ds={0};
        ds.dwSize=sizeof ds;
        ds.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
        ds.dwWidth=baseX;
        ds.dwHeight=baseY;
        ds.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN;
        if (FAILED(dd4.CreateSurface(driver,&ds,&copia,NULL))) return;
    }
    int w=alto*baseX/baseY;
    if (w>ancho) w=ancho;
    int x=(ancho-w)/2;
    RECT src={0,0,baseX,baseY}, dst={x,0,x+w,alto};
    DDBLTFX fx={0};
    fx.dwSize=sizeof fx;
    if (SUCCEEDED(IDirectDrawSurface4_Blt(copia,NULL,back,&src,DDBLT_WAIT,NULL))) {
        ss.Blt(back,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
        ss.Blt(back,&dst,copia,NULL,DDBLT_WAIT,NULL);
    }
}

#include "artwork.h"
#include "hud.h"
#include "direct_window.h"
#include "frame_limit.h"
#include "controles.h"
#include "performance.h"
#include "temple.h"
#include "temple_timing.h"
#include "camera_glide.h"
#include "detector.h"
#include "chakara_sight.h"
#include "detector_meter.h"
#include "pickup_draw.h"

typedef void (__attribute__((thiscall)) *CameraUpdate)(BYTE *);
static void __attribute__((thiscall)) updateGlide(BYTE *game) {
    static CameraGlide glide;
    CameraUpdate update=(CameraUpdate)0x40a240;
    /* A glide can continue while Simon is walking. Restrict easing to
       GlidingCam itself, including transitions back to the shoulder. */
    if (!game || game!=juego || !game[0x538] || game[0x80] || game[0x2fc] ||
        game[0x6cb] || game[0x6c8] || skip.fast || libro || loadingFrame() ||
        !CAMPO(BYTE*,0x294) || CAMPO(BYTE*,0x294)!=CAMPO(BYTE*,0x4e8) ||
        CAMPO(BYTE*,0x53c)==CAMPO(BYTE*,0x4f0) || CAMPO(BYTE*,0x53c)==CAMPO(BYTE*,0x50c)) {
        glide=(CameraGlide){0};
        update(game);
        return;
    }
    float *finish=(float*)(game+0x540),end=*finish;
    float stepEnd=glideDeadline(&glide,CAMPO(BYTE*,0x53c),CAMPO(float,0x544),
                                CAMPO(float,0x2cc),end);
    *finish=stepEnd;
    update(game);
    if (*finish==stepEnd) *finish=end;
}

static HRESULT WINAPI presentar(Surf *s,Surf *alt,DWORD flags) {
    static int started;
    if (!started) {
        frameLimiter=opcion("SIMON_FRAME_LIMITER");
        setFrameIndex(opcion("SIMON_FPS_INDEX"));
        started=1;
    }
    primaria=s;
    juego=*(BYTE**)0x68f1c4;
    if (eyeLit) templeLights(1);
    int loading=loadingFrame();
    beforeFrame(loading);
    skipFrame=NORMAL_FRAME;
    if (juego && back) {
        if (!libro || ancho!=baseX || alto!=baseY) camara();
        if (libro && (ancho!=baseX || alto!=baseY)) componer();
        if (paintedDesk && desk) extendDesk();
        inventoryHud(0,loading);
        controles();
        fitHud();
        mouseEye(objectActions && dispositivo==RATON && !libro);
        inventoryHud(1,loading);
        if (pickupFlight) drawPickups(loading);
        if ((chakaraSight || detectorAim) && !loading) drawChakaraSight();
        if (detectorSignal) drawDetectorMeter(loading);
        if (!loading && skipFrame!=KEEP_SKIP_FRAME) drawCounter();
    }
    if (peekView) restoreView();
    if (restoreHand) {
        if (inChakaraMode(juego) && CAMPO(BYTE,0x6cc)) drawThrow(juego,1);
        restoreHand=0;
    }
    libro=paintedDesk=0;
    /* Only skipStatus can request reuse. Loads, focus changes and the
       first playable frame must always reach the screen immediately. */
    if (skipFrame==KEEP_SKIP_FRAME) return DD_OK;
    HRESULT result=flipFrame(s,alt,flags);
    presentedSkipFrame(SUCCEEDED(result));
    afterFrame(loading,result);
    /* A progress update normally only reaches one buffer. When Proton
       queues the last present, an ultrawide display can keep showing the
       empty glass until the fade. Finish both buffers before leaving. */
    if (finishChapter && loading && splash && SUCCEEDED(result)) {
        finishChapter=0;
        if (SUCCEEDED(ss.Blt(back,NULL,splash,NULL,DDBLT_WAIT,NULL))) {
            fillGlass(100);
            flipFrame(s,alt,DDFLIP_WAIT);
        }
    }
    recordPresentation(loading,result);
    /* During a fade, the original renderer can leave both side margins
       untouched. Clear the next buffer before the game paints a new scene
       so text from the previous choice cannot remain in those margins. */
    static int clearFrames;
    if (speechVisible) clearFrames=3;
    int margin=(ancho-alto*4/3)/2;
    if (SUCCEEDED(result) && back && cleanJournal) {
        cleanJournal--;
        DDBLTFX fx={0};fx.dwSize=sizeof fx;
        ss.Blt(back,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
    } else if (SUCCEEDED(result) && back && clearFrames && margin>0) {
        clearFrames--;
        DDBLTFX fx={0};fx.dwSize=sizeof fx;
        RECT left={0,0,margin,alto}, right={ancho-margin,0,ancho,alto};
        ss.Blt(back,&left,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
        ss.Blt(back,&right,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
    }
    return result;
}

static HRESULT WINAPI copiar(Surf *s,RECT *r,Surf *src,RECT *t,DWORD flags,DDBLTFX *fx) {
    if (s==back && src && r && !r->top && !r->left && r->right==baseX && r->bottom==baseY) {
        libro=1;
        if (deskEnabled && juego && CAMPO(BYTE,0x6c8) && loadDesk()) {
            RECT art=deskCenter();
            paintedDesk=1;
            return ss.Blt(s,r,desk,&art,DDBLT_WAIT,NULL);
        }
    }
    return ss.Blt(s,r,src,t,flags,fx);
}

static HRESULT WINAPI obtener(Surf *s,DDSCAPS2 *caps,Surf **ret) {
    HRESULT h;
    if (s==windowTarget && caps && (caps->dwCaps&DDSCAPS_BACKBUFFER) && ret) {
        ss.AddRef(s);
        *ret=s;
        h=DD_OK;
    } else h=ss.GetAttachedSurface(s,caps,ret);
    if (SUCCEEDED(h) && (caps->dwCaps&DDSCAPS_BACKBUFFER)) {
        back=*ret;
        back->lpVtbl=&superficie.v;
        DDSURFACEDESC2 ds={0};
        ds.dwSize=sizeof ds;
        if (SUCCEEDED(ss.GetSurfaceDesc(back,&ds))) {
            ancho=ds.dwWidth;
            alto=ds.dwHeight;
            int modo=*(int*)0x5d56b8;
            baseX=modo==2?640:modo==3?800:1024;
            baseY=baseX*3/4;
        }
    }
    return h;
}

#include "depth.h"
static HRESULT WINAPI crear(IDirectDraw4 *d,DDSURFACEDESC2 *ds,Surf **r,IUnknown *u) {
    HRESULT h=playWindow && ds && (ds->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE) && r && !u ?
        windowSurface(d,r):createDisplaySurface(d,ds,r,u);
    if (SUCCEEDED(h) && (ds->ddsCaps.dwCaps&DDSCAPS_PRIMARYSURFACE)) {
        releaseBuffer(&hintBuffer);
        releaseBuffer(&speechBuffer);
        releaseBuffer(&menuBuffer);
        releaseBuffer(&fairyBuffer);
        releaseBuffer(&sightBuffer);
        releaseBuffer(&meterBuffer);
        for (int i=0;i<3;i++) releaseBuffer(&iconBuffers[i]);
        iconSurfaceFailed=0;
        driver=d;
        if (copia) { IDirectDrawSurface4_Release(copia); copia=NULL; }
        if (desk) {IDirectDrawSurface4_Release(desk);desk=NULL;}
        if (splash) {IDirectDrawSurface4_Release(splash);splash=NULL;}
        chapterCard=finishChapter=0;
        skipVisible=0;
        back=NULL;
        if ((*r)->lpVtbl!=&superficie.v) {
            COPIAR(superficie,(*r));
            ss=superficie.v;
            superficie.v.Flip=presentar;
            superficie.v.Blt=copiar;
            superficie.v.GetAttachedSurface=obtener;
            (*r)->lpVtbl=&superficie.v;
        }
    }
    return h;
}

static HRESULT WINAPI consultar(IDirectDraw *d,REFIID id,void **r) {
    HRESULT h=dd.QueryInterface(d,id,r);
    if (SUCCEEDED(h) && IsEqualGUID(id,&IID_IDirectDraw4)) {
        IDirectDraw4 *a=*r;
        if (a->lpVtbl!=&pantalla.v) {
            COPIAR(pantalla,a);
            dd4=pantalla.v;
            pantalla.v.CreateSurface=crear;
            if (requestedWindow()) {
                pantalla.v.EnumDisplayModes=windowModes;
                pantalla.v.SetCooperativeLevel=windowCooperation;
                pantalla.v.SetDisplayMode=windowMode;
            }
            a->lpVtbl=&pantalla.v;
        }
    }
    return h;
}

HRESULT WINAPI SimonCreate(GUID *id,IDirectDraw **r,IUnknown *u) {
    HRESULT h=DirectDrawCreate(id,r,u);
    if (SUCCEEDED(h) && (*r)->lpVtbl!=&inicial.v) {
        selectTempleModel();
        selectTempleTiming();
        if (opcion("SIMON_INTRO_CAMERAS") &&
            !memcmp((void*)0x5b9fa0,"\xa1\x7c\x04\x69\x00\x85\xc0\x74\x02\xff\xe0\xe9",12))
            *(CameraUpdate*)0x69047c=updateGlide;
        chakaraSight=opcion("SIMON_CHAKARA_SIGHT");
        detectorSignal=opcion("SIMON_DETECTOR_SIGNAL");
        pickupFlight=opcion("SIMON_PICKUP_FLIGHT");
        detectorAim=opcion("SIMON_DETECTOR_AIM") &&
            !memcmp((void*)0x5b9fb0,"\xa1\x80\x04\x69\x00\x85\xc0\x74\x02\xff\xe0\xe9",12);
        if (detectorAim) *(void (__attribute__((thiscall)) **)(BYTE*))0x690480=updateThrow;
        deepBuffer=opcion("SIMON_DEPTH_BUFFER");
        introEdit=opcion("SIMON_INTRO_EDIT");
        eyeLight=opcion("SIMON_EYE_LIGHT");
        if ((eyeLight || introEdit || opcion("SIMON_CAMERA_CLIP") || opcion("SIMON_CAMERA_PEEK") ||
             opcion("SIMON_FREE_CAMERA") || opcion("SIMON_MOUSE_CAMERA") ||
             opcion("SIMON_MOUSE_LOOK") || opcion("SIMON_CHAKARA"))
            && *(BYTE*)0x4a691f==0xe8 &&
            *(int*)0x4a6920==0x5b9e38-0x4a6924 &&
            !memcmp((void*)0x5b9e38,"\x60\xa1\x74\x04\x69\x00",6)) {
            cameraClip=opcion("SIMON_CAMERA_CLIP");
            peekEnabled=opcion("SIMON_CAMERA_PEEK");
            freeCamera=opcion("SIMON_FREE_CAMERA");
            mouseCamera=opcion("SIMON_MOUSE_CAMERA") && opcion("SIMON_RATON");
            mouseLook=opcion("SIMON_MOUSE_LOOK") && opcion("SIMON_RATON");
            chakaraEnabled=opcion("SIMON_CHAKARA");
            *(void (WINAPI **)(BYTE*))0x690474=beforeCamera;
        }
        COPIAR(inicial,(*r));
        dd=inicial.v;
        inicial.v.QueryInterface=consultar;
        (*r)->lpVtbl=&inicial.v;
    }
    return h;
}
HRESULT WINAPI SimonEnumerate(LPDDENUMCALLBACKA cb,void *arg) {
    return DirectDrawEnumerateA(cb,arg);
}
