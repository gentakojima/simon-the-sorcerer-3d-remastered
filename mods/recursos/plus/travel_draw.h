/* Decorative table, hand-drawn map and a legible destination strip.
   The original script continues to decide which landmarks are visible. */
static void travelText(HDC dc,RECT r,const WCHAR *s,int size,int serif,COLORREF color,UINT align) {
    for (int h=size;h>=8;--h) {
        HFONT font=CreateFontW(-h,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,
            serif?L"Georgia":L"Tahoma");
        if (!font) return;
        HGDIOBJ old=SelectObject(dc,font);
        RECT bounds=r;
        UINT flags=align|DT_NOPREFIX;
        int lines=DrawTextW(dc,s,-1,&bounds,flags|DT_CALCRECT);
        int fits=(lines<=r.bottom-r.top && bounds.right<=r.right+1) || h==8;
        if (fits) {
            SetTextColor(dc,color);
            r.top+=max(0,(r.bottom-r.top-lines)/2);
            DrawTextW(dc,s,-1,&r,flags);
        }
        SelectObject(dc,old);DeleteObject(font);
        if (fits) return;
    }
}
static void travelSign(HDC dc,int x,int y,int w,const char *label) {
    TravelLayout *r=&travel.layout;
    int cx=r->left+x*r->width/1000,cy=r->top+y*r->height/1000;
    int half=w*r->width/2000;
    RECT rect={cx-half,cy-r->height/35,cx+half,cy+r->height/35};
    WCHAR text[64];localized(text,64,label);
    travelText(dc,rect,text,r->height/26,1,RGB(118,47,18),DT_CENTER|DT_SINGLELINE);
}
static int travelPaper(int city) {
    TravelLayout *r=&travel.layout;
    travel.base=lienzo(ancho,alto);travel.page=lienzo(ancho,alto);
    if (!travel.base || !travel.page) return 0;
    Picture board=loadPicture(L"TravelDesk.png",1914,822);
    Picture sheet=loadPicture(city?L"TravelCity.png":L"TravelForest.png",1448,1086);
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    int ok=0;
    if (board.pixels && sheet.pixels &&
        SUCCEEDED(IDirectDrawSurface4_Lock(travel.base,NULL,&ds,DDLOCK_WAIT,NULL))) {
        /* Retain the proportions of the receiver and candle. Vary only
           the width of the blank wood between the two painted edges. */
        int rim=min(alto*46/100,r->left+alto/18);
        float step=(float)board.h/alto,inset=rim*step;
        ok=ds.ddpfPixelFormat.dwRGBBitCount==32 &&
           scaleArt(&ds,board,0,rim,0,step) &&
           scaleArt(&ds,board,rim,ancho-2*rim,inset,(board.w-2*inset)/(ancho-2*rim)) &&
           scaleArt(&ds,board,ancho-rim,rim,board.w-inset,step) &&
           scaleArtRows(&ds,sheet,r->left,r->top,r->width,r->height,0,(float)sheet.w/r->width,1);
        IDirectDrawSurface4_Unlock(travel.base,NULL);
    }
    free(sheet.pixels);free(board.pixels);
    HDC dc;
    if (!ok || FAILED(IDirectDrawSurface4_GetDC(travel.base,&dc))) return 0;
    SetBkMode(dc,TRANSPARENT);
    if (city) {
        travelSign(dc,354,207,230,"To the forest");
        travelSign(dc,114,721,175,"To the swamp");
    } else travelSign(dc,802,78,221,"To Poliganis");
    IDirectDrawSurface4_ReleaseDC(travel.base,dc);
    int pad=r->bar/48,top=r->topBar+pad,bottom=r->bottomBar-pad;
    int right=r->rightEnd-pad;
    travel.cancel=(RECT){right-r->button,top,right,bottom};
    right-=r->button+pad/2;
    travel.go=(RECT){right-r->button,top,right,bottom};
    return 1;
}

/* Subpixel samples of the small enamel markers. Highlights and silhouettes
   are distinct even when a player cannot distinguish red from green. */
