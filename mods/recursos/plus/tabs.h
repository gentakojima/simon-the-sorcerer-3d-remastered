/* Mods 026–027. The native interface continues to own items, spell slots,
   save names, confirmations and page turns. Settings pauses that interface. */
enum { DISK=1, INVENTORY, SETTINGS, CLOSE_BOOK, HISTORY };
typedef void (__attribute__((thiscall)) *BookMethod)(BYTE*);
typedef void (__attribute__((thiscall)) *BookClick)(BYTE*,float,float);
static int requestedPage;
static DWORD pageTime;
static int editingName(void) {
    return abierto && FLAG(114)==2 && FLAG(143)==11 && *(WORD*)0x66c07e;
}
static void openPage(int page) {
    requestedPage=page;
    pageTime=GetTickCount();
}
static int currentPage(void) {return FLAG(114)==2?DISK:INVENTORY;}
static int gameBook(void) {return FLAG(512)!=14 && FLAG(512)!=0;}
static int canTurn(void) {return abierto && !CAMPO(BYTE,0x6c9);}
static int handlePage(void) {
    if (!requestedPage) return 0;
    if (GetTickCount()-pageTime>6000) {requestedPage=0;return 0;}
    if (!canTurn()) return 0;
    int page=requestedPage;
    if (editingName()) {
        /* Cancel an unfinished name through the normal editor. */
        if (!enviadas[VK_ESCAPE]) pulsar(VK_ESCAPE);
        return 0;
    }
    requestedPage=0;
    if (page==SETTINGS) return 1;
    if (page==CLOSE_BOOK) {
        ((BookMethod)0x419010)(juego);
        return 0;
    }
    if (page==currentPage()) {
        ((BookMethod)0x41f6a0)(juego);
        CAMPO(int,0x28fc)=page;
        ((BookMethod)0x41fd60)(juego);
        return 0;
    }
    ((BookMethod)0x41f6a0)(juego);
    CAMPO(int,0x28fc)=page;
    ((BookMethod)0x41fd60)(juego);
    ((BookMethod)0x426970)(juego);
    return 0;
}
static RECT tabRect(int page) {
    int w=deskWidth(),x=(ancho-w)/2;
    int y=alto*15/1000,b=alto*85/1000;
    if (page==HISTORY) {
        if (w*10<alto*17)
            return (RECT){x+w*113/1000,alto*854/1000,x+w*275/1000,alto*927/1000};
        return (RECT){x+w*16/1000,y,x+w*155/1000,b};
    }
    if (page==CLOSE_BOOK) {
        if (w*10<alto*17)
            return (RECT){x+w*725/1000,alto*854/1000,x+w*887/1000,alto*927/1000};
        return (RECT){x+w*852/1000,y,x+w*984/1000,b};
    }
    /* Leave the animated lower page edge fully visible. */
    int width=nativeWidth()*162/1000;
    int left=(ancho-nativeWidth())/2+nativeWidth()*311/1000-width*3/2;
    left+=(page-1)*width;
    return (RECT){left,y,left+width,b};
}
static int overTab(int settings) {
    if (dispositivo!=RATON && !settings) return 0;
    for (int i=1;i<=HISTORY;i++) {
        if (i==HISTORY && (!historyEnabled || editingName())) continue;
        if (i<CLOSE_BOOK && (!bookTabs || !gameBook())) continue;
        RECT r=tabRect(i);
        if (px>=r.left && px<r.right && py>=r.top && py<r.bottom) return i;
    }
    return 0;
}
static void drawTab(int tab,int active,int focus) {
    static Surf *tabs[6];
    static int codes[6];
    static const char *names[]={"","Save/Load","Inventory","Settings","Close Book","History"};
    RECT r=tabRect(tab);
    int w=r.right-r.left,h=r.bottom-r.top;
    if (!tabs[tab]) tabs[tab]=lienzo(w,h);
    Surf *s=tabs[tab];
    if (!s) return;
    int code=1+active+2*focus;
    if (codes[tab]!=code) {
        HDC dc;
        if (FAILED(IDirectDrawSurface4_GetDC(s,&dc))) return;
        int clamp=tab==CLOSE_BOOK;
        int red=active || clamp;
        COLORREF edge=RGB(83,42,19),gold=RGB(232,176,77),ink=red?RGB(255,235,172):RGB(68,31,16);
        COLORREF fill=red?(focus?RGB(158,55,33):RGB(109,30,26)):
                              (focus?RGB(255,228,149):RGB(222,177,106));
        int inset=max(2,h/17);
        RECT box={0,0,w,h};
        fondo(dc,box,edge);InflateRect(&box,-inset,-inset);
        shape(dc,box,h/4,fill,focus?RGB(255,243,186):gold);
        InflateRect(&box,-inset,-inset);
        HBRUSH b=CreateSolidBrush(red?gold:RGB(143,84,38));
        FrameRect(dc,&box,b);DeleteObject(b);
        int d=max(2,h/15);
        for (int j=0;j<2;j++) {
            int cx=j?w-4*inset:4*inset,cy=h/2;
            POINT points[]={{cx-d,cy},{cx,cy-d},{cx+d,cy},{cx,cy+d}};
            HBRUSH jewel=CreateSolidBrush(red?gold:RGB(119,52,24));
            HGDIOBJ ob=SelectObject(dc,jewel),op=SelectObject(dc,GetStockObject(NULL_PEN));
            Polygon(dc,points,4);SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(jewel);
        }
        InflateRect(&box,-inset*3,0);
        rotulo(dc,box,names[tab],h*45/100,ink);
        IDirectDrawSurface4_ReleaseDC(s,dc);codes[tab]=code;
    }
    ss.Blt(back,&r,s,NULL,DDBLT_WAIT,NULL);
}
static void drawTabs(int settings,int focus) {
    if (bookTabs && gameBook()) for (int i=DISK;i<=SETTINGS;i++)
        drawTab(i,i==(settings?SETTINGS:currentPage()),focus==i);
    if (historyEnabled && !editingName()) drawTab(HISTORY,0,focus==HISTORY);
    drawTab(CLOSE_BOOK,0,focus==CLOSE_BOOK);
}
static void nativeMouse(int press,int editing) {
    int w=nativeWidth();
    int hit=overTab(0);
    float x=limitar((px-(ancho-w)/2)*baseX/w,1,baseX-1),y=limitar(py*baseY/alto,1,baseY-1);
    /* Keep hover in sync with the original 3D selection. */
    if (hit && hit<=SETTINGS) {x=baseX*(.196f+.115f*(hit-1));y=baseY*.054f;}
    else if (hit>=CLOSE_BOOK || editing) x=y=1;
    *(float*)0x67c1f8=x;*(float*)0x67c1fc=y;
    if (!press || !canTurn()) return;
    if (hit) {openPage(hit);return;}
    if (!editing && px>=(ancho-w)/2 && px<(ancho+w)/2)
        ((BookClick)0x4179d0)(juego,x,y);
}
/* Only a clipped, decorative fragment of the left page exists at 4:3.
   Restore the facing page without covering the game's selectable page. */
