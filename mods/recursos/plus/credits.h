/* Mod 030. Credit continues to run on the original timeline. Overlay the
   current credit at display resolution, preserving deliberate line breaks. */
static int modernCredits;
static struct {
    char original[LINE_LEN];
    int width,height;
    DWORD *pixels;
} card;
static int composeCredits(const char *text) {
    WCHAR content[LINE_LEN];
    int author=strstr(text,"GPT Astra 6.3")!=NULL;
    int translation=langIndex==4 && strstr(text,"Robotnick")!=NULL;
    if (!MultiByteToWideChar(scriptEncoding(),0,text,-1,content,LINE_LEN)) return 0;
    int w=min(ancho*9/10,alto*121/100),pad=max(10,alto/26);
    int h=0,fs=alto*42/1000;
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return 0;
    HFONT font=NULL;
    HGDIOBJ oldFont=NULL;
    RECT bounds={pad,pad,w-pad,alto-pad};
    UINT flags=DT_CENTER|DT_WORDBREAK|DT_NOPREFIX;
    if (!author) {
        for (;;) {
            font=CreateFontW(-fs,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,
                             DEFAULT_PITCH,L"Georgia");
            if (!font) {DeleteDC(dc);return 0;}
            oldFont=SelectObject(dc,font);
            RECT t=bounds;
            h=DrawTextW(dc,content,-1,&t,flags|DT_CALCRECT);
            if ((h<alto*72/100 && t.right<=bounds.right) || fs<=12) break;
            SelectObject(dc,oldFont);DeleteObject(font);fs--;
        }
        h=max(h,fs)+2*pad;
    } else {
        w=min(w,alto*99/100);
        h=alto*(translation?54:41)/100;
    }
    int ok=0;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    if (image && h<alto) {
        HGDIOBJ old=SelectObject(dc,image);
        memset(pixels,0,w*h*4);
        RECT panelRect={0,0,w,h};
        shape(dc,panelRect,pad,RGB(20,12,30),RGB(95,54,24));
        InflateRect(&panelRect,-max(2,pad/8),-max(2,pad/8));
        shape(dc,panelRect,pad,RGB(20,12,30),RGB(221,177,98));
        SetBkMode(dc,TRANSPARENT);
        if (author) {
            COLORREF gold=RGB(250,204,120),light=RGB(255,249,230);
            int header=alto*119/1000;
            rotulo(dc,(RECT){pad,0,w-pad,header},"REMASTERED",alto/20,gold);
            fondo(dc,(RECT){w/4,header-pad/3,w*3/4,header-pad/3+max(1,alto/580)},RGB(204,154,83));
            const char *titles[]={"Remastered by","With help from","Original Spanish translation"};
            const char *names[]={"Jorge Suárez de Lis","GPT Astra 6.3","Robotnick"};
            int n=translation?3:2;
            for (int i=0;i<n;i++) {
                int y=header+alto*131*i/1000;
                rotulo(dc,(RECT){pad,y,w-pad,y+alto*43/1000},titles[i],alto*32/1000,gold);
                rotulo(dc,(RECT){pad,y+alto*43/1000,w-pad,y+alto*97/1000},names[i],alto*46/1000,light);
            }
        } else {
            bounds.bottom=h-pad;SetTextColor(dc,RGB(255,246,215));
            DrawTextW(dc,content,-1,&bounds,flags);
        }
        GdiFlush();
        DWORD *data=malloc(w*h*4);
        if (data) {
            for (int i=0;i<w*h;i++) {
                DWORD pix=pixels[i]&0xffffff;
                data[i]=tint(pix,!pix?0:pix==0x140c1e?197:256);
            }
            free(card.pixels);card.pixels=data;
            card.width=w;card.height=h;
            lstrcpynA(card.original,text,LINE_LEN);
            ok=1;
        }
        SelectObject(dc,old);
    }
    if (image) DeleteObject(image);
    if (font) {SelectObject(dc,oldFont);DeleteObject(font);}
    DeleteDC(dc);
    return ok;
}
static void drawCredits(void) {
    if (!modernCredits || !CAMPO(BYTE,0x6bd) || (menu && CAMPO(BYTE,0x6ed))) return;
    BYTE *line=CAMPO(BYTE*,0x628);
    if (!line) return;
    const char *text=(const char*)line+0x64;
    if (!*text || ((!card.pixels || strcmp(text,card.original)) && !composeCredits(text))) return;
    int x0=(ancho-card.width)/2,y0=(alto-card.height)/2;
    RECT r={x0,y0,x0+card.width,y0+card.height};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (FAILED(IDirectDrawSurface4_Lock(back,&r,&ds,DDLOCK_WAIT,NULL))) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int y=0;y<card.height;y++) {
        DWORD *dst=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
        DWORD *src=card.pixels+y*card.width;
        for (int x=0;x<card.width;x++) dst[x]=over(src[x],dst[x]);
    }
    IDirectDrawSurface4_Unlock(back,NULL);
}