static DWORD pinSample(float x,float y,int kind,int home,int focus,DWORD paper) {
    const DWORD edge=0x3f1e0a,gold=0xf5c969,light=0xffefad;
    float d=sqrtf(x*x+y*y),ax=fabsf(x),ay=fabsf(y);
    if (focus) {
        float spike=fmaxf(ax,ay)+2.4f*fminf(ax,ay);
        if (d>=1.45f && spike<2.32f) return spike>2.05f?edge:gold;
        if (d>1.3f && d<1.78f) return d<1.4f || d>1.67f?edge:0xffe6a3;
    }
    if (kind==TR_LANDMARK) d=(ax+ay)*1.13f;
    if (kind==TR_FLASH) d=.82f*fmaxf(ax,ay)+.81f*fminf(ax,ay);
    if (home && d>1.04f && d<1.28f) return d>1.17f?edge:light;
    if (d>1.08f) {
        if (d<1.3f && y>.14f && x>-.63f) return attenuate(paper,185);
        return paper;
    }
    if (d>.96f) return edge;
    if (d>.78f) return x+y<-.4f?light:x+y<.6f?gold:0xb9751b;
    if (d>.69f) return 0x682f11;
    if (kind==TR_LANDMARK) return x+y<0?0x403538:0x211c2b;
    if (kind==TR_CLOSED && ay<.115f && ax<.48f) return 0xfff1ce;
    if (home && ax+ay<.41f) return light;
    if ((x+.22f)*(x+.22f)+(y+.33f)*(y+.33f)<.024f) return 0xffffe0;
    DWORD fill=kind==TR_CLOSED?0xef423c:kind==TR_FLASH?0xffad17:home?0x638dff:0x13d589;
    return attenuate(fill,limitar((int)(234-84*d-80*(x+y)),74,256));
}
static void travelPin(DDSURFACEDESC2 *ds,const TravelPoint *pin,int home,int focus) {
    int radius=travel.layout.radius,extent=focus?radius*5/2:radius*3/2;
    for (int y=max(0,pin->y-extent);y<=min(alto-1,pin->y+extent);y++) {
        DWORD *row=(DWORD*)((BYTE*)ds->lpSurface+y*ds->lPitch);
        for (int x=max(0,pin->x-extent);x<=min(ancho-1,pin->x+extent);x++) {
            DWORD red=0,green=0,blue=0;
            for (int j=-1;j<=1;j++) for (int k=-1;k<=1;k++) {
                float u=(x-pin->x+k/3.f)/radius,v=(y-pin->y+j/3.f)/radius;
                DWORD c=pinSample(u,v,pin->kind,home,focus,row[x]);
                red+=(c>>16)&255;green+=(c>>8)&255;blue+=c&255;
            }
            row[x]=((red/9)<<16)|((green/9)<<8)|(blue/9);
        }
    }
}

/* The engine presents 30 frames inside the travel instruction. Only
   blend the blue marker, keeping the selected destination visible. */
