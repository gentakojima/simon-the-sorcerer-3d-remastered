/* 091. Show only the pointer target in the engine's icon rectangle.
   Use the icon alpha directly, including holes and translucent edges. */
static DWORD iconMix(DWORD a,DWORD b,unsigned weight) {
    DWORD rb=((a&0xff00ff)*(256-weight)+(b&0xff00ff)*weight)>>8;
    DWORD ag=(((a>>8)&0xff00ff)*(256-weight)+((b>>8)&0xff00ff)*weight);
    return (rb&0xff00ff)|(ag&0xff00ff00);
}
static DWORD iconSample(const ItemIcon *icon,int x,int y,int w,int h) {
    int u=limitar((2*x+1)*128*icon->w/w-128,0,(icon->w-1)*256);
    int v=limitar((2*y+1)*128*icon->h/h-128,0,(icon->h-1)*256);
    int x0=u>>8,x1=min(x0+1,icon->w-1),y0=v>>8,y1=min(y0+1,icon->h-1);
    const DWORD *a=icon->pixels+(icon->h-1-y0)*icon->w;
    const DWORD *b=icon->pixels+(icon->h-1-y1)*icon->w;
    return iconMix(iconMix(a[x0],a[x1],u&255),iconMix(b[x0],b[x1],u&255),v&255);
}
static void drawPointedObject(void) {
    static OverlayBuffer area;
    static ItemIcon icon;
    static char name[86];
    static int loaded;
    const PointedObject *object=previewObject();
    if (!object || !(CAMPO(float,0x2b0c)>0)) return;
    float *v=hudVertices(3);
    if (!v || !(v[0]>=2 && v[3]<=3 && v[1]>=0 && v[7]<=1)) return;
    int x=(int)lroundf(ancho*(v[0]-2)),y=(int)lroundf(alto*(1.f-v[7]));
    int w=(int)lroundf(ancho*(v[3]-2))-x,h=(int)lroundf(alto*(1.f-v[1]))-y;
    if (w<8 || h<8 || w>ancho/4 || h>alto/4) return;
    if (strcmp(name,object->icon)) {
        strcpy(name,object->icon);
        loaded=readItemIcon(name,&icon);
    }
    if (!loaded) {
        /* A few objects have verbs but no usable icon. */
        HDC dc;
        if (SUCCEEDED(IDirectDrawSurface4_GetDC(back,&dc))) {
            actionSymbol(dc,object->verbs&VERB_ACTION?ACT_INTERACT:ACT_EXAMINE,x+w/2,y+h/2,min(w,h)/3);
            IDirectDrawSurface4_ReleaseDC(back,dc);
        }
        return;
    }
    RECT rect={x,y,x+w,y+h};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&area,&rect,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int j=0;j<h;j++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+j*ds.lPitch);
        for (int i=0;i<w;i++) {
            DWORD p=iconSample(&icon,i,j,w,h),a=p>>24;
            if (a) row[i]=(p&0xffffff)+attenuate(row[i],256-a);
        }
    }
    unlockOverlay(&area,&rect);
}
