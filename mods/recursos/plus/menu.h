/* Mod 022. All six labels use one set of metrics for rendering and input.
   The original scene, music, animation and script remain in control. */
enum { MENU_ROWS=6 };
static const char *titles[MENU_ROWS]={"Start New Game","Load Saved Game","View Intro",
                                     "View Credits","Settings","Exit"};
static int menuHD, contextOnly, bookTabs, shortcuts, canSkip;
#include "title_input.h"
static TitleInput titleMouse;
static int titleScreen(void) {
    if (!raton || !menuHD || !menu || libro || panel) return TITLE_OFF;
    if (CAMPO(BYTE,0x6bd)) return TITLE_CREDITS;
    if (!CAMPO(BYTE,0x6ed)) return TITLE_SCENE;
    return CAMPO(BYTE,0x719) || CAMPO(BYTE,0x718)?TITLE_OFF:TITLE_ROWS;
}
static int menuPitch(void) {return alto*145/1000;}
static int menuLeft(void) {return ancho/2-alto*267/1000;}
static int menuTop(void) {return (alto-MENU_ROWS*menuPitch())/2;}
static int menuHit(int x,int y) {
    x-=menuLeft();y-=menuTop();
    if (x< -menuPitch()/3 || x>alto*555/1000 || y<0 || y>=MENU_ROWS*menuPitch()) return -1;
    return y/menuPitch();
}
static DWORD attenuate(DWORD src, unsigned k) {
    return (((src&0xff00ff)*k)>>8&0xff00ff)|((((src>>8&0xff00ff)*k)&0xff00ff00));
}
/* Average premultiplied colours and coverage together, staying inside
   the source rectangle even if it is just one cell of a larger atlas. */
