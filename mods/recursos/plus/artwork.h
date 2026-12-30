/* Load the two painted textures once using Windows' built-in PNG decoder.
   Alpha is premultiplied before sampling to avoid halos around the gold ink. */
typedef struct { int w,h; DWORD *pixels; } Picture;

static Picture loadPicture(const WCHAR *name,UINT w,UINT h) {
    Picture result={0};
    WCHAR path[MAX_PATH];
    DWORD len=GetFullPathNameW(name,MAX_PATH,path,NULL);
    if (!len || len>=MAX_PATH) return result;
    HRESULT com=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    IWICImagingFactory *factory=NULL;
    IWICBitmapDecoder *decoder=NULL;
    IWICBitmapFrameDecode *frame=NULL;
    IWICFormatConverter *converter=NULL;
    UINT x,y;
    if (SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,
                                    &IID_IWICImagingFactory,(void**)&factory)) &&
        SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(factory,path,NULL,GENERIC_READ,
                                           WICDecodeMetadataCacheOnLoad,&decoder)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder,0,&frame)) &&
        SUCCEEDED(IWICBitmapFrameDecode_GetSize(frame,&x,&y)) && w==x && h==y &&
        SUCCEEDED(IWICImagingFactory_CreateFormatConverter(factory,&converter)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(converter,(IWICBitmapSource*)frame,
           &GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom))) {
        DWORD *data=malloc(w*h*4);
        if (data && SUCCEEDED(IWICFormatConverter_CopyPixels(converter,NULL,4*w,4*w*h,(BYTE*)data)))
            result=(Picture){(int)w,(int)h,data};
        else free(data);
    }
    if (converter) IWICFormatConverter_Release(converter);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (factory) IWICImagingFactory_Release(factory);
    if (SUCCEEDED(com)) CoUninitialize();
    return result;
}

/* The native book is an animated 3D model over a 2D background. Replace
   only the background, before the game draws the model, charms and slots.
   Use the very same painted image to extend it into the widescreen margins. */
static Surf *desk;
static int deskEnabled,paintedDesk;
static int deskWidth(void) {return min(ancho,alto*16/9);}
static int nativeWidth(void) {return min(ancho,alto*4/3);}
static RECT deskCenter(void) {
    int w=deskWidth(),m=(w-nativeWidth())/2;
    return (RECT){m,0,w-m,alto};
}
static int loadDesk(void) {
    if (desk) return 1;
    if (!deskEnabled) return 0;
    Picture pic=loadPicture(L"DeskHD.png",1672,941);
    if (!pic.pixels) {deskEnabled=0;return 0;}
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    ds.dwFlags=DDSD_CAPS|DDSD_WIDTH|DDSD_HEIGHT;
    ds.dwWidth=deskWidth();ds.dwHeight=alto;
    ds.ddsCaps.dwCaps=DDSCAPS_OFFSCREENPLAIN;
    if (SUCCEEDED(dd4.CreateSurface(driver,&ds,&desk,NULL))) {
        HDC dc;
        if (SUCCEEDED(IDirectDrawSurface4_GetDC(desk,&dc))) {
            BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            b.bmiHeader.biWidth=pic.w;b.bmiHeader.biHeight=-pic.h;
            b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
            SetStretchBltMode(dc,HALFTONE);SetBrushOrgEx(dc,0,0,NULL);
            StretchDIBits(dc,0,0,deskWidth(),alto,0,0,pic.w,pic.h,pic.pixels,&b,DIB_RGB_COLORS,SRCCOPY);
            /* Functional item slots are laid on top by the game. */
            int l=(deskWidth()-nativeWidth())/2;
            for (int i=0;i<3;i++) {
                int x=l+(655+115*i)*nativeWidth()/1024;
                int y=alto*18/768,d=nativeWidth()*98/1024;
                RECT r={x,y,x+d,y+d};
                HBRUSH fill=CreateSolidBrush(RGB(44,30,31)),edge=CreateSolidBrush(RGB(197,151,73));
                FillRect(dc,&r,fill);FrameRect(dc,&r,edge);
                InflateRect(&r,-3,-3);FrameRect(dc,&r,edge);
                DeleteObject(fill);DeleteObject(edge);
            }
            IDirectDrawSurface4_ReleaseDC(desk,dc);
        } else {IDirectDrawSurface4_Release(desk);desk=NULL;}
    }
    free(pic.pixels);
    return desk!=NULL;
}
static void extendDesk(void) {
    int x=(ancho-deskWidth())/2;
    RECT r=deskCenter(),left={0,0,r.left,alto},right={r.right,0,deskWidth(),alto};
    RECT dst=left;
    if (r.left<=0) return;
    OffsetRect(&dst,x,0);ss.Blt(back,&dst,desk,&left,DDBLT_WAIT,NULL);
    dst=right;OffsetRect(&dst,x,0);ss.Blt(back,&dst,desk,&right,DDBLT_WAIT,NULL);
}
