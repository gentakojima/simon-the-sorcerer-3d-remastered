/* Mod 033. Positions and hit tests stay relative to the two-page spread.
   The extra tabletop on wide monitors is strictly decorative. */
enum {
    JNONE=0, JPREV=10, JNEXT, JHOLD, JCOMBINE, JSAVE, JLOAD, JQUIT,
    JYES, JNO, JCANCEL, JENTER, JDEL, JMOUSE, JKEYBOARD, JPAD,
    JITEM=32, JSLOT=48, JOPTION=56
};
enum { BROWSE, NAMING, OVERWRITE, LOADING_SLOT, QUITTING };
enum { JB_SLOTS=42, JB_ROWS=6, JB_NAME=28, JB_ICONS=9, JB_LIMIT=512 };
#include "journal_pair.h"
typedef struct {
    char name[82];
    int used,available;
    FILETIME modified;
    SYSTEMTIME time;
} JournalSlot;
typedef struct {
    int page,focus,hover,mouse,modal,dirty,backend,inGame,reading,canSave;
    int slot,number,slotAction,editLen,replace,changed,notice;
    int item,items,option,historyPage;
    int guideTab,guidePage,guidePad;
    unsigned learned;
    BYTE *object[JB_LIMIT],*hand;
    WCHAR edit[JB_NAME+1];
    JournalSlot saves[JB_SLOTS];
    Pagination pagination;
    struct {RECT r; int action;} hits[64];
    int count;
    DWORD lastClick;
    int clicked,doubleSource,previewPending;
    DWORD hoverTime,resultTime;
    ItemDrag drag;
    InventoryProducts products;
    int result;
    int pairSpeaking;
    WCHAR pairLine[LINE_LEN];
} Journal;
static Journal jb;
static int journalOn,paperTabs,wideJournal,deskSpan;
static Picture cover;
static Surf *paper,*spread;
static const int tabOrder[]={INVENTORY,DISK,HISTORY,SETTINGS};
static const COLORREF inkBrown=RGB(64,31,16),inkRed=RGB(126,33,23),
    inkGold=RGB(171,103,34),inkFaint=RGB(134,99,69),inkLight=RGB(255,235,180);

#include "paper_tabs.h"