static void travelMarker(float u,float v) {
    TravelPoint pin={.u=u,.v=v};
    travelPlace(&travel.layout,&pin);
    int r=travel.layout.radius;
    RECT rect={pin.x-r,pin.y-r,pin.x+r+1,pin.y+r+1};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&hintBuffer,&rect,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int y=0;y<=r*2;y++) {
        DWORD *line=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
        for (int x=0;x<=r*2;x++)
            line[x]=pinSample(1.35f*(x-r)/r,1.35f*(y-r)/r,TR_OPEN,1,0,line[x]);
    }
    unlockOverlay(&hintBuffer,&rect);
}
static void travelButton(HDC dc,RECT rect,int backButton,int enabled,int hot) {
    int u=travel.layout.bar;
    COLORREF tint=enabled?(hot?RGB(117,46,22):backButton?RGB(65,40,44):RGB(18,73,61)):
                            RGB(48,39,39);
    shape(dc,rect,u/50,tint,hot?RGB(255,235,142):enabled?RGB(206,159,85):RGB(103,78,58));
    InflateRect(&rect,-u/100,0);
    if (enabled && dispositivo!=RATON) {
        int pad=dispositivo!=TECLADO,k=u/24;
        int w=pad?k:u*79/1000;
        int y=(rect.top+rect.bottom-k)/2;
        RECT key={rect.left,y,rect.left+w,y+k};
        if (pad) {
            HFONT font=CreateFontW(-u/36,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Arial");
            HGDIOBJ old=SelectObject(dc,font);
            faceKey(dc,key,backButton?2:0,dispositivo);
            SelectObject(dc,old);DeleteObject(font);
        } else {
            shape(dc,key,k/3,RGB(34,24,33),RGB(175,133,69));
            rotulo(dc,key,backButton?"Esc":"Enter",u/42,RGB(255,217,137));
        }
        rect.left+=w+u/140;
    }
    WCHAR text[48];
    localized(text,48,backButton?"Back":"Travel");
    travelText(dc,rect,text,u/35,0,enabled?RGB(255,245,206):RGB(166,149,130),DT_CENTER|DT_SINGLELINE);
}
static void travelStrip(HDC dc,const TravelView *v,int hot) {
    const TravelLayout *r=&travel.layout;
    int u=r->bar,home=v->focus==v->home,kind=v->points[v->focus].kind;
    RECT outer={r->leftEnd,r->topBar,r->rightEnd,r->bottomBar};
    shape(dc,outer,u/28,RGB(57,27,19),RGB(34,13,9));
    InflateRect(&outer,-max(1,u/320),-max(1,u/320));
    shape(dc,outer,u/30,RGB(35,21,26),RGB(225,169,72));
    InflateRect(&outer,-max(2,u/240),-max(2,u/240));
    shape(dc,outer,u/33,RGB(32,21,26),RGB(118,77,41));
    int left=outer.left+u/32,right=travel.go.left-u/44;
    const char *status=home?"You are here":kind==TR_CLOSED?"Unavailable":
        kind==TR_LANDMARK?"Point of interest":"Telephone box";
    WCHAR tag[64];localized(tag,64,status);
    travelText(dc,(RECT){left,outer.top+u/190,right,outer.top+u/30},tag,u/43,0,
               RGB(238,188,109),DT_LEFT|DT_SINGLELINE);
    travelText(dc,(RECT){left,outer.top+u/30,right,outer.bottom-u/250},
               v->caption,u/28,1,RGB(255,244,211),DT_LEFT|DT_WORDBREAK);
    travelButton(dc,travel.go,0,!v->moving && !home && travelAllowed(kind),hot==1);
    travelButton(dc,travel.cancel,1,!v->moving && travelAllowed(v->points[v->home].kind),hot==2);
}
static int travelPaint(const TravelView *v,int hot) {
    if (FAILED(ss.Blt(travel.page,NULL,travel.base,NULL,DDBLT_WAIT,NULL))) return 0;
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (FAILED(IDirectDrawSurface4_Lock(travel.page,NULL,&ds,DDLOCK_WAIT,NULL))) return 0;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) {
        for (int i=0;i<v->count;i++) if (i!=v->focus && v->points[i].kind!=TR_HIDDEN)
            travelPin(&ds,&v->points[i],v->home==i,0);
        travelPin(&ds,&v->points[v->focus],v->home==v->focus,1);
    }
    IDirectDrawSurface4_Unlock(travel.page,NULL);
    HDC dc;
    if (ds.ddpfPixelFormat.dwRGBBitCount!=32 || FAILED(IDirectDrawSurface4_GetDC(travel.page,&dc))) return 0;
    SetBkMode(dc,TRANSPARENT);
    travelStrip(dc,v,hot);
    IDirectDrawSurface4_ReleaseDC(travel.page,dc);
    travel.displayed=*v;
    travel.device=dispositivo;travel.hot=hot;
    return 1;
}
