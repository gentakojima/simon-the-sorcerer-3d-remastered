/* Mod 029. Identify the original title splash by its palette. Chapter
   images, playable loading rooms and the closing logo use the same Blt,
   so the zone number or a timer alone would be ambiguous. */
static int loadingArt,minimumLoad,silentLoad,wideSplash,chapterOne,chapterCards,publisherEmblem;
/* Mod 034. Start timing only after DirectDraw actually presents the
   first frame. The renderer copies a loading bitmap to both buffers,
   then updates the progress bar in place. Never restart on the second
   copy or on a progress change. The book has a separate engine flag. */
enum { MINIMUM_LOAD_MS=500 };
static struct { int visible; DWORD start; } loadClock;
static int loadingFrame(void) {
    if (!juego || !back || paintedDesk || CAMPO(BYTE,0x6c8)) return 0;
    /* LoadProgress can present the same bitmap with only the glass
       updated. The zone's script is running and still owns the bar. */
    return libro || (loadClock.visible && *(BYTE*)0x66ca38 && CAMPO(BYTE*,0x2ad4));
}
static void beforeFrame(int loading) {
    if (!loadClock.visible || loading) return;
    DWORD elapsed;
    DWORD duration=minimumLoad?MINIMUM_LOAD_MS:silentLoad?300:0;
    while ((elapsed=GetTickCount()-loadClock.start)<duration)
        Sleep(duration-elapsed);
    loadClock.visible=0;
}
static void afterFrame(int loading,HRESULT hr) {
    if (loading && !loadClock.visible && SUCCEEDED(hr)) {
        loadClock.start=GetTickCount();
        loadClock.visible=1;
    }
}
static Surf *splash;
static int chapterCard,finishChapter;
static int titleVisible(void) {
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (FAILED(IDirectDrawSurface4_Lock(back,NULL,&ds,DDLOCK_WAIT,NULL))) return 0;
    int hits=0;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) {
        const int probes[][5]={{579,90,240,14,9},{475,97,244,249,185},
            {66,275,94,38,155},{936,460,83,104,12},{742,98,244,209,34}};
        int w=nativeWidth();
        for (int i=0;i<5;i++) {
            const int *test=probes[i];
            int x=(ancho-w)/2+w*test[0]/1024,y=alto*test[1]/768;
            const BYTE *p=(BYTE*)ds.lpSurface+y*ds.lPitch+4*x;
            if (abs(p[2]-test[2])+abs(p[1]-test[3])+abs(p[0]-test[4])<90) hits++;
        }
    }
    IDirectDrawSurface4_Unlock(back,NULL);
    return hits>=4;
}
typedef struct {int src[4],weight[4];} Cubic;
static Cubic cubicSample(float at,int end) {
    int pos=(int)floorf(at);
    float t=at-pos,s=t*t;
    Cubic c;
    for (int i=0;i<4;i++) c.src[i]=limitar(pos+i-1,0,end-1);
    c.weight[0]=(int)(512*(-t+2*s-s*t));
    c.weight[2]=(int)(512*(t+4*s-3*s*t));
    c.weight[3]=(int)(512*(s*t-s));
    c.weight[1]=1024-c.weight[0]-c.weight[2]-c.weight[3];
    return c;
}
/* Separable Catmull-Rom. Resample from the clean 1024 x 768 source at
   every resolution, so 720p is never enlarged from the 800 x 600 image. */
