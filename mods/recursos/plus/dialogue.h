/* Mods 016 and 021. Keep the engine's active line and response order.
   The four text constructors in plus.py retain an unwrapped copy at +0x64. */
enum { MAX_ROWS=32, LINE_LEN=512 };
#include "spanish.h"
static int spanishRevision;
typedef struct {
    int width, height, top, count, selected, size, shade, isList;
    int start[MAX_ROWS+1];
    WCHAR lines[MAX_ROWS][LINE_LEN];
    DWORD *pixels;
} Speech;
static Speech speech;
static int customChoices, choosing, sizeIndex, shadeIndex, speechVisible;

/* Subtitles and History must use the same normalized line, including
   speech skipped before the first subtitle frame. */
static int displayLine(WCHAR *out,const char *s,int choice) {
    if (!s) return 0;
    int n=MultiByteToWideChar(scriptEncoding(),0,s,-1,out,LINE_LEN);
    if (!n) return 0;
    int pos=0,space=0;
    for (int i=0;i<n-1;i++) {
        if (out[i]<=32) {space=pos!=0;continue;}
        if (space) out[pos++]=' ';
        space=0;
        out[pos++]=out[i];
    }
    out[pos]=0;
    if (!spanishRevision || !pos) return pos;
    return choice ? reviseSpanishChoice(out,pos,LINE_LEN) : reviseSpanish(out,pos,LINE_LEN);
}
static int scriptLine(WCHAR *out,const char *s) {
    return displayLine(out,s,0);
}
static int decodeLine(WCHAR *out, const BYTE *obj) {
    return obj ? scriptLine(out,(const char*)obj+0x64) : 0;
}

/* Source is a cached, premultiplied strip. The high byte stores the
   fraction of the scene to keep, in 256ths, with 255 for transparent. */
static DWORD tint(DWORD rgb,int alpha) {
    if (!alpha) return 0xff000000;
    return ((DWORD)(256-alpha)<<24) | ((((rgb&0xff00ff)*alpha)>>8)&0xff00ff)
           | ((((rgb&0xff00)*alpha)>>8)&0xff00);
}
static DWORD over(DWORD src,DWORD dst) {
    DWORD k=src>>24;
    if (k==255) return dst;
    return (src&0xffffff)+((((dst&0xff00ff)*k)>>8)&0xff00ff)
           +((((dst&0xff00)*k)>>8)&0xff00);
}

static int composeSpeech(void) {
    Speech *s=&speech;
    int n=s->count;
    if (!n) return 0;
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return 0;
    const int scales[]={34,43,53};
    int fontsize=max(14,(alto*scales[s->size]+500)/1000);
    int fairy=s->isList==2;
    int pad=0, margin=ancho/26;
    HFONT font=NULL;
    HGDIOBJ oldFont=NULL;
    RECT rects[MAX_ROWS];
    UINT style=DT_WORDBREAK|DT_NOPREFIX|DT_EDITCONTROL|(s->isList?DT_LEFT:DT_CENTER);
    int ok=0;
    for (;;) {
        font=CreateFontW(-fontsize,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Arial");
        if (!font) goto done;
        oldFont=SelectObject(dc,font);
        pad=max(3,fontsize/(s->isList?4:3));
        int left=margin+(s->isList?fontsize/2:0), y=s->isList?pad:0;
        int fits=1;
        s->start[0]=y;
        for (int i=0;i<n;i++) {
            RECT rect={0,0,ancho-margin-left,0};
            int h=DrawTextW(dc,s->lines[i],-1,&rect,style|DT_CALCRECT);
            if (rect.right>ancho-margin-left) fits=0;
            rects[i]=(RECT){left,y+pad,ancho-margin,y+pad+h};
            y+=h+2*pad;
            s->start[i+1]=y;
        }
        s->height=y+(s->isList?pad:0);
        if (fits && s->height<=(fairy?alto*46/100:alto*4/5)) break;
        SelectObject(dc,oldFont);DeleteObject(font);font=NULL;
        if (--fontsize<9) goto done;
    }
    s->top=alto-s->height-(s->isList?0:max(alto/24,unidad));
    BITMAPINFO info={0};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=ancho;
    info.bmiHeader.biHeight=-s->height;
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    DWORD *mask=NULL;
    HBITMAP bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&mask,NULL,0);
    if (!bitmap) goto done;
    HGDIOBJ oldBmp=SelectObject(dc,bitmap);
    size_t bytes=(size_t)ancho*s->height*sizeof(DWORD);
    memset(mask,0,bytes);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,RGB(255,255,255));
    /* Under Wine a long line can extend a few pixels beyond its measured
       rectangle. The full-width bitmap has room for that overhang. */
    for (int i=0;i<n;i++) DrawTextW(dc,s->lines[i],-1,&rects[i],style|(fairy?DT_NOCLIP:0));
    GdiFlush();
    DWORD *newPixels=realloc(s->pixels,bytes);
    if (newPixels) {
        s->pixels=newPixels;
        int alpha[]={0,100,166,256};
        int depth=alpha[s->shade], edge=max(1,fontsize/18);
        for (int y=0;y<s->height;y++) {
            int active=s->isList && y>=s->start[s->selected] && y<s->start[s->selected+1];
            int prompt=s->isList==2 && y<s->start[1];
            DWORD ink=active?0xffdb82:prompt?0x9fe5dc:0xfffdf7;
            DWORD dark=tint(active?0x412739:0x0c0a13,active?max(depth,207):depth);
            for (int x=0;x<ancho;x++) {
                int k=y*ancho+x, coverage=mask[k]&255;
                DWORD pixel=dark;
                if (active && x>=margin && x<margin+max(3,fontsize/8)) pixel=0xffcd68;
                if (x>=edge && x<ancho-edge && y>=edge && y<s->height-edge) {
                    int d=ancho*edge;
                    int shadow=max(max(mask[k-d]&255,mask[k+d]&255),max(mask[k-edge]&255,mask[k+edge]&255));
                    if (shadow) {
                        DWORD layer=tint(0,shadow*7/8);
                        DWORD remain=((pixel>>24)*(layer>>24))>>8;
                        pixel=(remain<<24)|over(layer,pixel);
                    }
                }
                if (coverage) {
                    DWORD glyph=tint(ink,coverage+1);
                    DWORD remain=((pixel>>24)*(glyph>>24))>>8;
                    pixel=(remain<<24)|over(glyph,pixel);
                }
                s->pixels[k]=pixel;
            }
        }
        ok=1;
    }
    SelectObject(dc,oldBmp);DeleteObject(bitmap);
