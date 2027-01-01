/* 102. Project the fairy relative to the rendered camera, with the same
   zoom and frustum as screenRay. We never attach nodes to the save game. */
#include "guide_actor.h"
static OverlayBuffer fairyBuffer;
typedef struct { float x,y,scale; } FairyProjection;
static int fairyProjection(NavPoint position,FairyProjection *out) {
    BYTE *cam=CAMPO(BYTE*,0x294);
    if (!cam || !navFinite(position)) return 0;
    float basis[12];
    const float *c=viewBasis(juego,cam,basis),*fr=(float*)(cam+0x160);
    NavPoint d=minusPoint(position,(NavPoint){c[0],c[1],c[2]});
    float depth=d.x*c[3]+d.y*c[4]+d.z*c[5];
    if (!(depth>1 && fr[1]>fr[0] && fr[2]>fr[3])) return 0;
    float inv=1.f/(depth*pickScale(*(float*)(cam+0xc0)));
    float u=(d.x*c[9]+d.y*c[10]+d.z*c[11])*inv;
    float v=(d.x*c[6]+d.y*c[7]+d.z*c[8])*inv;
    float x=(u-fr[0])/(fr[1]-fr[0]),y=(fr[2]-v)/(fr[2]-fr[3]);
    if (!(x>-.25f && x<1.25f && y>-.25f && y<1.25f)) return 0;
    *out=(FairyProjection){ancho*x,alto*y,alto*inv/(fr[2]-fr[3])};
    return 1;
}

/* The model faces local -Y. Turn to follow the route or to talk to Simon.
   Use the rendered eye position to retain a readable three-quarter view. */
static FairyPose fairyView(NavPoint position,NavPoint simon,int leading) {
    static DWORD last;
    static float yaw;
    BYTE *cam=CAMPO(BYTE*,0x294);
    float basis[12];
    const float *c=viewBasis(juego,cam,basis);
    NavPoint toSimon=flatUnit(minusPoint(simon,position));
    NavPoint eye=flatUnit(minusPoint((NavPoint){c[0],c[1],c[2]},position));
    NavPoint toward=leading?minusPoint((NavPoint){0},toSimon):offsetPoint(toSimon,eye,.82f);
    if (dotPoint(toward,toward)<.01f) toward=eye;
    float target=atan2f(toward.y,toward.x);
    DWORD tick=ahora-last;
    last=ahora;
    float turn=remainderf(target-yaw,6.283185307f);
    yaw=tick>200?target:yaw+navClamp(turn,-.012f*tick,.012f*tick);
    float x=cosf(yaw),y=sinf(yaw);
    FairyPose view={0};
    for (int i=0;i<3;i++) {
        const float *axis=c+(i==0?9:i==1?6:3);
        view.m[3*i]=-axis[0]*y+axis[1]*x;
        view.m[3*i+1]=-axis[0]*x-axis[1]*y;
        view.m[3*i+2]=axis[2];
    }
    return view;
}

static DWORD fairySample(const uint32_t *pixels,int x,int y,int side) {
    int u=(2*x+1)*(128*FAIRY_SIZE)/side-128,v=(2*y+1)*(128*FAIRY_SIZE)/side-128;
    if (u<0 || v<0 || u>=(FAIRY_SIZE-1)*256 || v>=(FAIRY_SIZE-1)*256) return 0;
    const uint32_t *p=pixels+(v>>8)*FAIRY_SIZE+(u>>8);
    return iconMix(iconMix(p[0],p[1],u&255),iconMix(p[FAIRY_SIZE],p[FAIRY_SIZE+1],u&255),v&255);
}

