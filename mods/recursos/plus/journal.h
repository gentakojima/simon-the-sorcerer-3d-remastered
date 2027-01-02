/* Mod 033. A single modal book. The engine is suspended during browsing.
   Its existing serializers, held-item code and combination scripts remain
   authoritative. Changing a tab never invokes a native page turn. */
#include "journal_draw.h"
#include "journal_controls.h"
#include "journal_pages.h"
#include "journal_items.h"
#include "journal_saves.h"
#include "journal_input.h"
static int leavingJournal,pendingLoad,waitingForMenu;
static DWORD loadRequested;
static BYTE *heldBeforeBook;
static int pauseFlyby,cleanJournal;

/* 053. While the modal book is open, WaitFrames in OPENFLY is suspended.
   The next engine update (46de92) would otherwise advance the camera by
   the entire time spent reading. Rebase its last sample, including the
   high counter word, without changing either accumulated scene time. */
static void resumeFlyby(void) {
    LARGE_INTEGER tick;
    if (!pauseFlyby || gameBook() || !QueryPerformanceCounter(&tick)) return;
    float unit=CAMPO(float,0x2bc);
    if (unit>0 && CAMPO(float,0x2c0)!=-1.f) {
        CAMPO(float,0x2c0)=(float)((double)tick.LowPart*unit-CAMPO(float,0x2d0));
        CAMPO(LONG,0x2d4)=tick.HighPart;
    }
}

