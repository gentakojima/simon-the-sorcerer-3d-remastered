/* 009. A real top-level window for DirectDraw 4. In a Wine desktop
   explorer.exe owns the compositor connection and can stop delivering
   mouse and keyboard events to the game during a drag. */
#include "window_geometry.h"

static HWND playWindow;
static Surf *windowTarget;
static WindowSize renderSize;

static int requestedWindow(void) {
    char size[16];
    DWORD len=GetEnvironmentVariableA("SIMON_WINDOW_SIZE",size,sizeof size);
    int w,h;
    if (!len || len>=sizeof size || sscanf(size,"%4dx%4d",&w,&h)!=2 ||
        w<640 || w>5120 || h<480 || h>2400 || w*h>5120*2160) return 0;
    renderSize=(WindowSize){w,h};
    return 1;
}

/* The engine checks its selected size against the monitor list before
   creating a device. In a window it needs the offscreen format only. */
static HRESULT WINAPI windowModes(IDirectDraw4 *d,DWORD flags,DDSURFACEDESC2 *filter,
                                  void *context,LPDDENUMMODESCALLBACK2 callback) {
    if (flags || filter || !callback) return dd4.EnumDisplayModes(d,flags,filter,context,callback);
    DDSURFACEDESC2 mode={0};
    mode.dwSize=sizeof mode;
    mode.dwFlags=DDSD_WIDTH|DDSD_HEIGHT|DDSD_PITCH|DDSD_PIXELFORMAT;
    mode.dwWidth=renderSize.width;
    mode.dwHeight=renderSize.height;
    mode.lPitch=renderSize.width*4;
    DDPIXELFORMAT *pf=&mode.ddpfPixelFormat;
    pf->dwSize=sizeof *pf;
    pf->dwFlags=DDPF_RGB;
    pf->dwRGBBitCount=32;
    pf->dwRBitMask=0xff0000;
    pf->dwGBitMask=0xff00;
    pf->dwBBitMask=0xff;
    callback(&mode,context);
    return DD_OK;
}

static HRESULT WINAPI windowCooperation(IDirectDraw4 *d,HWND wnd,DWORD flags) {
    if (flags&DDSCL_EXCLUSIVE) {
        playWindow=wnd;
        flags=DDSCL_NORMAL|(flags&DDSCL_MULTITHREADED);
    }
    return dd4.SetCooperativeLevel(d,wnd,flags);
}

static HRESULT WINAPI windowMode(IDirectDraw4 *d,DWORD w,DWORD h,DWORD bits,DWORD rate,DWORD flags) {
    if (!playWindow) return dd4.SetDisplayMode(d,w,h,bits,rate,flags);
    if (!w || !h) return DDERR_INVALIDMODE;
    renderSize=(WindowSize){(int)w,(int)h};
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPSIBLINGS|WS_VISIBLE;
    RECT border={0},area;
    if (!AdjustWindowRectEx(&border,style,FALSE,0) ||
        !SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0)) return DDERR_GENERIC;
    int dw=border.right-border.left,dh=border.bottom-border.top;
    WindowSize available={area.right-area.left-dw,area.bottom-area.top-dh};
    if (available.width<2 || available.height<2) return DDERR_INVALIDMODE;
    WindowSize client=fitWindow(renderSize,available);
    SetWindowLongW(playWindow,GWL_STYLE,style);
    SetWindowLongW(playWindow,GWL_EXSTYLE,0);
    if (!SetWindowPos(playWindow,HWND_NOTOPMOST,
            area.left+(available.width-client.width)/2,area.top+(available.height-client.height)/2,
            client.width+dw,client.height+dh,SWP_FRAMECHANGED|SWP_SHOWWINDOW)) return DDERR_GENERIC;
    return DD_OK;
}

/* Simon requests one back buffer. It renders and queries its viewport
   on that surface. The actual front buffer is the window's client area.
   Both DirectDraw handles can share the render target, with a reference
   for each, because presentation copies the completed frame. */
