/* Display a mouse preview inside the native eye frame without changing
   the two gameplay focus slots. Cache the small icon until it changes. */
static void drawPointedObject(void) {
    static Surf *badge;
    static char icon[86];
    static int side,verbs;
    const PointedObject *object=previewObject();
    if (!object || !(CAMPO(float,0x2b0c)>0)) return;
    float *v=hudVertices(3);
    if (!v || !(v[0]>=0 && v[3]<=1 && v[1]>=0 && v[7]<=1)) return;
    int x=(int)(ancho*v[0]),y=(int)(alto*(1.f-v[7]));
    int w=(int)ceilf(ancho*v[3])-x,h=(int)ceilf(alto*(1.f-v[1]))-y;
    if (w<8 || h<8 || w>ancho/4 || h>alto/4) return;
    int size=max(w,h);
    if (!badge || size!=side || verbs!=object->verbs || strcmp(icon,object->icon)) {
        if (badge && size!=side) {IDirectDrawSurface4_Release(badge);badge=NULL;}
        if (!badge) badge=lienzo(size,size);
        if (!badge) return;
        HDC dc;
        if (FAILED(IDirectDrawSurface4_GetDC(badge,&dc))) return;
        RECT rect={0,0,size,size};
        fondo(dc,rect,RGB(40,26,27));
        if (!namedBadge(dc,object->icon,size/2,size/2,size*91/100))
            actionSymbol(dc,object->verbs&VERB_ACTION?ACT_INTERACT:ACT_EXAMINE,size/2,size/2,size/3);
        IDirectDrawSurface4_ReleaseDC(badge,dc);
        side=size;verbs=object->verbs;strcpy(icon,object->icon);
    }
    RECT dst={x,y,x+w,y+h},src={0,0,side,side};
    ss.Blt(back,&dst,badge,&src,DDBLT_WAIT,NULL);
}