static int prepareJournal(void) {
    return readSettings() && journalAssets();
}
static int paintJournal(void) {
    if (FAILED(ss.Blt(spread,NULL,paper,NULL,DDBLT_WAIT,NULL))) return 0;
    HDC dc;
    if (FAILED(IDirectDrawSurface4_GetDC(spread,&dc))) return 0;
    SetViewportOrgEx(dc,(deskSpan-libroW)/2,0,NULL);
    SetBkMode(dc,TRANSPARENT);
    jb.count=0;
    journalIndex(dc);
    if (jb.guideTab) journalControls(dc);
    else if (jb.page==SETTINGS) journalSettings(dc);
    else if (jb.page==HISTORY) journalHistory(dc);
    else if (jb.page==INVENTORY) journalItems(dc);
    else journalSaves(dc);
    SetViewportOrgEx(dc,0,0,NULL);
    IDirectDrawSurface4_ReleaseDC(spread,dc);
    jb.dirty=0;
    return 1;
}
static void displayJournal(int cursorOn) {
    int left=(ancho-deskSpan)/2;
    RECT dst={left,libroY,left+deskSpan,libroY+libroH};
    if (left || libroY) {
        DDBLTFX fx={0};fx.dwSize=sizeof fx;fx.dwFillColor=0x100b0b;
        ss.Blt(back,NULL,NULL,NULL,DDBLT_WAIT|DDBLT_COLORFILL,&fx);
    }
    ss.Blt(back,&dst,spread,NULL,DDBLT_WAIT,NULL);
    if (cursorOn && jb.drag.moved) {
        int size=libroH/14;
        HDC dc;
        if (SUCCEEDED(IDirectDrawSurface4_GetDC(back,&dc))) {
            drawBadge(dc,&draggedIcon,px+size*2/3,py+size*2/3,size);
            IDirectDrawSurface4_ReleaseDC(back,dc);
        }
    }
    if (cursorOn) puntero();
}
static int journalKeys(void) {
    return entradaLibro()|(historyDown()<<13)|
        ((!!(GetAsyncKeyState(VK_PRIOR)&0x8000))<<14)|
        ((!!(GetAsyncKeyState(VK_NEXT)&0x8000))<<15)|
        ((!!(GetAsyncKeyState('C')&0x8000))<<16)|
        ((!!(GetAsyncKeyState(VK_LMENU)&0x8000))<<17)|
        ((!!(GetAsyncKeyState(VK_BACK)&0x8000))<<18);
}
static int journalKeyCommand(int p) {
    int naming=jb.modal==NAMING;
    int shift=!!(GetAsyncKeyState(VK_SHIFT)&0x8000);
    if (p && jb.guideTab) {
        if (p&32) return journalAction(hitJournal(),1);
        jb.mouse=0;jb.dirty=1;
        if (p&(64|128|256|1024|131072|262144)) switchJournal(SETTINGS);
        else if (p&(4|8|2048|65536)) {
            int previous=(p&4) || (shift && (p&(2048|65536)));
            selectGuideTab(JMOUSE+(jb.guideTab-JMOUSE+(previous?2:1))%3);
        } else if (p&(1|2|16|4096|16384|32768))
            turnJournal(p&(1|16384)?-1:1);
        return KEEP_READING;
    }
    if (p&(64|1024|131072)) {
        if (jb.modal) return journalAction(JCANCEL,0);
        if ((p&131072) && jb.page==INVENTORY && jb.items && jb.object[jb.item]!=jb.hand)
            return journalAction(JCOMBINE,0);
        return FINISH_BOOK;
    }
    if (p&32) {
        if (raton) return journalAction(hitJournal(),1);
        return KEEP_READING;
    }
    if (!p) return KEEP_READING;
    jb.mouse=0;jb.dirty=1;
    if (naming && p&262144) return journalAction(JDEL,0);
    if (p&(1|2|4|8)) {
        int dx=(p&4)?-1:(p&8)?1:0;
        journalDirection(dx,dx?0:(p&1)?-1:1);
    }
    if (p&(16|4096)) return journalAction(jb.focus,0);
    if (jb.modal) return KEEP_READING;
    if (p&128) return FINISH_BOOK;
    if ((p&8192) && historyEnabled) {
        if (jb.page==HISTORY) return FINISH_BOOK;
        switchJournal(HISTORY);
    } else if (p&256) {
        if (jb.page==SETTINGS) return FINISH_BOOK;
        switchJournal(SETTINGS);
    } else if (p&512) {
        if (jb.page==INVENTORY) return journalAction(JCOMBINE,0);
        switchJournal(SETTINGS);
    } else if (p&(2048|65536)) nextJournalTab(shift);
    else if (p&(16384|32768)) turnJournal(p&16384?-1:1);
    return KEEP_READING;
}
static int browseJournal(void) {
    int previous=journalKeys(),done=0;
    DWORD released=0,repeat=0,presented=0;
    int refresh=1,lastX=0,lastY=0,lastMouse=0,prime=0;
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) {
            if (msg.message==WM_QUIT || msg.message==WM_CLOSE ||
                (msg.message==WM_SYSKEYDOWN && msg.wParam==VK_F4)) return FINISH_GAME;
            if (msg.message==WM_PAINT || msg.message==WM_DISPLAYCHANGE) refresh=1;
            if (done && msg.message>=WM_KEYFIRST && msg.message<=WM_KEYLAST) continue;
            if (msg.message==WM_MOUSEWHEEL && raton && !jb.modal) {
                turnJournal(GET_WHEEL_DELTA_WPARAM(msg.wParam)>0?-1:1);jb.dirty=1;
            } else if (msg.message>=WM_KEYFIRST && msg.message<=WM_KEYLAST) {
                if (jb.modal==NAMING && msg.message==WM_KEYDOWN) TranslateMessage(&msg);
                if (jb.modal==NAMING && msg.message==WM_CHAR && msg.wParam>=32) {
                    journalChar((WCHAR)msg.wParam);
                    jb.focus=JENTER;jb.dirty=1;
                }
            } else if (msg.message<WM_MOUSEFIRST || msg.message>WM_MOUSELAST) DispatchMessageW(&msg);
        }
        DWORD pid=0,now=GetTickCount();
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        int keys=journalKeys(),press=keys&~previous;
        if (pid!=GetCurrentProcessId()) {
            if (jb.drag.source) cancelItemDrag();
            refresh=1;previous=keys;Sleep(35);continue;
        }
        if (done) {
            if (!keys || now-released>950) return done;
            Sleep(8);continue;
        }
        if (keys!=previous) repeat=now+350;
        else if ((keys&15) && (LONG)(now-repeat)>=0) {press|=keys&15;repeat=now+125;}
        previous=keys;
        moveJournalMouse(press&(32|1024));
        if (jb.page==INVENTORY && raton && jb.items)
            done=inventoryMouse(keys,&press);
        if (!done) done=journalKeyCommand(press);
        if (done) {released=now;continue;}
        /* A stationary spread needs no continuous full-screen copies. Keep
           polling input and repaint at once on changes or focus return. */
        int moved=lastMouse!=jb.mouse || (jb.mouse && (lastX!=px || lastY!=py));
        /* Drain queued presents on opening or changing a page, even if
           the pointer stays still after a long middle-button press. */
        if (refresh || jb.dirty) prime=4;
        if (!prime && !moved && now-presented<500) {Sleep(8);continue;}
        if (prime) --prime;
        if (jb.dirty && !paintJournal()) return FINISH_BOOK;
        refresh=0;lastX=px;lastY=py;lastMouse=jb.mouse;presented=now;
        displayJournal(jb.mouse);
        if (FAILED(flipFrame(primaria,NULL,DDFLIP_WAIT))) return FINISH_BOOK;
        Sleep(10);
    }
}
static void leaveJournal(int result) {
    if (jb.changed) guardarLibro();
    if (jb.pagination.font) DeleteObject(jb.pagination.font);
    jb.pagination.font=NULL;
    ahora=GetTickCount();skip.down=0;skip.previous=1;
    pulsado=anterior=dere=derAnterior=0;
    *(BYTE*)0x67c4ed=1;
    *(BYTE*)0x66c1b8=0;
    requestedPage=0;
    if (result==FINISH_GAME) {
        if (jb.backend) ((BookMethod)0x4190a0)(juego);
        PostQuitMessage(0);
        return;
    }
    if (result==FINISH_LOAD) {
        if (jb.backend) *(WORD*)0x5dbd44=(WORD)(jb.slot+1);
        else {
            /* Enter DisplaySavedGames through the menu script. The menu
               ignores an injected confirmation until the previous key has
               been released. Finish it directly once it has faded in. */
            pendingLoad=jb.slot+1;waitingForMenu=1;loadRequested=ahora;
            if (!CAMPO(BYTE,0x6ed)) {pulsar(VK_RETURN);emitir();}
        }
    }
    if (jb.backend && result!=FINISH_COMBINE) {
        leavingJournal=1;
        ((BookMethod)0x419010)(juego);
    }
    displayJournal(0);
}
static void openJournal(int page,int backend) {
    benchmarkPaused=1;
    if (!prepareJournal()) return;
    memset(&jb,0,sizeof jb);
    jb.option=guidePosition();
    jb.backend=backend;jb.inGame=gameBook();jb.reading=jb.inGame&&!backend;
    jb.mouse=dispositivo==RATON && raton;
    jb.canSave=indexJournal(1) && backend && jb.inGame && CAMPO(BYTE,0x82);
    if (backend && jb.inGame) {
        readInventory();
        /* StartInterface defaults to the first icon even when opened
           on a different tab. Keep the player's previous choice. */
        for (int i=0;i<jb.items;i++) if (jb.object[i]==heldBeforeBook) {
            jb.item=i;
            if (jb.hand!=heldBeforeBook) selectInventory(i,0,0);
            break;
        }
        /* UseItem may reopen the book without a frame back in the world.
           In that case the combination script now owns the held item. */
        heldBeforeBook=NULL;
    }
    if (!jb.inGame) {
        for (int i=0;i<JB_SLOTS;i++)
            if (jb.saves[i].available && (!jb.saves[jb.slot].available ||
                 CompareFileTime(&jb.saves[i].modified,&jb.saves[jb.slot].modified)>0)) jb.slot=i;
    }
    alPulsar=andando=mantener=apuntando=panel=0;
    memset(hasta,0,sizeof hasta);memset(necesarias,0,sizeof necesarias);emitir();
    jb.pagination.font=journalFont(28,0);
    if (!journalTabAllowed(page)) page=jb.reading?SETTINGS:DISK;
    switchJournal(page);
    if (jb.page==INVENTORY && backend && jb.inGame) {
        readPairResult();journalFocus();
    }
    else inventoryPair.pending=0;
    if (!paintJournal()) {leaveJournal(FINISH_BOOK);return;}
    if (jb.mouse) moveJournalMouse(1);
    jb.previewPending=0; /* The pointer may still be over the old drop slot. */
    Surf *scene=NULL;
    if (pauseFlyby && !jb.inGame && !backend) {
        scene=lienzo(ancho,alto);
        if (scene && FAILED(ss.Blt(scene,NULL,back,NULL,DDBLT_WAIT,NULL))) {
            IDirectDrawSurface4_Release(scene);scene=NULL;
        }
    }
    int result=browseJournal();
    leaveJournal(result);
    if (scene) {
        if (result==FINISH_BOOK && SUCCEEDED(ss.Blt(back,NULL,scene,NULL,DDBLT_WAIT,NULL))) {
            drawMenu();
            if (jb.mouse) puntero();
        }
        IDirectDrawSurface4_Release(scene);
    }
    if (!jb.inGame && result==FINISH_BOOK && pauseFlyby) {
        cleanJournal=2;
        resumeFlyby();
    }
}
static void requestJournal(int page) {
    if (mundo && !abierto) {
        openPage(page);pulsar(VK_SPACE);emitir();
    } else openJournal(page,0);
}
/* Some unsuccessful attempts play a spoken reply. The script owns the
   book until InteractionOn, so keep its contents visible without entering
   browseJournal again or accepting a second inventory action. */
