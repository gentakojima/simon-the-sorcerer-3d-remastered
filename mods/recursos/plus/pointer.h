/* 052. Keep fractional coverage all the way to the back buffer. The
   first solid pixel of the point is the hotspot at every resolution. */
static Picture lightHat(const Picture *hat,int pad) {
    int size=hat->w+pad*2,rr=pad*pad;
    Picture lit={size,size,calloc(size*size,sizeof(DWORD))};
    if (!lit.pixels) return lit;
    /* Build an amber glow from the actual silhouette once per size.
       Keep the stars, shading and transparent coverage of the original. */
    for (int y=-pad;y<hat->h+pad;y++) for (int x=-pad;x<hat->w+pad;x++) {
        DWORD p=x>=0 && y>=0 && x<hat->w && y<hat->h?hat->pixels[y*hat->w+x]:0;
        int a=p>>24,halo=0;
        if (a<255) for (int j=max(-y,-pad);j<=min(hat->h-1-y,pad);j++)
            for (int i=max(-x,-pad);i<=min(hat->w-1-x,pad);i++) {
                int k=rr-i*i-j*j;
                if (k<=0) continue;
                int alpha=hat->pixels[(y+j)*hat->w+x+i]>>24;
                int power=alpha*k/rr;
                halo=max(halo,power*k/rr);
            }
        int glow=(255-a)*halo/255;
        int r=(p>>16)&255,g=(p>>8)&255,b=p&255;
        r+=(a-r)*3/5+glow;
        g+=(a-g)*3/10+glow*(151+halo*95/255)/255;
        b+=(a-b)/14+glow*(22+halo/3)/255;
        lit.pixels[(y+pad)*size+x+pad]=((DWORD)(a+glow)<<24)|(r<<16)|(g<<8)|b;
    }
    return lit;
}
static int drawHatCursor(void) {
    static Picture hat,bright;
    static OverlayBuffer area;
    static int hx,hy;
    int size=max(32,alto/20);
    int pad=max(4,size/8);
    if (px<0 || py<0 || px>=ancho || py>=alto || size>ancho || size>alto) return 0;
    if (size!=hat.h) {
        Picture source=loadPicture(L"WizardHat.png",1254,1254);
        if (!source.pixels) {hatCursor=0;return 0;}
        free(hat.pixels);hat=(Picture){0};
        makeLetter(&hat,&source,(RECT){0,0,1254,1254},size);
        free(source.pixels);
        if (!hat.pixels) {hatCursor=0;return 0;}
        free(bright.pixels);
        bright=lightHat(&hat,pad);
        hx=hy=size/5;
        for (int y=0;y<size/5;y++) for (int x=0;x<size/5;x++)
            if (x+y<hx+hy && (hat.pixels[y*size+x]>>24)>=128) {hx=x;hy=y;}
    }
    /* Clip at the display edges without clamping the point or mirroring
       the sprite. A constant-size transfer keeps the overlay reusable. */
    const Picture *sprite=litHat && bright.pixels?&bright:&hat;
    int extra=sprite==&bright?pad:0;
    int x0=px-hx-extra,y0=py-hy-extra;
    size=sprite->w;
    int left=limitar(x0,0,ancho-size),top=limitar(y0,0,alto-size);
    RECT rect={left,top,left+size,top+size};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&area,&rect,&ds)) return 0;
    int ok=ds.ddpfPixelFormat.dwRGBBitCount==32;
    if (ok) for (int y=max(0,y0-top);y<min(size,y0-top+size);y++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
        const DWORD *src=sprite->pixels+size*(y+top-y0);
        for (int x=max(0,x0-left);x<min(size,x0-left+size);x++) {
            DWORD p=src[x+left-x0],a=p>>24;
            if (a) row[x]=(p&0xffffff)+(attenuate(row[x],256-a)&0xffffff);
        }
    }
    unlockOverlay(&area,&rect);
    return ok;
}
