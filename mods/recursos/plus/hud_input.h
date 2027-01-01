/* The wheel belongs to the foreground game window only. The journal and
   history read their wheel events in their own modal message loops. */
#include <commctrl.h>
static HWND wheelWindow;
static int focusWheel,itemWheel;
static int travelActive,travelWheel;
/* 090. The old 640x480 child window and status bar still receive mouse
   messages even though DirectDraw paints the whole display. Treat all
   three client areas as one. A right drag must never call the default
   window procedure's context menu, even under a fixed camera.
   Keep polling for DirectInput. No capture, nested loop or cursor clip. */
static int cancelRight;
static void interruptRight(void) {
    drag.held=drag.hand=drag.moved=0;
    cancelRight=1;
}
static int rightMessage(UINT msg,LPARAM pos) {
    if (!mouseCamera) return 0;
    if (msg==WM_RBUTTONDOWN || msg==WM_RBUTTONDBLCLK) {
        if (actionMenu() && !menuPress && GetForegroundWindow()==wheelWindow) {
            menuPress=1;
            menuChoice=-1;
        }
        return 1;
    }
    /* A keyboard context-menu request uses (-1,-1). */
    return msg==WM_RBUTTONUP || (msg==WM_CONTEXTMENU && pos!=(LPARAM)-1);
}
static LRESULT CALLBACK viewChildProc(HWND w,UINT msg,WPARAM key,LPARAM pos,
                                      UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if (msg==WM_NCDESTROY) RemoveWindowSubclass(w,viewChildProc,id);
    else if (rightMessage(msg,pos)) return 0;
    return DefSubclassProc(w,msg,key,pos);
}
static LRESULT CALLBACK focusWindowProc(HWND w,UINT msg,WPARAM key,LPARAM pos,
                                        UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if (guiding && (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN ||
        msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN || msg==WM_MBUTTONDOWN ||
        msg==WM_XBUTTONDOWN || msg==WM_MOUSEWHEEL)) guideInterrupted=1;
    if (msg==WM_NCDESTROY) {
        RemoveWindowSubclass(w,focusWindowProc,id);
        wheelWindow=NULL;
        focusWheel=travelWheel=itemWheel=menuPress=0;
        titleMouse=(TitleInput){0};
    } else if (msg==WM_KILLFOCUS || msg==WM_CANCELMODE || (msg==WM_ACTIVATEAPP && !key)) {
        titleMouse=(TitleInput){0};
        if (mouseCamera) interruptRight();
    } else if (rightMessage(msg,pos)) {
        return 0;
    } else if (titleMouse.screen && (msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK) &&
               GetForegroundWindow()==w) {
        POINT pt=mapWindowPoint((POINT){(short)LOWORD(pos),(short)HIWORD(pos)},0);
        titleDown(&titleMouse,pt.x,pt.y);
    } else if (actionMenu() && !menuPress &&
               (msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK ||
                msg==WM_RBUTTONDOWN || msg==WM_RBUTTONDBLCLK) && GetForegroundWindow()==w) {
        POINT pt=mapWindowPoint((POINT){(short)LOWORD(pos),(short)HIWORD(pos)},0);
        menuPress=1;
        menuChoice=(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK)?actionHit(&popup,pt.x,pt.y):-1;
        return 0;
    } else if (msg==WM_MOUSEWHEEL && travelActive && GetForegroundWindow()==w) {
        travelWheel=limitar(travelWheel+GET_WHEEL_DELTA_WPARAM(key),-4*WHEEL_DELTA,4*WHEEL_DELTA);
        return 0;
    } else if (msg==WM_MOUSEWHEEL && compactActions && hudHover==HUD_HAND &&
               !panel && mundo && !libro && GetForegroundWindow()==w) {
        itemWheel=limitar(itemWheel+GET_WHEEL_DELTA_WPARAM(key),-4*WHEEL_DELTA,4*WHEEL_DELTA);
        return 0;
    } else if (msg==WM_MOUSEWHEEL && focusCount==2 && GetForegroundWindow()==w) {
        /* Bound the accumulator even on high-resolution touchpads. */
        focusWheel=(focusWheel+GET_WHEEL_DELTA_WPARAM(key))%(2*WHEEL_DELTA);
        return 0;
    }
    return DefSubclassProc(w,msg,key,pos);
}
static void listenForWheel(void) {
    if ((!travelActive && (!raton || !(hudExamine || compactActions || menuHD || mouseCamera))) || wheelWindow) return;
    HWND w=*(HWND*)0x68f1c8;
    if (!w || GetWindowThreadProcessId(w,NULL)!=GetCurrentThreadId() ||
        !SetWindowSubclass(w,focusWindowProc,1,0)) return;
    wheelWindow=w;
    if (!mouseCamera) return;
    HWND children[]={*(HWND*)0x68f1cc,*(HWND*)0x68f1d0};
    for (int i=0;i<2;i++) {
        HWND child=children[i];
        if (child && GetParent(child)==w && GetWindowThreadProcessId(child,NULL)==GetCurrentThreadId())
            SetWindowSubclass(child,viewChildProc,1,0);
    }
}
static int playableScene(void) {
    return !CAMPO(BYTE,0x6c8) && !CAMPO(BYTE,0x6c9) && !CAMPO(BYTE,0xae)
        && !CAMPO(BYTE,0x2b08) && !CAMPO(BYTE,0x634) && !CAMPO(BYTE,0x6bd)
        && !(CAMPO(BYTE,0x6bc) && CAMPO(BYTE*,0x624));
}
static void hudInput(void) {
    hudHover=HUD_NONE;
    focusCount=0;
    if ((!hudInventory && !hudExamine) || !mundo || panel || apuntando || choosing ||
        (dere && !compactActions) || !playableScene() || !(CAMPO(float,0x2b0c)>0)) {
        focusWheel=itemWheel=0;
        return;
    }
    /* c08 and c0c are the focus candidates in stable engine order. The
       renderer temporarily swaps them when 2b10 is 2. Check both the live
       candidates and the icons actually shown. Never retain scene pointers. */
    if (hudExamine) {
        BYTE *first=CAMPO(BYTE*,0xc08), *second=CAMPO(BYTE*,0xc0c);
        int alt=CAMPO(int,0x2b10)==2;
        BYTE *top=alt?second:first,*below=alt?first:second;
        if (top && top==CAMPO(BYTE*,0x2b00) && *(BYTE*)0x66ceac) {
            focusCount=1;
            if (below && below!=top && below==CAMPO(BYTE*,0x2b04) && *(BYTE*)0x66cead)
                focusCount=2;
        }
    }
    if (focusCount!=2) focusWheel=0;
    if (focusWheel && !pulsado) {
        CAMPO(int,0x2b10)=cycleFocus(CAMPO(int,0x2b10),&focusWheel,WHEEL_DELTA);
        dispositivo=RATON;
    }
    if (dispositivo==RATON) hudHover=hitHud(px,py,hudInventory,hudExamine,focusCount==2);
    if (hudHover!=HUD_HAND || CAMPO(BYTE,0x2fc)) itemWheel=0;
    if (abs(itemWheel)>=WHEEL_DELTA && !pulsado && !dere && !enviadas['C']) {
        if (itemWheel>0) pulsar(VK_LSHIFT);
        pulsar('C');
        itemWheel+=itemWheel>0?-WHEEL_DELTA:WHEEL_DELTA;
    }
}
static void pressHud(void) {
    alPulsar=andando=mantener=0;
    *(BYTE*)0x67c4ed=1;
    if (hudHover==HUD_HAND) {
        if (bookTabs || shortcuts) openPage(INVENTORY);
        pulsar(VK_SPACE);
    } else if (focusCount) {
        /* The native X handler changes focus before running the object's
           own script. Prime it so the clicked icon is the one examined. */
        CAMPO(int,0x2b10)=beforeExamine(CAMPO(int,0x2b10),hudHover==HUD_OTHER);
        ((BookMethod)0x470d30)(juego);
    }
}