done:
    if (font) {SelectObject(dc,oldFont);DeleteObject(font);}
    DeleteDC(dc);
    return ok;
}

static void prepareSpeech(void) {
    Speech *s=&speech;
    choosing=customChoices && CAMPO(BYTE,0x634) && !abierto;
    int n=choosing?CAMPO(int,0x62c):1;
    int selected=choosing?CAMPO(int,0x638):0;
    speechVisible=0;
    if (abierto || (!choosing && (!textos || !CAMPO(BYTE,0x6bc))) ||
        n<=0 || n>MAX_ROWS || selected<0 || selected>=n) return;
    BYTE **entry=CAMPO(BYTE**,0x2680);
    int dirty=s->count!=n || s->selected!=selected || s->isList!=choosing ||
              s->size!=sizeIndex || s->shade!=shadeIndex || s->width!=ancho || s->height<=0;
    for (int i=0;i<n;i++) {
        BYTE *obj;
        if (choosing) {
            if (!entry || !entry[0]) return;
            obj=*(BYTE**)entry[0];
            entry=(BYTE**)entry[1];
        } else obj=CAMPO(BYTE*,0x624);
        WCHAR line[LINE_LEN];
        if (!obj || !displayLine(line,(const char*)obj+0x64,choosing)) return;
        if (lstrcmpW(s->lines[i],line)) {lstrcpyW(s->lines[i],line);dirty=1;}
    }
    if (dirty) {
        s->count=n;s->selected=selected;s->isList=choosing;
        s->size=sizeIndex;s->shade=shadeIndex;s->width=ancho;
        if (!composeSpeech()) {s->count=0;return;}
    }
    speechVisible=1;
}
static void chooseReply(int moved,int click) {
    Speech *s=&speech;
    if (!speechVisible || !choosing || (!moved && !click)) return;
    int y=py-s->top;
    for (int i=0;i<s->count;i++) if (y>=s->start[i] && y<s->start[i+1]) {
        CAMPO(int,0x638)=i;
        if (click) pulsar(VK_RETURN);
        return;
    }
}
static void drawSpeech(void) {
    Speech *s=&speech;
    if (!speechVisible) return;
    RECT r={0,s->top,ancho,s->top+s->height};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&speechBuffer,&r,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int y=0;y<s->height;y++) {
        DWORD *dst=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
        const DWORD *src=s->pixels+ancho*y;
        for (int x=0;x<ancho;x++) dst[x]=over(src[x],dst[x]);
    }
    unlockOverlay(&speechBuffer,&r);
}