static void facingPage(void) {
    static Surf *folio;
    static int loaded;
    int right=(ancho-nativeWidth())/2+nativeWidth()*139/1000;
    int h=alto*574/1000,w=min(h*2/3,right-(ancho-deskWidth())/2-alto/32);
    if (w<h/2 || !paintedDesk || !gameBook()) return;
    if (!loaded) {
        Picture pic=loadPicture(L"FolioHD.png",1024,1536);
        if (!pic.pixels) {loaded=1;return;}
        folio=lienzo(w,h);
        HDC dc;
        if (folio && SUCCEEDED(IDirectDrawSurface4_GetDC(folio,&dc))) {
            BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            b.bmiHeader.biWidth=pic.w;b.bmiHeader.biHeight=-pic.h;
            b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
            SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
            StretchDIBits(dc,0,0,w,h,0,0,pic.w,pic.h,pic.pixels,&b,DIB_RGB_COLORS,SRCCOPY);
            IDirectDrawSurface4_ReleaseDC(folio,dc);
        } else if (folio) {IDirectDrawSurface4_Release(folio);folio=NULL;}
        free(pic.pixels);loaded=1;
    }
    if (folio) {
        int y=alto*49/1000;
        RECT r={right-w,y,right,y+h};
        ss.Blt(back,&r,folio,NULL,DDBLT_WAIT,NULL);
    }
}