static int journalAssets(void) {
    if (spread && paper) return 1;
    libroW=min(ancho,alto*16/9);libroH=min(alto,ancho*9/16);
    libroX=(ancho-libroW)/2;libroY=(alto-libroH)/2;
    if (!cover.pixels && wideJournal && libroX>1)
        cover=loadPicture(L"JournalWide.png",1942,809);
    if (!cover.pixels) cover=loadPicture(L"JournalHD.png",1672,941);
    if (!cover.pixels) return 0;
    deskSpan=cover.w==1942?ancho:libroW;
    if (!spread) spread=lienzo(deskSpan,libroH);
    if (!paper) paper=lienzo(deskSpan,libroH);
    if (!spread || !paper) return 0;
    HDC dc;
    if (FAILED(IDirectDrawSurface4_GetDC(paper,&dc))) return 0;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=cover.w;b.bmiHeader.biHeight=-cover.h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    /* 044. Center-crop the painted desk at its natural aspect. Never widen
       the pages to fill the display. */
    int width=deskSpan>libroW?max(deskSpan,MulDiv(cover.w,libroH,cover.h)):libroW;
    StretchDIBits(dc,(deskSpan-width)/2,0,width,libroH,0,0,cover.w,cover.h,cover.pixels,&b,DIB_RGB_COLORS,SRCCOPY);
    if (paperTabs) {
        SetViewportOrgEx(dc,(deskSpan-libroW)/2,0,NULL);
        for (int i=0;i<4;i++) tabPaper(dc,i,0);
        SetViewportOrgEx(dc,0,0,NULL);
    }
    IDirectDrawSurface4_ReleaseDC(paper,dc);
    if (!paperTabs) {free(cover.pixels);cover.pixels=NULL;}
    return 1;
}
static void jot(RECT r,int action) {
    if (!action || jb.count>=(int)(sizeof jb.hits/sizeof *jb.hits)) return;
    OffsetRect(&r,libroX,libroY);
    jb.hits[jb.count].r=r;
    jb.hits[jb.count++].action=action;
}
static int hitJournal(void) {
    for (int i=jb.count-1;i>=0;i--)
        if (PtInRect(&jb.hits[i].r,(POINT){px,py})) return jb.hits[i].action;
    return 0;
}
static int highlighted(int action) {
    return action && (jb.mouse?jb.hover:jb.focus)==action;
}
static void journalLine(HDC dc,int x,int y,int w,COLORREF color) {
    RECT r=cajaLibro(x,y,w,1);
    r.bottom=r.top+max(1,libroH/640);
    fondo(dc,r,color);
}
static void ornament(HDC dc,int x,int y,int w,int size,COLORREF tint) {
    int h=max(2,size*libroH/1000);
    int l=x*libroW/1000,r=(x+w)*libroW/1000,m=(l+r)/2,b=y*libroH/1000;
    POINT pts[8]={{l,b},{m-h,b-h/3},{m,b-h},{m+h,b-h/3},{r,b},{m+h,b+h/3},{m,b+h},{m-h,b+h/3}};
    HGDIOBJ pen=SelectObject(dc,GetStockObject(NULL_PEN)),brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,tint);Polygon(dc,pts,8);
    SelectObject(dc,pen);SelectObject(dc,brush);
}
static HFONT journalFont(int size,int bold) {
    return CreateFontW(-max(10,libroH*size/1000),0,0,0,bold?FW_BOLD:FW_NORMAL,
        FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY,DEFAULT_PITCH,bold?L"Georgia":L"Tahoma");
}
static void inscription(HDC dc,RECT r,const WCHAR *text,int size,COLORREF color,int bold,UINT align) {
    if (!text || !*text) return;
    int wrap=!!(align&DT_WORDBREAK);
    for (;;) {
        HFONT font=journalFont(size,bold);
        if (!font) return;
        HGDIOBJ old=SelectObject(dc,font);
        RECT bounds=r;
        UINT flags=align|DT_NOPREFIX|(wrap?0:DT_SINGLELINE);
        int h=DrawTextW(dc,text,-1,&bounds,flags|DT_CALCRECT);
        int fits=(h<=r.bottom-r.top && bounds.right<=r.right+1) || size<=18;
        if (fits) {
            SetTextColor(dc,color);
            if (wrap) r.top+=max(0,(r.bottom-r.top-h)/2);
            DrawTextW(dc,text,-1,&r,flags|(wrap?0:DT_VCENTER|DT_END_ELLIPSIS));
        }
        SelectObject(dc,old);DeleteObject(font);
        if (fits) return;
        size-=2;
    }
}
static void ink(HDC dc,int x,int y,int w,int h,const char *s,int size,COLORREF color,int title) {
    WCHAR text[256];
    localized(text,256,s);
    inscription(dc,cajaLibro(x,y,w,h),text,size,color,title,DT_CENTER);
}
static void journalHeading(HDC dc,int side,const char *s) {
    int x=side?535:139;
    ink(dc,x+15,157,296,67,s,42,inkRed,1);
    ornament(dc,x+14,231,298,6,inkGold);
}
static COLORREF journalLinkStyle(HDC dc,int x,int y,int w,int h,int action,int enabled) {
    if (enabled) jot(cajaLibro(x,y,w,h),action);
    int hi=enabled && highlighted(action);
    if (hi) {
        ornament(dc,x+2,y+h/2,18,8,inkRed);
        ornament(dc,x+w-20,y+h/2,18,8,inkRed);
        journalLine(dc,x+24,y+h-6,w-48,inkGold);
    }
    return enabled?(hi?inkRed:inkBrown):inkFaint;
}
static void journalLink(HDC dc,int x,int y,int w,int h,const char *text,int action,int enabled) {
    COLORREF color=journalLinkStyle(dc,x,y,w,h,action,enabled);
    ink(dc,x+19,y,w-38,h,text,33,color,1);
}
static void journalPager(HDC dc,int side,int n,int count,const char *previous,const char *next) {
    int x=side?533:137;
    char page[30];snprintf(page,sizeof page,"%d / %d",n+1,count);
    ornament(dc,x+16,762,298,5,inkGold);
    journalLink(dc,x+3,773,127,64,previous,JPREV,n>0);
    ink(dc,x+133,774,65,62,page,29,inkRed,1);
    journalLink(dc,x+200,773,127,64,next,JNEXT,n+1<count);
}
static int journalTabAllowed(int tab) {
    if (tab==INVENTORY) return jb.inGame && !jb.reading;
    if (tab==DISK) return !jb.reading;
    if (tab==HISTORY) return historyEnabled;
    return tab==SETTINGS;
}
static void journalIndex(HDC dc) {
    const char *names[]={"Inventory","Saves","History","Options"};
    const char *devices[]={"Mouse","Keyboard","Controller","Back"};
    const int centers[]={216,399,601,784};
    for (int i=0;i<4;i++) {
        int action=tabOrder[i],x=centers[i],selected=jb.page==action,enabled=journalTabAllowed(action);
        if (jb.guideTab) {
            action=i==3?SETTINGS:JMOUSE+i;
            names[i]=devices[i];selected=jb.guideTab==action;enabled=1;
        }
        int hot=highlighted(action) && enabled;
        if (paperTabs) {
            RECT r=paperTabBounds(i,selected);
            if (selected) tabPaper(dc,i,1);
            if (enabled) jot(r,action);
            WCHAR text[64];localized(text,64,names[i]);
            InflateRect(&r,-libroW/90,0);
            r.bottom-=libroH/180;
            if (selected) {
                RECT shadow=r;OffsetRect(&shadow,0,max(1,libroH/500));
                inscription(dc,shadow,text,36,RGB(34,12,9),1,DT_CENTER);
            }
            inscription(dc,r,text,36,selected?inkLight:enabled?inkBrown:inkFaint,1,DT_CENTER);
            if (hot && !selected) {
                int mid=(r.left+r.right)/2,y=r.bottom-libroH/65;
                fondo(dc,(RECT){mid-libroW/27,y,mid+libroW/27,y+max(1,libroH/640)},inkBrown);
            }
            continue;
        }
        if (enabled) jot(cajaLibro(x-88,24,176,92),action);
        ink(dc,x-75,38,151,66,names[i],36,RGB(34,12,9),1);
        ink(dc,x-76,35,151,66,names[i],36,enabled?(selected||hot?RGB(255,232,145):RGB(255,247,218)):RGB(157,146,122),1);
        if (selected) {
            ornament(dc,x-62,101,124,7,RGB(255,212,87));
            ornament(dc,x-12,112,24,11,inkGold);
            ornament(dc,x-8,112,16,7,RGB(255,247,186));
        } else if (hot) ornament(dc,x-38,101,76,4,inkLight);
    }
    /* A circular wax seal on the outer cover serves as the book clasp. */
    int hot=highlighted(CLOSE_BOOK),r=libroH*(hot?42:38)/1000;
    const int clasp=926;
    int x=libroW*clasp/1000,y=libroH*71/1000;
    jot(cajaLibro(clasp-30,13,60,117),CLOSE_BOOK);
    HGDIOBJ pen=SelectObject(dc,GetStockObject(NULL_PEN)),brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    const COLORREF layers[]={RGB(51,19,6),RGB(239,185,76),RGB(91,25,11),RGB(236,156,56),
                               hot?RGB(178,49,26):RGB(129,31,21)};
    for (int n=0;n<5;n++) {
        int a=r-n*max(1,r/15);
        SetDCBrushColor(dc,layers[n]);Ellipse(dc,x-a,y-a,x+a,y+a);
    }
    SelectObject(dc,pen);SelectObject(dc,brush);
    HPEN cross=CreatePen(PS_SOLID,max(2,r/8),RGB(255,235,157));
    pen=SelectObject(dc,cross);
    int u=r*36/100;
    MoveToEx(dc,x-u,y-u,NULL);LineTo(dc,x+u,y+u);
    MoveToEx(dc,x-u,y+u,NULL);LineTo(dc,x+u,y-u);
    SelectObject(dc,pen);DeleteObject(cross);
    if (hot) ink(dc,400,934,200,49,"Close Book",29,inkLight,1);
}