static void waitForPair(void) {
    BYTE *line=CAMPO(BYTE,0x6bc)?CAMPO(BYTE*,0x624):NULL;
    WCHAR text[LINE_LEN]={0};
    if (line && textos) decodeLine(text,line);
    if (jb.pairSpeaking!=!!line || lstrcmpW(jb.pairLine,text)) {
        jb.pairSpeaking=!!line;
        lstrcpyW(jb.pairLine,text);
        jb.dirty=1;
    }
    if (jb.dirty) paintJournal();
    int click=raton && (GetAsyncKeyState(VK_LBUTTON)&0x8000) && cursorOverGame();
    int down=click || ((GetAsyncKeyState(VK_RETURN)|GetAsyncKeyState(VK_LCONTROL))&0x8000);
    if (canSkip && line && down && !skip.previous) {
        finishLine(0);
        /* Stop just the active voice sample using the game's own method.
           Ending the script wait alone leaves the audio playing. */
        BYTE *audio=*(BYTE**)0x67c0c8;
        if (audio) ((BookMethod)0x476fb0)(audio);
    }
    skip.previous=down;
    if (raton && line && canSkip) {
        POINT pt;
        if (gameCursor(&pt) && (pt.x!=px || pt.y!=py)) {
            px=limitar(pt.x,0,ancho-1);py=limitar(pt.y,0,alto-1);
            jb.mouse=1;
        }
    }
    displayJournal(line && canSkip && jb.mouse);
}
static int journalBackend(void) {
    if (pendingLoad && (ahora-loadRequested>8000 || gameBook())) pendingLoad=0;
    if (pendingLoad && !CAMPO(BYTE,0x6c8)) {
        emitir();
        if (waitingForMenu && CAMPO(BYTE,0x6ed) && !CAMPO(BYTE,0x718) && !CAMPO(BYTE,0x719)) {
            FLAG(197)=2;
            ((BookMethod)0x45b950)(juego);
            waitingForMenu=0;
        }
        displayJournal(0);
        return 1;
    }
    if (!CAMPO(BYTE,0x6c8)) {
        if (mundo || menu) inventoryPair.pending=0;
        if (mundo) heldBeforeBook=CAMPO(BYTE*,0x28c8);
        else if (menu) heldBeforeBook=NULL;
        leavingJournal=0;return 0;
    }
    if (!prepareJournal()) return 0;
    if (leavingJournal || !canTurn()) {
        if (leavingJournal) displayJournal(0);
        else if (inventoryPair.pending) waitForPair();
        else {
            ss.Blt(spread,NULL,paper,NULL,DDBLT_WAIT,NULL);
            displayJournal(0);
        }
        return 1;
    }
    if (pendingLoad && !gameBook()) {
        *(WORD*)0x5dbd44=(WORD)pendingLoad;pendingLoad=0;
        leavingJournal=1;
        ((BookMethod)0x419010)(juego);
        displayJournal(0);
        return 1;
    }
    int page=requestedPage && ahora-pageTime<=6000?requestedPage:gameBook()?INVENTORY:DISK;
    requestedPage=0;
    openJournal(page,1);
    return 1;
}
