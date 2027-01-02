/* 081. Sample the same painted brass, rivets, eye and hand as the HUD.
   Keep the small pieces at display size. The full sheets are only needed
   the first time a menu opens at this resolution. */
typedef struct {
    int row;
    Picture leather,rail,cap,eye,hand;
} ActionArt;

static const ActionArt *actionArt(int row,int pad) {
    static ActionArt a;
    if (a.row==row) return &a;
    free(a.leather.pixels);free(a.rail.pixels);free(a.cap.pixels);
    free(a.eye.pixels);free(a.hand.pixels);
    a=(ActionArt){.row=row};
    Picture sheet=loadPicture(L"ActionInlay.png",2172,724);
    if (sheet.pixels) {
        makeLetter(&a.leather,&sheet,(RECT){0,0,2172,724},2*row);
        free(sheet.pixels);
    }
    sheet=loadPicture(L"ActionHud.png",1774,887);
    if (sheet.pixels) {
        makeLetter(&a.rail,&sheet,(RECT){58,538,535,566},pad);
        makeLetter(&a.cap,&sheet,(RECT){20,45,57,82},pad*3/2);
        makeLetter(&a.eye,&sheet,(RECT){826,77,948,142},row*37/100);
        makeLetter(&a.hand,&sheet,(RECT){1413,77,1579,150},row*32/100);
        free(sheet.pixels);
    }
    return &a;
}

static void actionFrame(const ActionArt *a,DWORD *dst,int w,int h,int p) {
    const Picture *rail=&a->rail,*cap=&a->cap;
    /* Repeat the bottom rail along every edge, with the light coming
       from above and the left. Keep the corner rivets square. */
    for (int j=0;j<p;j++) for (int i=0;i<max(w,h);i++) {
        DWORD c=rail->pixels ? rail->pixels[j*rail->w+i%rail->w]&0xffffff :
                              j==p/3 ? 0xf1be61 : 0x61360d;
        if (i<w) dst[j*w+i]=dst[(h-p+j)*w+i]=c;
        if (i<h) dst[i*w+j]=dst[i*w+w-p+j]=c;
    }
    if (!cap->pixels) return;
    for (int y=0;y<cap->h;y++) for (int x=0;x<cap->w;x++) {
        DWORD src=cap->pixels[y*cap->w+x]^0xff000000u;
        for (int i=0;i<4;i++) {
            int k=(y+(i&2?h-cap->h:0))*w+x+(i&1?w-cap->w:0);
            dst[k]=over(src,dst[k]);
        }
    }
}

static void actionLeather(const ActionArt *a,DWORD *dst,int w,int p,int active) {
    const Picture *sheet=&a->leather;
    int u=a->row,field=w-2*p-u;
    /* Stretch the unobtrusive leather only. The leaf and jewel at the
       right keep the same proportions even in the longer fairy prompt. */
    for (int y=0;y<u;y++) for (int x=0;x<field+u;x++) {
        DWORD rgb=active?0x741d12:0x29170e;
        if (sheet->pixels) {
            int sx=x<field?x*(sheet->w-u)/field:sheet->w-u+x-field;
            rgb=sheet->pixels[(active*u+y)*sheet->w+sx]&0xffffff;
            if (!active && x>=field)
                rgb=attenuate(rgb,256-min(98,(x-field)*700/u));
        }
        if (y==0) rgb=active?0xd89a43:0x774717;
        if (y==u-1) rgb=0x130905;
        dst[y*w+p+x]=rgb;
    }
}

/* A face can occupy barely 30 pixels at 720p. Average the colours and
   coverage together so single hairs don't turn into black specks. */
static DWORD actionMiniature(const ItemIcon *icon,int x,int y,int side) {
    if (icon->w<=side*2) return iconSample(icon,x,y,side,side);
    return sampleArt(icon->pixels,icon->stride,icon->w,icon->h,x,y,side,side);
}

static void actionCameo(const ActionArt *a,DWORD *dst,int w,int id,int cx,int cy,int active) {
    /* The fairy is the actual world portrait. lookupIcon also handles the
       original game icons when HD art is off and the localized item sheet. */
    const ItemIcon *icon=NULL;
    if (id==ACT_FAIRY) icon=lookupIcon("fairy",0);
    if (id==ACT_USE) {
        BYTE *held=CAMPO(BYTE*,0x28c8);
        if (held) icon=lookupIcon(*(char**)(held+4),0);
    }
    const Picture *sign=id==ACT_INTERACT ? &a->hand :
        id==ACT_LOOK || id==ACT_EXAMINE ? &a->eye : NULL;
    int r=a->row*44/100,diam=2*r-1;
    for (int y=-r;y<=r;y++) for (int x=-r;x<=r;x++) {
        float d=r-sqrtf((float)(x*x+y*y));
        if (d<0) continue;
        DWORD *pixel=&dst[(cy+y)*w+cx+x];
        float ring=d*17/r;
        int shine=limitar(135-(x+y)*85/r,0,256);
        DWORD gold=over(tint(active?0xffef99:0xffda73,shine),0x743c10);
        DWORD c=ring<.7f?0x140905:ring<2.f?gold:ring<3.f?0x532c0b:0x271308;
        if (icon && d>=1) {
            DWORD src=actionMiniature(icon,x+r-1,y+r-1,diam);
            c=over(src^0xff000000u,c);
        } else if (sign && sign->pixels && ring>=2.f) {
            int sx=x+sign->w/2,sy=y+sign->h/2;
            if ((unsigned)sx<(unsigned)sign->w && (unsigned)sy<(unsigned)sign->h)
                c=sign->pixels[sy*sign->w+sx]&0xffffff;
        } else if (id==ACT_CROUCH && abs(x)<=r/2) {
            int v=(CAMPO(BYTE,0x2fc)?-y:y)+abs(x)*3/4;
            if (abs(v-r/2)<=r/10 || abs(v)<=r/10) c=0xffdb82;
        }
        *pixel=d<1.f?over(tint(c,(int)(d*256)),*pixel):c;
    }
}