static int scaleArtRows(DDSURFACEDESC2 *ds,Picture p,int x0,int y0,int width,int height,
                        float start,float step,int paperMask) {
    if (width<1) return 1;
    Cubic *map=malloc(width*sizeof(*map));
    short *rows=malloc(width*3*4*sizeof(short));
    if (!map || !rows) {free(map);free(rows);return 0;}
    for (int x=0;x<width;x++) map[x]=cubicSample(start+(x+.5f)*step-.5f,p.w);
    int which[4]={-1,-1,-1,-1};
    for (int y=0;y<height;y++) {
        Cubic v=cubicSample((y+.5f)*p.h/height-.5f,p.h);
        short *lines[4];
        for (int j=0;j<4;j++) {
            int k=v.src[j]&3;
            lines[j]=rows+3*width*k;
            if (which[k]==v.src[j]) continue;
            which[k]=v.src[j];
            const BYTE *src=(const BYTE*)(p.pixels+p.w*v.src[j]);
            for (int x=0;x<width;x++) for (int b=0;b<3;b++) {
                int value=0;
                for (int i=0;i<4;i++)
                    value+=src[4*map[x].src[i]+b]*map[x].weight[i];
                lines[j][x*3+b]=(short)((value+32)>>6);
            }
        }
        BYTE *out=(BYTE*)ds->lpSurface+(y+y0)*ds->lPitch+4*x0;
        for (int x=0;x<width;x++) {
            DWORD under=paperMask?*(DWORD*)out:0;
            for (int b=0;b<3;b++) {
                int value=0;
                for (int j=0;j<4;j++) value+=v.weight[j]*lines[j][3*x+b];
                *out++=(BYTE)limitar((value+8192)>>14,0,255);
            }
            *out++=0;
            if (paperMask && (x<width/9 || x>=width-width/9 || y<height/9 || y>=height-height/9)) {
                /* The painted maps have a black matte outside the torn
                   edge. Restore the tabletop under that edge only. */
                int amount=max(out[-2],max(out[-3],out[-4]));
                if (amount<46) {
                    unsigned k=limitar((amount-8)*256/38,0,256);
                    DWORD *pixel=(DWORD*)(out-4);
                    *pixel=attenuate(*pixel,k)+attenuate(under,256-k);
                }
            }
        }
    }
    free(map);free(rows);
    return 1;
}
static int scaleArt(DDSURFACEDESC2 *ds,Picture p,int x0,int width,float start,float step) {
    return scaleArtRows(ds,p,x0,0,width,alto,start,step,0);
}
/* 045. The illustrated panorama extends the 4:3 title. Only the pixels
   outside that rectangle are drawn here. Match the temple's horizon at
   both joins and reveal more of the landscape on wider screens. */
static int titleSides(DDSURFACEDESC2 *ds,Picture p,int left,int right) {
    const int a=480,b=1454;
    p.h=736;
    float step=min((float)p.h/alto,min((float)a/left,(float)(p.w-b)/right));
    if (!scaleArt(ds,p,0,left,a-left*step,step) ||
        !scaleArt(ds,p,ancho-right,right,b,step)) return 0;
    /* Smooth the colour transition only on the extensions. */
    int blend=min(min(left,right),max(2,alto/42));
    for (int y=0;y<alto;y++) {
        DWORD *line=(DWORD*)((BYTE*)ds->lpSurface+ds->lPitch*y);
        for (int x=0;x<blend;x++) {
            int d=(blend-x)*240/blend;
            int l=left-1-x,r=ancho-right+x;
            line[l]=over(tint(line[left],d),line[l]);
            line[r]=over(tint(line[ancho-right-1],d),line[r]);
        }
    }
    return 1;
}
/* 059. Only cover the original publisher mark. The replacement sky
   fades into the supplied bitmap before reaching the pyramid or logo. */
