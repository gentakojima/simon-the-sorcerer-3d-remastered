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
static int journalOn,paperTabs,wideJournal,deskSpan,deskView;
static Picture cover,guideCover;
static Surf *paper,*spread,*guidePaper,*guideSpread;
static const int tabOrder[]={INVENTORY,DISK,HISTORY,SETTINGS};
static const COLORREF inkBrown=RGB(64,31,16),inkRed=RGB(126,33,23),
    inkGold=RGB(171,103,34),inkFaint=RGB(134,99,69),inkLight=RGB(255,235,180);

#include "paper_tabs.h"

/* Retain the hidden margins at 16:9 so the candle, quill and key pass
   through the frame intact when the desk scrolls. Hitboxes stay relative
   to the centred, visible book. */
static Surf *paintPaper(const Picture *image,int manual) {
    Surf *surface=lienzo(deskSpan,libroH);
    if (!surface) return NULL;
    HDC dc;
    if (FAILED(IDirectDrawSurface4_GetDC(surface,&dc))) {
        IDirectDrawSurface4_Release(surface);return NULL;
    }
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=image->w;b.bmiHeader.biHeight=-image->h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
    int w=max(deskSpan,MulDiv(image->w,libroH,image->h));
    int drawn=StretchDIBits(dc,(deskSpan-w)/2,0,w,libroH,0,0,image->w,image->h,
                            image->pixels,&b,DIB_RGB_COLORS,SRCCOPY);
    if (paperTabs || manual) {
        SetViewportOrgEx(dc,(deskSpan-libroW)/2,0,NULL);
        for (int i=0;i<(manual?3:4);i++) tabPaper(dc,i,0,manual);
        SetViewportOrgEx(dc,0,0,NULL);
    }
    IDirectDrawSurface4_ReleaseDC(surface,dc);
    if (drawn<=0) {IDirectDrawSurface4_Release(surface);return NULL;}
    return surface;
}
static int journalAssets(void) {
    if (spread && paper) return 1;
    libroW=min(ancho,alto*16/9);libroH=min(alto,ancho*9/16);
    libroX=(ancho-libroW)/2;libroY=(alto-libroH)/2;
    if (!cover.pixels && wideJournal)
        cover=loadPicture(L"JournalWide.png",1942,809);
    if (!cover.pixels) cover=loadPicture(L"JournalHD.png",1672,941);
    if (!cover.pixels) return 0;
    deskView=cover.w==1942?ancho:libroW;
    if (!spread) {
        deskSpan=max(deskView,MulDiv(cover.w,libroH,cover.h));
        spread=lienzo(deskSpan,libroH);
        if (!spread && deskSpan>deskView) {
            deskSpan=deskView;spread=lienzo(deskSpan,libroH);
        }
    }
    if (!spread) return 0;
    paper=paintPaper(&cover,0);
    return paper!=NULL;
}
static void releaseGuideDesk(void) {
    if (guideSpread) IDirectDrawSurface4_Release(guideSpread);
    if (guidePaper) IDirectDrawSurface4_Release(guidePaper);
    guideSpread=guidePaper=NULL;
}
/* The first panel ends a few pixels short of the rolled map's tip.
   Continue the grain into the second panel, round off the parchment
   and fade its shadow before reaching the key. Source coordinates in
   the two 809-pixel paintings, independent of the display resolution. */
static void joinDesk(void) {
    if (cover.w!=1942 || !guideCover.pixels) return;
    for (int y=0;y<809;y++) {
        const DWORD *edge=cover.pixels+(y+1)*cover.w-1;
        DWORD *wood=guideCover.pixels+y*guideCover.w;
        for (int x=0;x<28;x++) {
            float t=x/28.f;
            int amount=(int)(256*(1-t*t*(3-2*t)));
            /* Don't mirror the curved edge of the scroll into the wood. */
            DWORD sample=edge[y>528 && y<650?0:-x];
            if (y>=573 && y<=619) {
                float v=(y-596)/23.f;
                float rim=8.f*(1-v*v)-x;
                int shade=limitar(240-(int)(rim*28),0,256);
                sample=over(tint(0x0b0300,shade),edge[-x/2]);
            }
            wood[x]=over(tint(sample,amount),wood[x]);
        }
    }
}
static void prepareGuideDesk(void) {
    if (guideSpread) return;
    if (!guideCover.pixels) {
        guideCover=loadPicture(L"GuideBook.png",1944,809);
        joinDesk();
    }
    if (!guideCover.pixels) return;
    guidePaper=paintPaper(&guideCover,1);
    if (guidePaper) guideSpread=lienzo(deskSpan,libroH);
    if (!guideSpread) releaseGuideDesk();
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
    const char *pages[]={"Inventory","Saves","History","Options"};
    const char *devices[]={"Mouse","Keyboard","Controller"};
    int manual=!!jb.guideTab;
    const char **names=manual?devices:pages;
    const int centers[]={216,399,601,784};
    if (manual && !guideSpread) {
        /* Missing art or insufficient offscreen memory. Keep the guide
           readable on the first book without its old index showing. */
        fondo(dc,cajaLibro(104,0,792,115),RGB(53,28,13));
    }
    for (int i=0;i<(manual?3:4);i++) {
        int action=manual?JMOUSE+i:tabOrder[i],x=centers[i];
        int selected=(manual?jb.guideTab:jb.page)==action;
        int enabled=manual || journalTabAllowed(action);
        int hot=highlighted(action) && enabled;
        if (paperTabs || manual) {
            RECT r=paperTabBounds(i,selected,manual);
            if (selected || (manual && !guideSpread)) tabPaper(dc,i,selected,manual);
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
    int link=manual?SETTINGS:CLOSE_BOOK;
    int hot=highlighted(link),r=libroH*(hot?42:38)/1000;
    const int clasp=926;
    int x=libroW*clasp/1000,y=libroH*71/1000;
    jot(cajaLibro(clasp-30,13,60,117),link);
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
    if (manual) {
        int l=x-r/2;
        MoveToEx(dc,x+r/2,y,NULL);LineTo(dc,l,y);
        MoveToEx(dc,l+u,y-u,NULL);LineTo(dc,l,y);LineTo(dc,l+u,y+u);
    } else {
        MoveToEx(dc,x-u,y-u,NULL);LineTo(dc,x+u,y+u);
        MoveToEx(dc,x-u,y+u,NULL);LineTo(dc,x+u,y-u);
    }
    SelectObject(dc,pen);DeleteObject(cross);
    if (hot) ink(dc,400,934,200,49,manual?"Back":"Close Book",29,inkLight,1);
}
