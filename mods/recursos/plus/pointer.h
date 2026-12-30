/* 052. Keep fractional coverage all the way to the back buffer. The
   first solid pixel of the point is the hotspot at every resolution. */
static int drawHatCursor(void) {
    static Picture hat;
    static OverlayBuffer area;
    static int hx,hy;
    int size=max(32,alto/20);
    if (px<0 || py<0 || px>=ancho || py>=alto || size>ancho || size>alto) return 0;
    if (size!=hat.h) {
        Picture source=loadPicture(L"WizardHat.png",1254,1254);
        if (!source.pixels) {hatCursor=0;return 0;}
        free(hat.pixels);hat=(Picture){0};
        makeLetter(&hat,&source,(RECT){0,0,1254,1254},size);
        free(source.pixels);
        if (!hat.pixels) {hatCursor=0;return 0;}
        hx=hy=size/5;
        for (int y=0;y<size/5;y++) for (int x=0;x<size/5;x++)
            if (x+y<hx+hy && (hat.pixels[y*size+x]>>24)>=128) {hx=x;hy=y;}
    }
    /* Clip at the display edges without clamping the point or mirroring
       the sprite. A constant-size transfer keeps the overlay reusable. */
    int x0=px-hx,y0=py-hy;
    int left=limitar(x0,0,ancho-size),top=limitar(y0,0,alto-size);
    RECT rect={left,top,left+size,top+size};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&area,&rect,&ds)) return 0;
    int ok=ds.ddpfPixelFormat.dwRGBBitCount==32;
    if (ok) for (int y=max(0,y0-top);y<min(size,y0-top+size);y++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
        const DWORD *src=hat.pixels+size*(y+top-y0);
        for (int x=max(0,x0-left);x<min(size,x0-left+size);x++) {
            DWORD p=src[x+left-x0],a=p>>24;
            if (a) row[x]=(p&0xffffff)+(attenuate(row[x],256-a)&0xffffff);
        }
    }
    unlockOverlay(&area,&rect);
    return ok;
}
