/* 081. A short list of verbs beside the pointer. The held icon is read
   from the same inventory record as the journal. Build only on changes. */
static void actionSymbol(HDC dc,int action,int x,int y,int r) {
    if (action==ACT_USE) {
        itemBadge(dc,CAMPO(BYTE*,0x28c8),x,y,r*2);
        return;
    }
    HGDIOBJ pen=SelectObject(dc,GetStockObject(DC_PEN));
    HGDIOBJ brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,RGB(246,202,119));
    SetDCBrushColor(dc,RGB(230,150,60));
    int q=r/2;
    if (action==ACT_FAIRY) {
        for (int d=-1;d<=1;d+=2) {
            POINT wing[]={{x,y},{x+d*q,y-r},{x+d*r,y-r},{x+d*r,y-q},
                          {x+d*q,y},{x+d*r,y+q},{x+d*q,y+q+1}};
            SetDCBrushColor(dc,RGB(165,218,206));
            Polygon(dc,wing,7);
        }
        SetDCBrushColor(dc,RGB(255,230,130));
        Ellipse(dc,x-q/2,y-r+1,x+q/2+1,y-q+2);
        Ellipse(dc,x-q/2,y-q+2,x+q/2+1,y+r);
    } else if (action==ACT_EXAMINE || action==ACT_LOOK) {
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
    } else if (action==ACT_CROUCH) {
        int d=CAMPO(BYTE,0x2fc)?-1:1;
        POINT chevron[]={{x-r,y-d*q},{x,y},{x+r,y-d*q},{x+r,y},{x,y+d*r*3/4},{x-r,y}};
        Polygon(dc,chevron,6);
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
static int paintActions(HintCache *cache,int hot) {
    static const char *names[]={"Action","Examine","Use","Look","Crouch","Call the Fairy Godmother"};
    int w=popup.w,h=popup.h,u=popup.row,p=popup.pad;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof b.bmiHeader;
    b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return 0;
    DWORD *pixels=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    if (!image) {DeleteDC(dc);return 0;}
    HGDIOBJ old=SelectObject(dc,image);
    memset(pixels,0,w*h*4);
    SetBkMode(dc,TRANSPARENT);
    shape(dc,(RECT){0,0,w,h},p*4,RGB(79,45,34),RGB(42,22,18));
    shape(dc,(RECT){1,1,w-1,h-1},p*4,RGB(34,23,34),RGB(228,179,93));
    WCHAR label[ACT_COUNT][64];
    for (int i=0;i<popup.count;i++) {
        int id=actionAt(&popup,i);
        localized(label[i],64,id==ACT_CROUCH && CAMPO(BYTE,0x2fc)?"Stand up":names[id]);
    }
    /* Pick one type size for every row, including the highlighted one. */
    int size=u*46/100,left=u+p,right=w-p*2;
    HFONT font;
    HGDIOBJ oldFont;
    for (;;) {
        font=CreateFontW(-size,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Arial");
        oldFont=SelectObject(dc,font);
        int width=0;
        for (int i=0;i<popup.count;i++) {
            SIZE extent={0};
            GetTextExtentPoint32W(dc,label[i],lstrlenW(label[i]),&extent);
            width=max(width,extent.cx);
        }
        if (width<=right-left || size<=9) break;
        SelectObject(dc,oldFont);DeleteObject(font);size--;
    }
    for (int i=0;i<popup.count;i++) {
        int id=actionAt(&popup,i),y=p+i*u;
        if (id==hot)
            shape(dc,(RECT){p,y,w-p,y+u},2*p,RGB(107,46,34),RGB(187,121,55));
        else if (i && actionAt(&popup,i-1)!=hot)
            fondo(dc,(RECT){2*p,y,w-2*p,y+1},RGB(99,69,55));
        actionSymbol(dc,id,p+u/2,y+u/2,u*29/100);
        RECT text={left,y,right,y+u};
        SetTextColor(dc,id==hot?RGB(255,233,165):RGB(255,248,225));
        DrawTextW(dc,label[i],-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    }
    GdiFlush();
    DWORD *data=malloc(w*h*4);
    if (data) {
        for (int i=0;i<w*h;i++) {
            DWORD pix=pixels[i]&0xffffff;
            data[i]=tint(pix,!pix?0:pix==0x221722?233:256);
        }
        free(cache->pixels);*cache=(HintCache){hot,w,h,data};
    }
    SelectObject(dc,oldFont);DeleteObject(font);
    SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);
    return data!=NULL;
}
static void drawActions(void) {
    static HintCache cache;
    int hot=casilla();
    if ((!cache.pixels || actionDirty || cache.code!=hot) && !paintActions(&cache,hot)) {
        dismissActions();
        return;
    }
    actionDirty=0;
    blendHint(&cache,popup.left,popup.top);
}
