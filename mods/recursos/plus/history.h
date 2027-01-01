/* Mod 031. A bounded, per-session transcript. Never read unchosen
   responses or future lines from the script. Store Unicode, not game
   pointers, so changing rooms and unloading a scene is harmless. */
enum { KEEP_LINES=200 };
typedef struct {
    WCHAR text[LINE_LEN];
    const char *speaker;
    unsigned sequence;
    BYTE skipped;
} HistoryLine;
static struct {
    HistoryLine entries[KEEP_LINES];
    unsigned total;
    int count,head;
} history;
static unsigned transcriptLine;
static HistoryLine *historyAt(int index) {
    return &history.entries[(history.head+index)%KEEP_LINES];
}
static const char *actorLabel(const char *actor) {
    if (!stricmp(actor,"simon") || !stricmp(actor,"SimonSkin3"))
        return FLAG(512)==2?"Sordid":"Simon";
    if (!stricmp(actor,"Fairy_fhed")) return "Fairy";
    if (!stricmp(actor,"open2_runtbod27")) return "Runt";
    if (!stricmp(actor,"open3_sorsordybod01")) return "Sordid";
    if (!stricmp(actor,"OPEN_melhed")) return "Melissa";
    if (!stricmp(actor,"OPEN_calhed01")) return "Calypso";
    return "";
}
static void rememberLine(const char *speaker,const WCHAR *line,int skipped) {
    if (history.count==KEEP_LINES) history.head=(history.head+1)%KEEP_LINES;
    else history.count++;
    HistoryLine *entry=historyAt(history.count-1);
    entry->sequence=++history.total;
    entry->skipped=skipped;
    entry->speaker=speaker;
    lstrcpynW(entry->text,line,LINE_LEN);
}
static void WINAPI recordDialogue(const char *text,const char *actor,BYTE *task) {
    messageOwner=task;
    transcriptLine=0;
    if (!historyEnabled || !text || !*text) return;
    WCHAR line[LINE_LEN];
    int length=MultiByteToWideChar(scriptEncoding(),0,text,-1,line,LINE_LEN);
    if (!length) return;
    int used=0,space=0;
    for (int i=0;i<length-1;i++) {
        if (line[i]<=32) {space=used!=0;continue;}
        if (space) line[used++]=' ';
        space=0;
        line[used++]=line[i];
    }
    line[used]=0;
    if (!used || !lstrcmpiW(line,L"NULL") || !lstrcmpW(line,L"-")) return;
    rememberLine(actorLabel(actor),line,skip.fast);
    transcriptLine=history.total;
}
static void markSkipped(void) {
    if (historyEnabled && transcriptLine && transcriptLine==history.total) historyAt(history.count-1)->skipped=1;
}
static int middleDown(void) {
    return raton && (GetAsyncKeyState(VK_MBUTTON)&0x8000) && cursorOverGame();
}
static int historyDown(void) {
    return (GetAsyncKeyState('H')&0x8000) || middleDown();
}
static int historyRequest(void) {
    static int held;
    int now=!!(GetAsyncKeyState('H')&0x8000),press=now&&!held;
    held=now;
    int gesture=sprintGesture(&sprint,middleDown(),
        sprintEnabled && mundo && playableScene() && !choosing && !panel && !apuntando && !skip.fast,
        historyEnabled,ahora);
    sprintClick=gesture>0;
    if (gesture<0) press=1;
    return historyEnabled && press && !skip.fast && !editingName() && !panel &&
        !CAMPO(BYTE,0x6bd) && FLAG(512) && (!libro || abierto);
}
static RECT historyButton(int button) {
    if (button==2) return tabRect(CLOSE_BOOK);
    RECT r=cajaLibro(button?615:234,791,155,66);
    OffsetRect(&r,libroX,libroY);
    return r;
}
static int historyHit(void) {
    for (int i=0;i<3;i++) {
        RECT r=historyButton(i);
        if (PtInRect(&r,(POINT){px,py})) return i;
    }
    return -1;
}

