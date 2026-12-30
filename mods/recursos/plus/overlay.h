/* WineD3D may transfer the entire back buffer even for a small Lock.
   Copy the pixels needed for blending into a reusable, tightly sized
   surface first. Keep the direct path for other surface implementations. */
typedef struct { Surf *surface; int width,height,failed; } OverlayBuffer;
static OverlayBuffer hintBuffer,speechBuffer,menuBuffer;

static void releaseBuffer(OverlayBuffer *area) {
    if (area->surface) IDirectDrawSurface4_Release(area->surface);
    *area=(OverlayBuffer){0};
}

static int lockOverlay(OverlayBuffer *area,RECT *r,DDSURFACEDESC2 *ds) {
    int w=r->right-r->left,h=r->bottom-r->top;
    if (w<=0 || h<=0 || r->left<0 || r->top<0 || r->right>ancho || r->bottom>alto) return 0;
    if (frameLimiter && !area->failed) {
        if (area->width!=w || area->height!=h) {
            releaseBuffer(area);
            area->surface=lienzo(w,h);
            area->width=w;area->height=h;
        }
        Surf *s=area->surface;
        if (s && SUCCEEDED(ss.Blt(s,NULL,back,r,DDBLT_WAIT,NULL)) &&
            SUCCEEDED(IDirectDrawSurface4_Lock(s,NULL,ds,DDLOCK_WAIT,NULL))) {
            if (ds->ddpfPixelFormat.dwRGBBitCount==32) return 1;
            IDirectDrawSurface4_Unlock(s,NULL);
        }
        releaseBuffer(area);
        area->failed=1;
        *ds=(DDSURFACEDESC2){0};ds->dwSize=sizeof *ds;
    }
    return SUCCEEDED(IDirectDrawSurface4_Lock(back,r,ds,DDLOCK_WAIT,NULL));
}
static void unlockOverlay(OverlayBuffer *area,RECT *r) {
    if (!area->surface) {
        IDirectDrawSurface4_Unlock(back,r);
        return;
    }
    Surf *s=area->surface;
    if (FAILED(IDirectDrawSurface4_Unlock(s,NULL)) ||
        FAILED(ss.Blt(back,r,s,NULL,DDBLT_WAIT,NULL))) {
        releaseBuffer(area);
        area->failed=1;
    }
}