static DWORD sampleArt(const DWORD *src,int stride,int sw,int sh,int x,int y,int w,int h) {
    unsigned rb=0,ag=0;
    for (int j=0;j<4;j++) {
        const DWORD *row=src+((8*y+2*j+1)*sh/(8*h))*stride;
        for (int i=0;i<4;i++) {
            DWORD p=row[(8*x+2*i+1)*sw/(8*w)];
            rb+=p&0xff00ff;ag+=(p>>8)&0xff00ff;
        }
    }
    return ((rb>>4)&0xff00ff)|((ag<<4)&0xff00ff00);
}
static int makeLetter(Picture *out,const Picture *art,RECT r,int height) {
    int w=(r.right-r.left)*height/(r.bottom-r.top),h=height;
    if (w<=0 || h<=0) return 0;
    *out=(Picture){w,h,calloc(w*h,4)};
    if (!out->pixels) return 0;
    const DWORD *src=art->pixels+r.top*art->w+r.left;
    for (int y=0;y<h;y++) for (int x=0;x<w;x++)
        out->pixels[y*w+x]=sampleArt(src,art->w,r.right-r.left,r.bottom-r.top,x,y,w,h);
    return 1;
}
static void drawMenu(void) {
    static Picture rows[MENU_ROWS];
    static int loaded, lastChoice=1;
    static DWORD fadeOut,fadeIn;
    if (!menuHD || !menu || !CAMPO(BYTE,0x6ed) || libro || CAMPO(BYTE,0x6bd)) {
        fadeIn=fadeOut=0;
        return;
    }
    if (!loaded) {
        /* All translated sheets keep the same baselines, but labels such as
           "Salir" and "Einstellungen" are wider than their English originals. */
        const int cuts[]={29,282,537,785,1028,1279,1528};
        const int cap[]={218,218,210,210,216,210};
        Picture art=loadPicture(L"MenuHD.png",1024,1536);
        if (art.pixels) for (int i=0;i<MENU_ROWS;i++) {
            RECT box={33,cuts[i+1],33,cuts[i]};
            for (int y=cuts[i];y<cuts[i+1];y++) for (int x=33;x<art.w;x++) {
                if ((art.pixels[y*art.w+x]>>24)<48) continue;
                box.right=max(box.right,x+1);
                box.top=min(box.top,y);
                box.bottom=max(box.bottom,y+1);
            }
            if (box.top>=box.bottom) continue;
            box.top=max(cuts[i],box.top-5);
            box.bottom=min(cuts[i+1],box.bottom+5);
            box.right=min(art.w,box.right+5);
            int h=alto*122*(box.bottom-box.top)/(1000*cap[i]);
            makeLetter(&rows[i],&art,box,h);
        }
        free(art.pixels);loaded=1;
    }
    if (!fadeIn) fadeIn=ahora;
    if (!CAMPO(BYTE,0x719)) {
        lastChoice=limitar(FLAG(197),1,MENU_ROWS);fadeOut=0;
    } else if (!fadeOut) fadeOut=ahora;
    int a=limitar((ahora-fadeIn)*256/120,0,256);
    int d=fadeOut?limitar((ahora-fadeOut)*256/135,0,256):0;
    int pitch=menuPitch(), left=menuLeft();
    int radius=max(4,pitch/10);
    RECT span={left-3*radius,0,left+1,alto};
    for (int i=0;i<MENU_ROWS;i++) span.right=max(span.right,left+rows[i].w+6);
    span.right=min(span.right,ancho);
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&menuBuffer,&span,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int i=0;i<MENU_ROWS;i++) {
        const Picture *p=rows+i;
        int active=i+1==lastChoice;
        int x0=left, y0=menuTop()+pitch*i+(pitch-p->h)/2;
        if (!p->pixels || x0+p->w+6>ancho || y0+p->h+6>alto) continue;
        int opacity=a*(256-(active?d/3:d))/256;
        if (active && opacity) {
            /* A bright, outlined lozenge keeps the selection legible against
               moving scenery, including when navigating with the D-pad. */
            int r=radius, mid=menuTop()+pitch*i+pitch/2;
            for (int j=-r;j<=r;j++) {
                DWORD *line=(DWORD*)((BYTE*)ds.lpSurface+(mid+j)*ds.lPitch)+(left-2*r-span.left);
                for (int k=abs(j)-r;k<=r-abs(j);k++) {
                    int edge=r-abs(j)-abs(k);
                    DWORD c=edge<2?0x401809:edge<=r/3?0xffdc79:k+j<0?0xfff6bf:0xd98619;
                    line[k]=(attenuate(line[k],256-opacity)+attenuate(c,opacity))&0xffffff;
                }
            }
        }
        /* Paint the shadow behind the strokes, never a rectangular plate. */
        for (int shadow=1;shadow>=0;shadow--) for (int y=0;y<p->h;y++) {
            int off=shadow*limitar(alto/280,1,6);
            DWORD *dst=(DWORD*)((BYTE*)ds.lpSurface+(y+y0+off)*ds.lPitch)+(x0+off-span.left);
            const DWORD *src=p->pixels+p->w*y;
            for (int x=0;x<p->w;x++) {
                DWORD pix=src[x];
                if (!(pix>>24)) continue;
                unsigned k=shadow?opacity*3/4:opacity;
                unsigned alpha=(pix>>24)*k>>8;
                if (!alpha) continue;
                dst[x]=(attenuate(dst[x],256-alpha)&0xffffff)
                      +(shadow?0:attenuate(pix,opacity)&0xffffff);
            }
        }
    }
    unlockOverlay(&menuBuffer,&span);
    /* Keep a readable menu if the OS has no working PNG decoder. */
    if (!rows[0].pixels) {
        HDC dc;
        if (FAILED(IDirectDrawSurface4_GetDC(back,&dc))) return;
        for (int i=0;i<MENU_ROWS;i++) {
            int y=menuTop()+pitch*i;
            rotulo(dc,(RECT){left,y,ancho-left,y+pitch},titles[i],pitch/2,
                   i+1==lastChoice?RGB(255,215,95):RGB(255,247,212));
        }
        IDirectDrawSurface4_ReleaseDC(back,dc);
    }
}
