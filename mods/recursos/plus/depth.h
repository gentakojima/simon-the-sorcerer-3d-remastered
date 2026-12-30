/* 077. The original loader picks a D16 surface even at 32-bit colour.
   With a 10 to 30,000 frustum that loses the separation between the
   waterfall and its rock ledges. Ask the same HAL for its depth formats
   and leave the game's projection and depth tests alone. */
typedef struct {
    DDPIXELFORMAT formats[8];
    unsigned count;
} DepthOffers;
static int deepBuffer;

static int precisionBits(const DDPIXELFORMAT *f) {
    if (!(f->dwFlags&DDPF_ZBUFFER) || f->dwZBufferBitDepth>32) return 0;
    DWORD mask=f->dwZBitMask;
    if (mask) {
        int bits=0;
        while (mask) {mask&=mask-1;bits++;}
        return bits;
    }
    int stencil=(f->dwFlags&DDPF_STENCILBUFFER)?(int)f->dwStencilBitDepth:0;
    return (int)f->dwZBufferBitDepth-stencil;
}
static int depthRank(const DDPIXELFORMAT *f) {
    /* At equal precision prefer a plain 32-bit storage format. */
    return precisionBits(f)*4+2*!(f->dwFlags&DDPF_STENCILBUFFER)+(f->dwZBufferBitDepth==32);
}
static HRESULT WINAPI offerDepth(DDPIXELFORMAT *f,void *context) {
    DepthOffers *list=context;
    if (!f || f->dwSize!=sizeof *f || precisionBits(f)<24) return D3DENUMRET_OK;
    unsigned i=0,limit=sizeof list->formats/sizeof list->formats[0];
    while (i<list->count && depthRank(list->formats+i)>=depthRank(f)) i++;
    if (i<limit) {
        if (list->count<limit) ++list->count;
        for (unsigned j=list->count-1;j>i;j--) list->formats[j]=list->formats[j-1];
        list->formats[i]=*f;
    }
    return D3DENUMRET_OK;
}
static HRESULT createDisplaySurface(IDirectDraw4 *d,DDSURFACEDESC2 *ds,Surf **out,IUnknown *outer) {
    if (deepBuffer && ds && out && !outer && (ds->ddsCaps.dwCaps&DDSCAPS_ZBUFFER) &&
        (ds->dwFlags&DDSD_PIXELFORMAT) && precisionBits(&ds->ddpfPixelFormat)==16 &&
        !(ds->ddpfPixelFormat.dwFlags&DDPF_STENCILBUFFER)) {
        IDirect3D3 *d3=NULL;
        if (SUCCEEDED(dd4.QueryInterface(d,&IID_IDirect3D3,(void**)&d3))) {
            DepthOffers list={0};
            HRESULT hr=IDirect3D3_EnumZBufferFormats(d3,&IID_IDirect3DHALDevice,offerDepth,&list);
            IDirect3D3_Release(d3);
            if (SUCCEEDED(hr)) for (unsigned i=0;i<list.count;i++) {
                DDSURFACEDESC2 request=*ds;
                request.ddpfPixelFormat=list.formats[i];
                Surf *depth=NULL;
                hr=dd4.CreateSurface(d,&request,&depth,NULL);
                if (SUCCEEDED(hr) && depth) {
                    *out=depth;
                    return hr;
                }
            }
        }
    }
    return dd4.CreateSurface(d,ds,out,outer);
}
