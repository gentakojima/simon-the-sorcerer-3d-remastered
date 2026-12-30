/* Mod 040. Render the translated label once. Only the small circle needs
   updating during a hold, independently of refresh rate or text settings. */
static HintCache skipBadge;
static int buildSkipBadge(int h) {
    WCHAR label[64];
    localized(label,64,"Skip");
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return 0;
    HFONT font=CreateFontW(-h*44/100,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Arial");
    if (!font) {DeleteDC(dc);return 0;}
    HGDIOBJ oldFont=SelectObject(dc,font);
    SIZE ext={0};
    GetTextExtentPoint32W(dc,label,lstrlenW(label),&ext);
    int w=h+ext.cx+h*2/5,ok=0;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    if (image) {
        HGDIOBJ old=SelectObject(dc,image);
        memset(pixels,0,w*h*4);
        shape(dc,(RECT){0,0,w,h},h,RGB(21,17,30),RGB(167,125,70));
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,RGB(255,244,211));
        RECT r={h,0,w-h/4,h};
        DrawTextW(dc,label,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        GdiFlush();
        DWORD *data=malloc(w*h*4);
        if (data) {
            for (int i=0;i<w*h;i++) {
                DWORD pix=pixels[i]&0xffffff;
                data[i]=tint(pix,!pix?0:pix==0x15111e?215:256);
            }
            free(skipBadge.pixels);
            skipBadge=(HintCache){langIndex,w,h,data};
            ok=1;
        }
        SelectObject(dc,old);
        DeleteObject(image);
    }
    SelectObject(dc,oldFont);DeleteObject(font);DeleteDC(dc);
    return ok;
}

static void drawSkipRing(float progress) {
    const int h=max(30,alto/20),margin=max(8,alto/40);
    if ((!skipBadge.pixels || skipBadge.h!=h || skipBadge.code!=langIndex) &&
        !buildSkipBadge(h)) return;
    const float tau=6.28318530718f,theta=tau*progress;
    const float r=.317f*h,half=.042f*h;
    const float tx=r*sinf(theta),ty=-r*cosf(theta);
    /* Clockwise from twelve o'clock, with a round tip. Compute coverage
       at pixel centres so the thin arc stays smooth down to 720p. */
    for (int y=0;y<h;y++) for (int x=0;x<h;x++) {
        float u=x+.5f-h*.5f,v=y+.5f-h*.5f,d=sqrtf(u*u+v*v);
        if (d>r+half+.5f) continue;
        float edge=half+.5f-fabsf(d-r);
        DWORD color=0x15111e;
        if (edge>0) {
            float angle=atan2f(u,-v);
            if (angle<0) angle+=tau;
            float end=half+.5f-hypotf(u-tx,v-ty);
            float light=angle<=theta?1.f:end;
            DWORD gold=over(tint(0xffcf64,limitar((int)(light*256),0,256)),0x685844);
            color=over(tint(gold,limitar((int)(edge*256),0,256)),color);
        } else if (fabsf(v)<.13f*h) {
            float dist=fabsf(fabsf(u+.82f*fabsf(v)-.04f*h)-.062f*h);
            float arrow=min(.03f*h+.5f-dist,.12f*h+.5f-fabsf(v));
            color=over(tint(0xffe6a3,limitar((int)(arrow*256),0,256)),color);
        }
        skipBadge.pixels[y*skipBadge.w+x]=color;
    }
    int y=margin;
    if (CAMPO(float,0x2b0c)>.01f && FLAG(512)!=2) y+=alto/6;
    blendHint(&skipBadge,ancho-skipBadge.w-margin,y);
}
