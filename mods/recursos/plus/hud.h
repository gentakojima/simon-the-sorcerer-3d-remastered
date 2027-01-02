/* Mod 037. NiScreenPolygon uses normalized coordinates, independent of
   the game camera. Size all nine native quads in units of screen height
   and anchor to the right. The engine still owns in-game fades, item
   choice and the animated currency counter. */
#include <string.h>
static int hudHD;
static float *hudVertices(int index) {
    BYTE *quad=CAMPO(BYTE*,0x2960+4*index);
    if (!quad || *(DWORD*)quad!=0x5bbdfc) return NULL;
    /* A 32-bit scene node may be only four-byte aligned on test hosts. */
    float *vertices;
    memcpy(&vertices,quad+0x1c,sizeof vertices);
    return vertices;
}
/* The mouse uses the same eye frame and the same icon rectangle. Keep
   both native focus icons outside the viewport for that input device.
   Never clear the two scene objects used by the native action handlers. */
static void mouseEye(int active) {
    for (int i=3;i<=4;i++) {
        float *v=hudVertices(i);
        if (!v) continue;
        float delta=active && v[0]>=0 && v[3]<=1?2.f:
                    !active && v[0]>=2 && v[3]<=3?-2.f:0.f;
        if (delta) for (int k=0;k<12;k+=3) v[k]+=delta;
    }
}
/* 108. A replacement gets a distinct off-screen range from mouseEye.
   Restore the quad before input, including a clickable second focus. */
static int replaceHudIcon(float *v,int hide) {
    float x=hide?0.f:4.f;
    if (!v || !(v[0]>=x && v[0]<v[3] && v[3]<=x+1 &&
                v[1]>=0 && v[1]<v[7] && v[7]<=1)) return 0;
    for (int k=0;k<12;k+=3) v[k]+=hide?4.f:-4.f;
    return 1;
}
static void fitHud(void) {
    if (!hudHD || !ancho || !alto) return;
    /* Right edge inset, y from the top, square side, on a 640 x 480 screen.
       Allow space for the eye and the hand above their respective items. */
    static const float pos[][3]={
        {168,10,64},{96,10,64},{24,10,64},
        {103,24,49},{96,80,64},{31,24,49},
        {206,37,16},{192,37,16},{178,37,16}
    };
    /* Closing the launch-time Saves tab can turn the native HUD on
       over the main menu. Keep the quads outside that camera only. */
    float edge=FLAG(512)==14?2.f:1.f;
    float unit=(float)alto/(480.f*ancho);
    for (unsigned i=0;i<sizeof pos/sizeof *pos;i++) {
        float *v=hudVertices(i);
        if (!v) continue;
        float x=edge-(pos[i][0]+pos[i][2])*unit,right=edge-pos[i][0]*unit;
        float y=1-pos[i][1]/480.f,bottom=1-(pos[i][1]+pos[i][2])/480.f;
        v[0]=v[9]=x;v[3]=v[6]=right;
        v[1]=v[4]=bottom;v[7]=v[10]=y;
    }
}

/* Mods 041 and 043. Use the actual projected quads, including the native
   layout when 037 is off. A second focus icon sits below the eye frame. */
enum { HUD_NONE, HUD_EYE, HUD_HAND, HUD_OTHER=4 };
static int hitQuad(int index,int x,int y) {
    float *v=hudVertices(index);
    if (!v) return 0;
    float u=(x+.5f)/ancho, t=1-(y+.5f)/alto;
    return u>=v[0] && u<v[3] && t>v[1] && t<=v[7];
}
static int hitHud(int x,int y,int hand,int eye,int second) {
    if (hand && hitQuad(HUD_HAND,x,y)) return HUD_HAND;
    if (eye && hitQuad(HUD_EYE,x,y)) return HUD_EYE;
    if (eye && second && hitQuad(HUD_OTHER,x,y)) return HUD_OTHER;
    return HUD_NONE;
}

/* The engine has two focus slots. Examine advances its cursor before
   reading the slot. 0 and 1 therefore request the first and second slot. */
static int beforeExamine(int cursor,int other) {
    return (cursor==2) ^ other;
}
static int cycleFocus(int cursor,int *delta,int unit) {
    int steps=*delta/unit;
    *delta%=unit;
    return steps%2 ? (cursor==2?1:2) : cursor;
}
