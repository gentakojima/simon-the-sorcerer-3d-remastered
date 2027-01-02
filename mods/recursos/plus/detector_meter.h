/* Read-only accompaniment to the metal detector. Never retain a scene
   node or a running script across frames, teleports or saved games. */
#include "detector_signal.h"
static int detectorSignal;
static OverlayBuffer meterBuffer;

static DetectorReading scanDetector(DetectorBeat *beat) {
    BYTE **entry=CAMPO(BYTE**,0x2650);
    for (int i=0;entry && i<512;i++,entry=(BYTE**)entry[1]) {
        BYTE *task=*entry;
        if (!task || task[0x14] || task[0x15]) continue;
        const DetectorSite *site=detectorSite(*(const char**)(task+0x1c));
        if (!site || hintBit(site->cleared)) continue;
        /* The script leaves its latest reading in hundreds of game units.
           Follow the moving coil between pings when both nodes are live. */
        float distance=CAMPO(float,0x1bb8+4*site->sample)*100;
        BYTE *coil=sceneNode("ennet"),*target=sceneNode(site->target);
        if (coil && target && *(BYTE**)(coil+0x10) && *(BYTE**)(target+0x10)) {
            NavPoint a,b;
            memcpy(&a,*(BYTE**)(coil+0x10)+8,sizeof a);
            memcpy(&b,*(BYTE**)(target+0x10)+8,sizeof b);
            NavPoint delta=minusPoint(a,b);
            distance=sqrtf(dotPoint(delta,delta));
        }
        return detectorReading(beat,site,distance,CAMPO(float,0x2cc),
                               *(DWORD*)(task+0xc),*(float*)(task+4));
    }
    *beat=(DetectorBeat){0};
    return (DetectorReading){0};
}

static DWORD meterMix(DWORD from,DWORD to,float fraction) {
    return over(tint(to,limitar((int)(fraction*256),0,256)),from);
}

/* Mirror the scale on either side of a pulsing jewel. Neither side
   points at the find. Segment count remains readable without colour. */
static DWORD meterPixel(DetectorReading signal,float x,float y,float scale,DWORD backPixel) {
    float u=fabsf(x),v=fabsf(y),d=u+v;
    float rim=fmaxf(19-d,fminf(11-v,94-d));
    if (rim*scale<-.5f) return backPixel;
    DWORD color=over(tint(0x151020,218),backPixel);
    DWORD gold=y<0?0xffdc86:0xb47737;
    color=meterMix(color,gold,.5f+(2.2f-rim)*scale);
    color=meterMix(color,0x281504,.5f+(1.f-rim)*scale);
    if (u<18) {
        color=meterMix(color,gold,.5f+(15-d)*scale);
        color=meterMix(color,0x22131a,.5f+(13-d)*scale);
        float radius=signal.bars>0?8+3*signal.pulse:6;
        DWORD jewel=signal.bars>0?(y<0?0xffdc6a:0xe37b14):(y<0?0x968675:0x665548);
        if (x+y<0) jewel=meterMix(jewel,0xffedb5,.23f);
        jewel=meterMix(jewel,0xfff9d8,signal.pulse*1.6f);
        color=meterMix(color,jewel,.5f+(radius-d)*scale);
    } else {
        int bar=(int)((u-18)/9);
        if (bar<7) {
            float h=4+.47f*bar,dx=fabsf(u-22.5f-bar*9);
            float edge=fminf(3.3f-dx,h-v);
            color=meterMix(color,0x6a584b,.5f+edge*scale);
            color=meterMix(color,0x2b2230,.5f+(edge-1)*scale);
            float fill=signal.bars-bar;
            if (fill>0) {
                DWORD lit=y<0?0xffdf78:0xffae38;
                float light=fminf(edge,h*(2*fill-1)+y);
                color=meterMix(color,lit,.5f+light*scale);
            }
        } else color=meterMix(color,gold,.5f+(3-fabsf(u-86)-v)*scale);
    }
    return meterMix(backPixel,color,.5f+rim*scale);
}

static void drawDetectorMeter(int loading) {
    static DetectorBeat beat;
    if (loading || !mundo || libro || choosing || menu || !playableScene() ||
        FLAG(512)!=6 || !hintBit(279)) {
        beat=(DetectorBeat){0};
        return;
    }
    DetectorReading signal=scanDetector(&beat);
    float scale=alto/720.f;
    int w=(int)ceilf(95*scale),h=(int)ceilf(20*scale),top=alto/45;
    RECT rect={ancho/2-w,top,ancho/2+w,top+2*h};
    DDSURFACEDESC2 ds={0};
    ds.dwSize=sizeof ds;
    if (!lockOverlay(&meterBuffer,&rect,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int j=0;j<2*h;j++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+j*ds.lPitch);
        for (int i=0;i<2*w;i++) row[i]=meterPixel(signal,(i+.5f-w)/scale,(j+.5f-h)/scale,scale,row[i]);
    }
    unlockOverlay(&meterBuffer,&rect);
}
