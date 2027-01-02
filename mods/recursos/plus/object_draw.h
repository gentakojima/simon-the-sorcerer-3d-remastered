/* Only used for interactive scenery without a world icon. */
static void missingWorldIcon(HDC dc,int action,int x,int y,int r) {
    HGDIOBJ pen=SelectObject(dc,GetStockObject(DC_PEN));
    HGDIOBJ brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,RGB(246,202,119));
    SetDCBrushColor(dc,RGB(230,150,60));
    int q=r/2;
    if (action==ACT_EXAMINE) {
        POINT eye[]={{x-r,y},{x-q,y-q},{x,y-q-1},{x+q,y-q},{x+r,y},
                     {x+q,y+q},{x,y+q+1},{x-q,y+q}};
        SetDCBrushColor(dc,RGB(255,235,174));
        Polygon(dc,eye,8);
        SetDCPenColor(dc,RGB(43,27,30));SetDCBrushColor(dc,RGB(34,141,130));
        Ellipse(dc,x-q,y-q,x+q+1,y+q+1);
        SetDCBrushColor(dc,RGB(37,24,30));
        int p=max(1,q/2);
        Ellipse(dc,x-p,y-p,x+p+1,y+p+1);
        SetPixelV(dc,x-p,y-p,RGB(255,254,232));
    } else {
        int p=max(1,r/4);
        POINT star[]={{x,y-r},{x+p,y-p},{x+r,y},{x+p,y+p},
                      {x,y+r},{x-p,y+p},{x-r,y},{x-p,y-p}};
        Polygon(dc,star,8);
        SetDCBrushColor(dc,RGB(255,251,189));
        Ellipse(dc,x-p,y-p,x+p+1,y+p+1);
    }
    SelectObject(dc,brush);SelectObject(dc,pen);
}

/* 091, 108. Render the icon without a decorative backing. Use the same
   screen rectangle and fade as its native NiScreenPolygon. */
static OverlayBuffer iconBuffers[3];
static int iconSurfaceFailed;
static int drawHudItem(int slot,float *v,int offset,const ItemIcon *icon,int symbol) {
    int x=(int)lroundf(ancho*(v[0]-offset)),y=(int)lroundf(alto*(1.f-v[7]));
    int w=(int)lroundf(ancho*(v[3]-offset))-x,h=(int)lroundf(alto*(1.f-v[1]))-y;
    if (w<8 || h<8 || w>ancho/4 || h>alto/4) return 0;
    if (!icon) {
        /* A few objects have verbs but no usable icon. */
        HDC dc;
        if (SUCCEEDED(IDirectDrawSurface4_GetDC(back,&dc))) {
            missingWorldIcon(dc,symbol,x+w/2,y+h/2,min(w,h)/3);
            IDirectDrawSurface4_ReleaseDC(back,dc);
        }
        return 1;
    }
    int side=min(w,h),scale=max(icon->w,icon->h);
    int dx=max(1,side*icon->w/scale),dy=max(1,side*icon->h/scale);
    x+=(w-dx)/2;y+=(h-dy)/2;
    RECT rect={x,y,x+dx,y+dy};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    OverlayBuffer *area=&iconBuffers[slot-3];
    if (!lockOverlay(area,&rect,&ds)) return 0;
    int fade=limitar((int)lroundf(CAMPO(float,0x2b0c)*256),0,256);
    if (slot==4) fade/=2;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int j=0;j<dy;j++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+j*ds.lPitch);
        for (int i=0;i<dx;i++) {
            DWORD p=iconSample(icon,i,j,dx,dy);
            if (fade!=256) p=attenuate(p,fade);
            DWORD a=p>>24;
            if (a) row[i]=(p&0xffffff)+attenuate(row[i],256-a);
        }
    }
    unlockOverlay(area,&rect);
    return ds.ddpfPixelFormat.dwRGBBitCount==32;
}
static void drawPointedObject(void) {
    const PointedObject *object=previewObject();
    if (!object || !(CAMPO(float,0x2b0c)>0)) return;
    float *v=hudVertices(3);
    if (!v || !(v[0]>=2 && v[3]<=3 && v[1]>=0 && v[7]<=1)) return;
    drawHudItem(3,v,2,lookupIcon(object->icon,0),object->verbs&VERB_ACTION?ACT_INTERACT:ACT_EXAMINE);
}

/* The camera's screen polygon list is authoritative during cutscenes
   and camera changes. Never keep scene pointers between frames. */
static const char *hudItemName(int slot) {
    BYTE *cam=CAMPO(BYTE*,0x294);
    if (!cam || !*(BYTE*)(0x66ceac+slot-3)) return NULL;
    BYTE *quad=CAMPO(BYTE*,0x2960+slot*4);
    BYTE **list=*(BYTE***)(cam+0x190);
    unsigned n=*(unsigned*)(cam+0x198);
    if (!list || !n || n>4096) return NULL;
    while (n && list[n-1]!=quad) --n;
    if (!n) return NULL;
    if (slot==5) {
        if (CAMPO(BYTE,0x2fc) || CAMPO(BYTE,0x80)) return "no_inv";
        BYTE *item=CAMPO(BYTE*,0x28c8);
        return item?*(char**)(item+4):NULL;
    }
    BYTE *object=CAMPO(BYTE*,0x2b00+4*(slot-3));
    if (!object || (object!=CAMPO(BYTE*,0xc08) && object!=CAMPO(BYTE*,0xc0c))) return NULL;
    return objectIcon(object);
}

/* Move only the replaced quads for the next render. If an item changes
   while its quad is off screen, draw the new original for one frame
   before returning control to the engine. */
static void inventoryHud(int prepare,int loading) {
    if (!hdIcons) return;
    int visible=!loading && !libro && FLAG(512) && FLAG(512)!=14 &&
                !CAMPO(BYTE,0x6c8) && CAMPO(float,0x2b0c)>0;
    for (int slot=3;slot<=5;slot++) {
        float *v=hudVertices(slot);
        if (!v || (!prepare && !replaceHudIcon(v,0)) || !visible) continue;
        const char *id=hudItemName(slot);
        if (!id) continue;
        const ItemIcon *icon=lookupIcon(id,prepare);
        if (!icon) continue;
        if (prepare) {
            if (!iconSurfaceFailed) replaceHudIcon(v,1);
        } else if (!drawHudItem(slot,v,0,icon,0)) iconSurfaceFailed=1;
    }
}