/* Short-lived motes stay in world space while the camera turns. */
static void fairyGlitter(const DDSURFACEDESC2 *ds,RECT rect,NavPoint center,float scale,float opacity) {
    static struct { NavPoint p; DWORD born; } dust[16];
    static unsigned head;
    static DWORD last;
    if (ahora-last>250) memset(dust,0,sizeof dust);
    if (ahora-last>=33) {
        float a=6.2831853f*head/16;
        unsigned i=head*7%16;
        dust[i].p=offsetPoint(center,(NavPoint){25*cosf(a*7),25*sinf(a*7),14*sinf(a*5)-12},1);
        dust[i].born=last=ahora;
        head=(head+1)%16;
    }
    int w=rect.right-rect.left,h=rect.bottom-rect.top;
    for (int i=0;i<16;i++) {
        float age=(ahora-dust[i].born)/520.f;
        if (!dust[i].born || age>=1) continue;
        NavPoint p=dust[i].p;
        p.z-=24*age*age;
        FairyProjection q;
        if (!fairyProjection(p,&q)) continue;
        int x=(int)q.x-rect.left,y=(int)q.y-rect.top;
        float twinkle=sinf(3.14159265f*age);
        int r=limitar((int)(scale*(1+3*twinkle)),2,alto/42);
        if (x<r || y<r || x+r>=w || y+r>=h) continue;
        for (int b=-r;b<=r;b++) {
            DWORD *row=(DWORD*)((BYTE*)ds->lpSurface+(y+b)*ds->lPitch);
            for (int a=-r;a<=r;a++) {
                int d=abs(a)+abs(b)+2*min(abs(a),abs(b));
                if (d>=r) continue;
                unsigned k=(unsigned)(250*opacity*twinkle*(r-d)/r);
                row[x+a]=iconMix(row[x+a],i%3?0xffef94:0xfffddd,k);
            }
        }
    }
}

static void drawGuideFairy(NavPoint ground,int leading,float opacity) {
    static FairyModel actor;
    static ItemIcon icon;
    static int loaded;
    if (!juego || !back || !(opacity>0) || !ancho || !alto || !CAMPO(BYTE*,0x59c)) return;
    if (!loaded) loaded=loadFairy(&actor,"Data\\fairy.nif")?1:-1;
    if (loaded<0 && !icon.w && !readItemIcon("fairy",&icon)) return;
    opacity=navMin(1,opacity);
    /* Keep her eyes level with Simon's and her feet above the replies.
       Switching from the conversation to the route must not pop in Z. */
    ground.z+=135.f+5*sinf((ahora%2000)*.00314159265f);
    FairyProjection p;
    if (!fairyProjection(ground,&p)) return;
    NavPoint simon;
    memcpy(&simon,CAMPO(BYTE*,0x59c)+0x30,sizeof simon);
    if (!navFinite(simon)) return;
    if (loaded>0) {
        FairyPose view=fairyView(ground,simon,leading);
        renderFairy(&actor,&view,ahora,leading);
    }
    int side=(int)navClamp(p.scale*(loaded>0?FAIRY_SIZE/2.35f:39.f),alto/10,alto*.39f);
    if (!side) return;
    /* Reserve space for the dust. Reuse the surface while zooming. */
    int width=min(((side+119)/96)*96,min(ancho,alto));
    int left=(int)p.x-side/2,top=(int)p.y-side/2;
    RECT rect={limitar((int)p.x-width/2,0,ancho-width),limitar((int)p.y-width/2,0,alto-width),0,0};
    rect.right=rect.left+width;rect.bottom=rect.top+width;
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&fairyBuffer,&rect,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) {
        fairyGlitter(&ds,rect,ground,side/108.f,opacity);
        unsigned fade=(unsigned)(256*opacity);
        for (int j=max(top,rect.top);j<min(top+side,rect.bottom);j++) {
            DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+(j-rect.top)*ds.lPitch);
            for (int i=max(left,rect.left);i<min(left+side,rect.right);i++) {
                DWORD q=loaded>0?fairySample(actor.color,i-left,j-top,side):
                                  iconSample(&icon,i-left,j-top,side,side);
                if (!(q>>24)) continue;
                DWORD *pixel=row+(i-rect.left);
                *pixel=iconMix(*pixel,(q&0xffffff)+attenuate(*pixel,256-(q>>24)),fade);
            }
        }
    }
    unlockOverlay(&fairyBuffer,&rect);
}