static void placeEmblem(DDSURFACEDESC2 *ds,int x0,int w) {
    Picture sky=loadPicture(L"EmblemSky.png",1307,1203);
    Picture source=loadPicture(L"EmblemHD.png",1536,1024),emblem={0};
    if (!sky.pixels || !source.pixels ||
        !makeLetter(&emblem,&source,(RECT){0,0,1536,1024},alto*130/768)) goto finish;
    for (int y=228*alto/768;y<438*alto/768;y++) {
        DWORD *line=(DWORD*)((BYTE*)ds->lpSurface+y*ds->lPitch)+x0;
        float v=(y+.5f)*768/alto-228;
        int sy=limitar((int)(v*sky.h/210),0,sky.h-1);
        for (int x=40*w/1024;x<268*w/1024;x++) {
            float u=(x+.5f)*1024/w-40;
            float a=(u-114)/113,b=(v-86)/83;
            int alpha=limitar((int)((1-a*a-b*b)*880),0,256);
            int sx=limitar((int)(u*sky.w/228),0,sky.w-1);
            if (alpha) line[x]=over(tint(sky.pixels[sy*sky.w+sx]&0xffffff,alpha),line[x]);
        }
    }
    /* Centre on REMASTERED and give the publisher a 24 px gap at 768p. */
    int left=x0+w*165/1024-emblem.w/2,top=alto*269/768;
    for (int y=0;y<emblem.h;y++) {
        DWORD *line=(DWORD*)((BYTE*)ds->lpSurface+(y+top)*ds->lPitch)+left;
        for (int x=0;x<emblem.w;x++) {
            DWORD p=emblem.pixels[y*emblem.w+x];
            if (p>>24) line[x]=(p&0xffffff)+(attenuate(line[x],256-(p>>24))&0xffffff);
        }
    }
finish:
    free(emblem.pixels);free(source.pixels);free(sky.pixels);
}
static int prepareLoading(void) {
    if (splash) return 1;
    int w=nativeWidth(),x0=(ancho-w)/2,right=ancho-x0-w,ok=0;
    Picture clean=loadPicture(L"Data\\loading screenbig.bmp",1024,768);
    Picture sky={0};
    if (x0 && wideSplash) sky=loadPicture(L"LoadingWide.png",1942,809);
    if (x0 && !sky.pixels) sky=loadPicture(L"SkyHD.png",1914,822);
    Picture art=loadPicture(L"RemasteredHD.png",2172,724),mark={0};
    if (!clean.pixels || !art.pixels || (x0 && !sky.pixels)) goto finish;
    /* The Spanish depot puts the translator credit in ten rows of sky.
       Restore that strip in the display buffer from the adjacent sky.
       The original translation is acknowledged on the credits card. */
    if (langIndex==4) {
        for (int x=802;x<=1002;x++) {
            DWORD a=clean.pixels[15*1024+x],b=clean.pixels[26*1024+x];
            for (int y=16;y<26;y++) {
                int opacity=(y-15)*256/11;
                clean.pixels[y*1024+x]=0xff000000|((attenuate(a,256-opacity)+attenuate(b,opacity))&0xffffff);
            }
        }
    }
    if (!makeLetter(&mark,&art,(RECT){54,242,2125,476},alto*31/768)) goto finish;
    splash=lienzo(ancho,alto);
    if (!splash) goto finish;
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (FAILED(IDirectDrawSurface4_Lock(splash,NULL,&ds,DDLOCK_WAIT,NULL))) goto finish;
    ok=ds.ddpfPixelFormat.dwRGBBitCount==32 && scaleArt(&ds,clean,x0,w,0,(float)clean.w/w);
    if (ok && x0 && sky.w==1942) {
        ok=titleSides(&ds,sky,x0,right);
    } else if (ok && x0) {
        float step=min((float)sky.h/alto,(float)sky.w/ancho);
        ok=scaleArt(&ds,sky,0,x0,0,step) && scaleArt(&ds,sky,x0+w,right,sky.w-step*right,step);
        int d=max(1,alto/690);
        if (x0>=4*d) for (int y=0;y<alto;y++) {
            DWORD *line=(DWORD*)((BYTE*)ds.lpSurface+ds.lPitch*y);
            for (int k=0;k<4*d;k++) {
                const DWORD gold[]={0x301830,0xd7ae67,0x965827,0x24112a};
                line[x0-1-k]=line[x0+w+k]=gold[k/d];
            }
        }
    }
    if (ok && publisherEmblem) placeEmblem(&ds,x0,w);
    if (ok) {
        int left=x0+w*165/1024-mark.w/2,top=alto*224/768;
        for (int y=0;y<mark.h;y++) {
            DWORD *dst=(DWORD*)((BYTE*)ds.lpSurface+(top+y)*ds.lPitch)+left;
            for (int x=0;x<mark.w;x++) {
                DWORD pix=mark.pixels[y*mark.w+x],opacity=pix>>24;
                if (opacity) dst[x]=(pix&0xffffff)+(attenuate(dst[x],256-opacity)&0xffffff);
            }
        }
    }
    IDirectDrawSurface4_Unlock(splash,NULL);
finish:
    if (!ok && splash) {IDirectDrawSurface4_Release(splash);splash=NULL;}
    free(clean.pixels);free(sky.pixels);free(art.pixels);free(mark.pixels);
    return ok;
}
#include "chapter_one.h"
static void drawLoading(void) {
    finishChapter=0;
    if (!loadingArt && !chapterOne && !chapterCards) return;
    /* Check both the script flag and the stock bitmap. The same renderer
       presents the book, the publisher screen and ordinary loading frames. */
    int loading=loadingFrame();
    int number=loading?FLAG(198):0;
    if (number==1 ? !chapterOne : (!chapterCards || number<2 || number>6)) number=0;
    int progress=number?limitar(*(int*)0x690470,0,100):0;
    if (chapterOne || chapterCards) *(int*)0x690470=0;
    if (splash && ((!loading || chapterCard!=number) || (!libro && !chapterCard))) {
        IDirectDrawSurface4_Release(splash);splash=NULL;chapterCard=0;
    }
    if (number && ((libro && chapterVisible(number)) || (splash && !libro))) {
        if (prepareChapter(number)) {
            ss.Blt(back,NULL,splash,NULL,DDBLT_WAIT,NULL);
            if (progress) fillGlass(progress);
            finishChapter=progress==100;
        }
    } else if (loadingArt && loading && libro && titleVisible()) {
        if (chapterCard && splash) {IDirectDrawSurface4_Release(splash);splash=NULL;}
        chapterCard=0;
        if (prepareLoading()) ss.Blt(back,NULL,splash,NULL,DDBLT_WAIT,NULL);
    }
}
