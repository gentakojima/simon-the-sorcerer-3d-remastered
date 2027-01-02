/* 113. Reuse the journal's icons and the actual hand frame, including
   the original layout when the widescreen HUD is switched off. */
#include "pickup_flight.h"
static int pickupFlight;
static OverlayBuffer pickupBuffer;

static void pickupOrigin(Pickup *item) {
    item->x=.5f*ancho;item->y=.55f*alto;
    BYTE *simon=CAMPO(BYTE*,0x59c);
    if (!simon || firstPersonInput()) return;
    NavPoint chest;
    memcpy(&chest,simon+0x30,sizeof chest);
    chest.z+=105;
    FairyProjection p;
    if (!fairyProjection(chest,&p)) return;
    item->x=navClamp(p.x,.12f*ancho,.78f*ancho);
    item->y=navClamp(p.y,.37f*alto,.78f*alto);
}

/* Shaded enamel and a narrow bevel match the inventory badges. The two
   small four-point glints travel with the item and catch the hand frame
   again on arrival. Render in one fixed-size tile per moving icon. */
static float pickupGlint(float x,float y,float size) {
    float u=fabsf(x),v=fabsf(y);
    return navClamp((size-navMax(u,v)-4*navMin(u,v))*.8f,0,1);
}
static void pickupTile(PickupFrame f,const ItemIcon *icon,float side,float width,float height,
                       float tx,float ty) {
    float speed=sqrtf(tx*tx+ty*ty),wake=navMin(1,speed/side)*f.alpha;
    if (speed>0) {tx/=speed;ty/=speed;}
    int half=(int)ceilf(side);
    if (half<8 || 2*half>ancho || 2*half>alto) return;
    int left=limitar((int)lroundf(f.x)-half,0,ancho-2*half);
    int top=limitar((int)lroundf(f.y)-half,0,alto-2*half);
    RECT rect={left,top,left+2*half,top+2*half};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&pickupBuffer,&rect,&ds)) return;
    float r=f.radius;
    int scale=icon?max(icon->w,icon->h):1;
    int w=icon?(int)(1.66f*r*icon->w/scale):0,h=icon?(int)(1.66f*r*icon->h/scale):0;
    int cx=(int)lroundf(f.x)-left,cy=(int)lroundf(f.y)-top;
    float dx=icon?.72f*r:width*.46f,dy=icon?.67f*r:height*.46f;
    float glint=icon?.22f*r*f.alpha:.20f*side*f.shine;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int j=0;j<2*half;j++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+j*ds.lPitch);
        for (int i=0;i<2*half;i++) {
            int x=i-cx,y=j-cy;
            DWORD base=row[i],color=base;
            if (icon) {
                float d=sqrtf((float)(x*x+y*y));
                if (d>r*1.29f) {
                    if (wake>0 && d<side && x*tx+y*ty>0) {
                        float along=(d-r*1.29f)/(side-r*1.29f),across=x*ty-y*tx;
                        float a=pickupGlint((along-.23f)*side,across+.13f*side,.11f*side);
                        float b=pickupGlint((along-.51f)*side,across-.06f*side,.075f*side);
                        float c=pickupGlint((along-.78f)*side,across+.025f*side,.045f*side);
                        row[i]=meterMix(base,0xffdb77,(a+.8f*b+.62f*c)*wake);
                    }
                    continue;
                }
                float glow=navClamp((r*1.29f-d)/(.30f*r),0,1);
                color=meterMix(base,0xffac37,.37f*glow*glow);
                color=meterMix(color,0x331909,r-d+.5f);
                color=meterMix(color,y<0?0xffdc86:0xcf893b,r*.968f-d+.5f);
                color=meterMix(color,0x462532,r*.908f-d+.5f);
                color=meterMix(color,0x211c35,r*.857f-d+.5f);
                int u=x+w/2,v=y+h/2;
                if (u>=0 && u<w && v>=0 && v<h) {
                    DWORD p=iconSample(icon,u,v,w,h);
                    color=(p&0xffffff)+attenuate(color,256-(p>>24));
                }
                color=meterMix(base,color,f.alpha);
            } else {
                float d=navMax(abs(x)-width*.5f,abs(y)-height*.5f);
                float glow=navClamp(1-fabsf(d)/(.18f*side),0,1);
                color=meterMix(base,0xffbc41,f.shine*glow*glow*.84f);
            }
            float sparkle=pickupGlint(x-dx,y+dy,glint)+pickupGlint(x+dx,y-dy,glint*.7f);
            row[i]=meterMix(color,0xfff8d3,sparkle);
        }
    }
    unlockOverlay(&pickupBuffer,&rect);
}

static void drawPickups(int loading) {
    static Pickups state;
    static int zone;
    static DWORD last;
    DWORD now=GetTickCount(),elapsed=last?now-last:0;
    last=0;
    if (loading || !gameBook() || pendingLoad || zone!=FLAG(512)) {
        zone=FLAG(512);
        resetPickups(&state);
        return;
    }
    /* A combination gets its own feedback inside the book. Relearn the
       inventory on return. Other changes during dialogue or a cutscene
       will be picked up when the HUD is visible again. */
    if (libro || CAMPO(BYTE,0x6c8) || inventoryPair.pending) {state.ready=0;return;}
    if (!mundo || !playableScene() || panel || choosing || travelActive || speechVisible ||
        skip.fast || skipFrame==KEEP_SKIP_FRAME || !(CAMPO(float,0x2b0c)>.8f) ||
        GetForegroundWindow()!=*(HWND*)0x68f1c8) return;
    float *v=hudVertices(HUD_HAND);
    if (!v || !(v[0]>=0 && v[0]<v[3] && v[3]<=1 && v[1]>=0 && v[1]<v[7] && v[7]<=1)) return;
    last=now;
    advancePickups(&state,min(elapsed,100u));
    const char *ids[JB_LIMIT];
    int count=0;
    for (BYTE **entry=(BYTE**)(juego+0x26ac);entry && *entry && count<JB_LIMIT;entry=(BYTE**)entry[1])
        ids[count++]=*(const char**)(*entry+4);
    observePickups(&state,ids,count);
    if (!state.count) return;
    float x=(v[0]+v[3])*.5f*ancho,y=(1-(v[1]+v[7])*.5f)*alto;
    float width=(v[3]-v[0])*ancho,height=(v[7]-v[1])*alto,side=navMin(width,height);
    for (int i=0;i<state.count && state.queue[i].age>=0;i++) {
        Pickup *item=state.queue+i;
        const ItemIcon *icon=lookupIcon(item->name,0);
        if (!icon) continue;
        if (!item->x) pickupOrigin(item);
        PickupFrame f=pickupFrame(*item,x,y,side);
        if (f.alpha>0 && f.radius>=1) {
            Pickup earlier=*item;
            earlier.age-=95;
            PickupFrame trail=pickupFrame(earlier,x,y,side);
            pickupTile(f,icon,side,width,height,trail.x-f.x,trail.y-f.y);
        }
        if (f.shine>0) {
            f.x=x;f.y=y;
            pickupTile(f,NULL,side,width,height,0,0);
        }
    }
}
