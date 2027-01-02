/* 106. The ordinary sight is visual only. The detector keeps mod 105's
   single alignment test for both the gold ring and the assisted release. */
#include "chakara_target.h"

static int chakaraSight;
static OverlayBuffer sightBuffer;

static void drawChakaraSight(void) {
    if (!juego || libro || choosing || menu || juego[0x6cc] ||
        !juego[0x6cb] || !juego[0x6e0] || (!mundo && !galleryAim(juego)) || !playableScene()) return;
    BYTE *cam=CAMPO(BYTE*,0x50c);
    if (!cam || cam!=CAMPO(BYTE*,0x294)) return;
    int aligned;
    if (detectorCamera(juego)) {
        NavPoint direction;
        aligned=detectorAligned(cam,&direction);
    } else {
        if (!chakaraSight) return;
        /* OnYoYoHit entries wrap scene nodes. The blocking list begins
           after the scene root, exactly as it does for a real throw. */
        aligned=chakaraTarget((const float*)(cam+0xcc),FLAG(501),
                              (BYTE**)(juego+0x26a4),CAMPO(BYTE**,0x2598));
    }
    int radius=max(4,(alto+70)/140),pad=radius*2+2;
    int cx=ancho/2,cy=alto/2;
    RECT rect={cx-pad,cy-pad,cx+pad+1,cy+pad+1};
    DDSURFACEDESC2 ds={0};
    ds.dwSize=sizeof ds;
    if (!lockOverlay(&sightBuffer,&rect,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) {
        for (int y=-pad;y<=pad;y++) {
            DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+(y+pad)*ds.lPitch);
            for (int x=-pad;x<=pad;x++) {
                float edge=fabsf(sqrtf((float)(x*x+y*y))-radius);
                if (aligned && max(abs(x),abs(y))>=radius)
                    edge=fminf(edge,(float)min(abs(x),abs(y)));
                float stroke=radius*.11f;
                if (edge<=stroke+1.f)
                    row[x+pad]=edge>stroke?0x201408:aligned?0xffce42:0xfff6dc;
            }
        }
    }
    unlockOverlay(&sightBuffer,&rect);
}