typedef struct {
    int column[KEEP_LINES+2], height[KEEP_LINES], columns;
    HFONT font;
} Pagination;
static int historyPage(Surf *s,HBITMAP art,Pagination *layout,int page,int hit) {
    HDC dc;
    if (FAILED(IDirectDrawSurface4_GetDC(s,&dc))) return -1;
    HDC src=CreateCompatibleDC(dc);
    HGDIOBJ bitmap=SelectObject(src,art);
    BITMAP bm;
    GetObject(art,sizeof bm,&bm);
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    StretchBlt(dc,0,0,libroW,libroH,src,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
    SelectObject(src,bitmap);DeleteDC(src);
    HGDIOBJ old=SelectObject(dc,layout->font);
    COLORREF ink=RGB(54,30,18),red=RGB(117,31,20),gold=RGB(164,104,35);
    SetBkMode(dc,TRANSPARENT);
    int lineHeight=libroH/32,gap=libroH/56;
    RECT bounds=cajaLibro(154,192,310,574);
    UINT style=DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_EDITCONTROL;
    if (!layout->columns) {
        int col=0,y=0;
        for (int i=0;i<history.count;i++) {
            RECT t=bounds;
            int h=DrawTextW(dc,historyAt(i)->text,-1,&t,style|DT_CALCRECT);
            h+=lineHeight+gap;
            if (y && y+h>bounds.bottom-bounds.top) {
                layout->column[++col]=i;
                y=0;
            }
            layout->height[i]=h;
            y+=h;
        }
        layout->columns=col+1;
        layout->column[col+1]=layout->column[col+2]=history.count;
        page=col/2;
    }
    for (int side=0;side<2;side++) {
        int x=side?535:154,column=2*page+side;
        char count[64];
        snprintf(count,sizeof count,"%d   /   %d",page+1,(layout->columns+1)/2);
        rotulo(dc,cajaLibro(x,108,310,57),side?count:"Dialogue history",libroH/27,red);
        fondo(dc,cajaLibro(x+12,168,286,2),gold);
        int y=bounds.top;
        int left=x*libroW/1000, right=left+(bounds.right-bounds.left);
        if (!history.count && !side)
            rotulo(dc,cajaLibro(x,391,310,75),"No dialogue yet",libroH/29,ink);
        for (int i=layout->column[column];i<layout->column[column+1];i++) {
            HistoryLine *line=historyAt(i);
            WCHAR label[132];
            const char *name=translated(line->speaker);
            char id[192];
            snprintf(id,sizeof id,"%03u   %s",line->sequence,name);
            localized(label,132,id);
            RECT tag={left,y,right,y+lineHeight};
            SetTextColor(dc,red);
            DrawTextW(dc,label,-1,&tag,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
            if (line->skipped) {
                localized(label,132,"Skipped");
                SetTextColor(dc,RGB(121,69,32));
                DrawTextW(dc,label,-1,&tag,DT_RIGHT|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
            }
            RECT text={left,y+lineHeight,right,min(bounds.bottom,y+layout->height[i]-gap+1)};
            SetTextColor(dc,ink);
            DrawTextW(dc,line->text,-1,&text,style);
            y+=layout->height[i];
        }
        fondo(dc,cajaLibro(x+12,774,286,2),gold);
        int enabled=side?2*page+2<layout->columns:page>0;
        RECT b=historyButton(side);
        OffsetRect(&b,-libroX,-libroY);
        if (enabled) shape(dc,b,libroH/49,hit==side?RGB(154,55,33):red,gold);
        rotulo(dc,b,side?"Newer":"Older",libroH/32,enabled?RGB(255,239,181):RGB(140,106,65));
    }
    SelectObject(dc,old);
    IDirectDrawSurface4_ReleaseDC(s,dc);
    return page;
}

static void showHistory(void) {
    benchmarkPaused=1;
    if (!historyEnabled || skip.fast) return;
    HBITMAP art=LoadImageW(NULL,L"LibroHD.bmp",IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
    if (!art) return;
    libroW=min(ancho,alto*16/9);libroH=min(alto,ancho*9/16);
    libroX=(ancho-libroW)/2;libroY=(alto-libroH)/2;
    Surf *pages=lienzo(libroW,libroH);
    if (!pages) {DeleteObject(art);return;}
    Pagination layout={0};
    layout.font=CreateFontW(-max(13,libroH/37),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Tahoma");
    alPulsar=andando=mantener=apuntando=0;
    memset(hasta,0,sizeof hasta);emitir();
    int page=0,focus=-1,dirty=1,mouse=dispositivo==RATON,done=0;
    int previous=entradaLibro()|(historyDown()<<13);
    DWORD released=0;
    RECT dst={libroX,libroY,libroX+libroW,libroY+libroH};
    for (;;) {
        MSG msg;int delta=0;
        while (PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) {
            if (msg.message==WM_QUIT || msg.message==WM_CLOSE) {
                PostMessageW(*(HWND*)0x68f1c8,WM_CLOSE,0,0);
                goto finish;
            }
            if (msg.message==WM_MOUSEWHEEL) delta=GET_WHEEL_DELTA_WPARAM(msg.wParam)>0?-1:1;
            else if (msg.message<WM_KEYFIRST || msg.message>WM_KEYLAST) DispatchMessageW(&msg);
        }
        DWORD pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        int keys=entradaLibro()|(historyDown()<<13),press=keys&~previous;
        previous=keys;
        if (pid!=GetCurrentProcessId()) {Sleep(40);continue;}
        if (done) {
            if (!keys || GetTickCount()-released>1200) break;
            Sleep(10);continue;
        }
        POINT pt;
        if (raton && gameCursor(&pt) && (pt.x!=px || pt.y!=py || press&32)) {
            px=pt.x;py=pt.y;mouse=1;
        }
        if (press&~32) mouse=0;
        int hit=mouse?historyHit():-1;
        if (hit!=focus) {focus=hit;dirty=1;}
        if (press&(1|4) || ((press&32) && hit==0)) delta=-1;
        if (press&(2|8) || ((press&32) && hit==1)) delta=1;
        if (press&(16|64|128|256|1024|4096|8192) || ((press&32) && hit==2)) {
            done=1;released=GetTickCount();continue;
        }
        if (delta && layout.columns) {
            int target=limitar(page+delta,0,(layout.columns-1)/2);
            if (target!=page) {page=target;dirty=1;}
        }
        if (dirty) {
            page=historyPage(pages,art,&layout,page,hit);
            if (page<0) break;
            dirty=0;
        }
        DDBLTFX fx={0};fx.dwSize=sizeof fx;
        ss.Blt(back,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
        ss.Blt(back,&dst,pages,NULL,DDBLT_WAIT,NULL);
        drawTab(CLOSE_BOOK,0,hit==2);
        if (mouse) puntero();
        if (FAILED(flipFrame(primaria,NULL,DDFLIP_WAIT))) break;
        Sleep(10);
    }
finish:
    DeleteObject(layout.font);DeleteObject(art);
    IDirectDrawSurface4_Release(pages);
    ahora=GetTickCount();skip.down=0;skip.previous=1;
    pulsado=anterior=dere=derAnterior=0;
    *(BYTE*)0x67c4ed=1;
}
