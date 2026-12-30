/* 058, 070. Match the installed chapter bitmap. The engine can also show
   the book, the publisher screen or an ordinary load with this chapter
   flag still set. Sample outside the area occupied by the loading vial. */
static int chapterVisible(int number) {
    enum { COLS=6,ROWS=5 };
    static int cached,chapter;
    static DWORD sample[ROWS][COLS];
    if (cached!=baseX || chapter!=number) {
        WCHAR file[24];
        lstrcpyW(file,baseX==1024?L"Data\\Chapter1big.bmp":
                      baseX==800?L"Data\\Chapter1mid.bmp":L"Data\\Chapter1.bmp");
        file[12]=(WCHAR)(L'0'+number);
        Picture original=loadPicture(file,baseX,baseY);
        if (!original.pixels) return 0;
        for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++)
            sample[j][i]=original.pixels[(baseY*(2*j+1)/(ROWS*2))*baseX+baseX*(2*i+1)/(COLS*2)];
        free(original.pixels);
        cached=baseX;
        chapter=number;
    }
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (FAILED(IDirectDrawSurface4_Lock(back,NULL,&ds,DDLOCK_WAIT,NULL))) return 0;
    int hits=0,w=nativeWidth();
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) {
        for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
            int x=(ancho-w)/2+w*(2*i+1)/(COLS*2),y=alto*(2*j+1)/(ROWS*2);
            const BYTE *p=(BYTE*)ds.lpSurface+y*ds.lPitch+4*x;
            const BYTE *q=(const BYTE*)&sample[j][i];
            if (abs(p[0]-q[0])+abs(p[1]-q[1])+abs(p[2]-q[2])<75) hits++;
        }
    }
    IDirectDrawSurface4_Unlock(back,NULL);
    return hits>=21;
}

static int prepareChapter(int number) {
    if (splash && chapterCard==number) return 1;
    if (splash) {IDirectDrawSurface4_Release(splash);splash=NULL;}
    chapterCard=0;
    Picture art=loadPicture(number==1 ? L"Chapter1HD.png":L"ChapterSpread.png",2608,1086);
    if (!art.pixels) return 0;
    if (number!=1) {
        /* Pre-typeset layer, with premultiplied alpha. Registration matches
           the translation in pack-chapter.c, relative to the 4:3 page. */
        WCHAR file[]=L"Chapter2HD.png";
        file[7]=(WCHAR)(L'0'+number);
        Picture ink=loadPicture(file,1024,1024);
        if (!ink.pixels) {free(art.pixels);return 0;}
        for (int y=0;y<ink.h;y++) {
            DWORD *dst=art.pixels+(56+y)*art.w+580+400;
            DWORD *src=ink.pixels+y*ink.w;
            /* WIC provides opacity. over() takes the inverse. */
            for (int x=0;x<ink.w;x++)
                if (src[x]>>24) dst[x]=over(src[x]^0xff000000u,dst[x]);
        }
        free(ink.pixels);
    }
    splash=lienzo(ancho,alto);
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (splash && SUCCEEDED(IDirectDrawSurface4_Lock(splash,NULL,&ds,DDLOCK_WAIT,NULL))) {
        /* Preserve the centre at precisely 4:3. Reveal the side paintings
           up to 2.40:1. Even wider monitors stretch only the two margins. */
        int w=nativeWidth(),l=(ancho-w)/2,r=ancho-w-l;
        float step=1448.f/w,side=min(step,580.f/max(max(l,r),1));
        if (ds.ddpfPixelFormat.dwRGBBitCount==32 &&
            scaleArt(&ds,art,0,l,580-side*l,side) &&
            scaleArt(&ds,art,l,w,580,step) &&
            scaleArt(&ds,art,l+w,r,2028,side)) chapterCard=number;
        IDirectDrawSurface4_Unlock(splash,NULL);
    }
    free(art.pixels);
    if (!chapterCard && splash) {IDirectDrawSurface4_Release(splash);splash=NULL;}
    return chapterCard;
}

/* Keep the script's original progress. Position the liquid in the new
   glass, with a curved surface and the reflections of the painted tube. */
static void fillGlass(int percent) {
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (FAILED(IDirectDrawSurface4_Lock(back,NULL,&ds,DDLOCK_WAIT,NULL))) return;
    int w=nativeWidth(),left=(ancho-w)/2;
    float level=899.f-2.57f*percent;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32)
    for (int y=(int)((level-16)*alto/1086);y<919*alto/1086;y++) {
        DWORD *line=(DWORD*)((BYTE*)ds.lpSurface+ds.lPitch*y)+left;
        float v=(y+.5f)*1086/alto,cx=134+.055f*(v-620);
        for (int x=74*w/1448;x<210*w/1448;x++) {
            float u=((x+.5f)*1448/w-cx)/53.f;
            float edge=1-u*u;
            if (edge<=0) continue;
            float arc=sqrtf(edge),surface=v-level,base=862+52*arc;
            float mask=fminf(53*(1-fabsf(u)),fminf(base-v,surface+14*arc));
            if (mask<=0) continue;
            float shine=.25f+.75f*edge;
            float rim=1-fminf(fabsf(surface-13*arc)*.47f,1);
            float top=surface<13*arc?1:0;
            float light=shine*(.98f-.50f*(v-640)/280);
            int red=(int)(63+126*light+43*top+20*rim);
            int green=(int)(6+26*light+43*top+42*rim);
            int blue=(int)(3+13*light+5*top+16*rim);
            int a=limitar((int)(220*mask),0,220);
            if (u>-.68f && u<-.54f) a-=a/3;
            line[x]=over(tint((red<<16)|(green<<8)|blue,a),line[x]);
        }
    }
    IDirectDrawSurface4_Unlock(back,NULL);
}