static HRESULT windowSurface(IDirectDraw4 *d,Surf **out) {
    DDSURFACEDESC2 ds={0};
    ds.dwSize=sizeof ds;
    ds.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
    ds.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN|DDSCAPS_3DDEVICE|DDSCAPS_VIDEOMEMORY;
    ds.dwWidth=renderSize.width;
    ds.dwHeight=renderSize.height;
    HRESULT hr=dd4.CreateSurface(d,&ds,out,NULL);
    if (SUCCEEDED(hr)) windowTarget=*out;
    return hr;
}

/* A read-only lock avoids uploading the pixels back to the GPU after
   displaying them. Account for row padding and the top-down layout.
   Other formats or drivers without a readable lock can use their DC. */
static int copyWindowPixels(Surf *s,HDC dst,int width,int height) {
    DDSURFACEDESC2 ds={0};
    ds.dwSize=sizeof ds;
    if (FAILED(ss.Lock(s,NULL,&ds,DDLOCK_READONLY|DDLOCK_WAIT,NULL))) return 0;
    DDPIXELFORMAT *pf=&ds.ddpfPixelFormat;
    int copied=0;
    if (ds.lpSurface && ds.dwHeight>=(DWORD)renderSize.height && ds.dwWidth>=(DWORD)renderSize.width &&
        pf->dwRGBBitCount==32 && pf->dwRBitMask==0xff0000 &&
        pf->dwGBitMask==0xff00 && pf->dwBBitMask==0xff &&
        ds.lPitch>=renderSize.width*4 && ds.lPitch%4==0) {
        BITMAPINFO bmp={0};
        bmp.bmiHeader.biSize=sizeof bmp.bmiHeader;
        bmp.bmiHeader.biWidth=ds.lPitch/4;
        bmp.bmiHeader.biHeight=-renderSize.height;
        bmp.bmiHeader.biPlanes=1;
        bmp.bmiHeader.biBitCount=32;
        copied=StretchDIBits(dst,0,0,width,height,0,0,renderSize.width,renderSize.height,
                             ds.lpSurface,&bmp,DIB_RGB_COLORS,SRCCOPY)>0;
    }
    ss.Unlock(s,NULL);
    return copied;
}

static HRESULT windowFrame(Surf *s) {
    RECT rc;
    if (IsIconic(playWindow)) return DD_OK;
    if (!GetClientRect(playWindow,&rc)) return DDERR_GENERIC;
    HDC dst=GetDC(playWindow),src;
    if (!dst) return DDERR_GENERIC;
    int copied=copyWindowPixels(s,dst,rc.right,rc.bottom);
    if (!copied && SUCCEEDED(ss.GetDC(s,&src))) {
        copied=StretchBlt(dst,0,0,rc.right,rc.bottom,src,0,0,
                          renderSize.width,renderSize.height,SRCCOPY);
        ss.ReleaseDC(s,src);
    }
    ReleaseDC(playWindow,dst);
    return copied?DD_OK:DDERR_GENERIC;
}

static POINT mapWindowPoint(POINT pt,int toClient) {
    RECT rc;
    if (playWindow && GetClientRect(playWindow,&rc) && rc.right && rc.bottom) {
        WindowSize client={rc.right,rc.bottom};
        WindowSize from=toClient?renderSize:client, to=toClient?client:renderSize;
        pt.x=windowPixel(pt.x,from.width,to.width);
        pt.y=windowPixel(pt.y,from.height,to.height);
    }
    return pt;
}

static int gameCursor(POINT *pt) {
    if (!GetCursorPos(pt) || !ScreenToClient(*(HWND*)0x68f1c8,pt)) return 0;
    *pt=mapWindowPoint(*pt,0);
    return 1;
}

/* Polling sees clicks on the title bar and elsewhere on the desktop.
   Only let a mouse gesture start inside the game. */
static int cursorOverGame(void) {
    POINT pt;
    return !playWindow || (gameCursor(&pt) && pt.x>=0 && pt.x<ancho && pt.y>=0 && pt.y<alto);
}
