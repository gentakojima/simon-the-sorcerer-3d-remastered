/* Native scene nodes are 32-bit. Only the texture coordinates are needed
   here. Supply the pointer table directly to run this on a 64-bit host. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
typedef uint8_t BYTE;
typedef uint32_t DWORD;
static BYTE *quads[9];
static int ancho,alto,zone;
#define CAMPO(t,k) ((t)quads[((k)-0x2960)/4])
#define FLAG(n) zone
#include "recursos/plus/hud.h"

int main(void) {
    float vertices[9][12]={{0}};
    for (int i=0;i<9;i++) {
        /* Keep the pointer at offset 0x1c naturally aligned for this host. */
        BYTE *node=calloc(1,48);
        assert(node);
        quads[i]=node+4;
        *(DWORD*)quads[i]=0x5bbdfc;
        *(float**)(quads[i]+0x1c)=vertices[i];
    }
    const int sizes[][2]={{1024,768},{1280,720},{1920,1080},{3440,1440},{5120,2160}};
    hudHD=1;
    for (unsigned j=0;j<sizeof sizes/sizeof *sizes;j++) {
        ancho=sizes[j][0];alto=sizes[j][1];zone=5;
        fitHud();fitHud();
        for (int i=0;i<9;i++) {
            float *v=vertices[i];
            assert(v[0]>0 && v[3]<1 && v[0]<v[3] && v[1]<v[7]);
            assert(v[0]==v[9] && v[3]==v[6] && v[1]==v[4] && v[7]==v[10]);
            assert(fabsf((v[3]-v[0])*ancho-(v[7]-v[1])*alto)<.001f);
        }
        assert(fabsf((1-vertices[2][3])*ancho-alto/20.f)<.001f);
        assert(vertices[0][3]<vertices[1][0] && vertices[1][3]<vertices[2][0]);
        int hand=ancho-56*alto/480,eye=ancho-128*alto/480,y=42*alto/480;
        assert(hitHud(hand,y,1,1,0)==HUD_HAND);
        assert(!hitHud(hand,y,0,1,1));
        assert(hitHud(eye,y,1,1,0)==HUD_EYE);
        assert(!hitHud(eye,y,1,0,1));
        assert(!hitHud(eye,112*alto/480,1,1,0));
        assert(hitHud(eye,112*alto/480,1,1,1)==HUD_OTHER);
        assert(!hitHud(ancho-92*alto/480,y,1,1,1));
        assert(!hitHud(ancho-200*alto/480,y,1,1,1));
        assert(!hitHud(hand,2,1,1,1));
        assert(!hitHud(hand,80*alto/480,1,1,1));
        float icon=vertices[3][0],lower=vertices[4][3];
        assert(!replaceHudIcon(NULL,1));
        for (int k=3;k<=5;k++) {
            assert(replaceHudIcon(vertices[k],1));
            assert(!replaceHudIcon(vertices[k],1));
        }
        assert(!hitHud(eye,112*alto/480,1,1,1));
        assert(hitHud(hand,y,1,1,1)==HUD_HAND);
        for (int k=3;k<=5;k++) {
            assert(replaceHudIcon(vertices[k],0));
            assert(!replaceHudIcon(vertices[k],0));
        }
        assert(hitHud(eye,112*alto/480,1,1,1)==HUD_OTHER);
        mouseEye(1);mouseEye(1);
        assert(!replaceHudIcon(vertices[3],1));
        assert(!replaceHudIcon(vertices[4],0));
        assert(vertices[3][0]>2 && vertices[4][0]>2);
        assert(fabsf(vertices[3][0]-2-icon)<.00001f);
        assert(!hitHud(eye,112*alto/480,1,1,1));
        assert(hitHud(eye,y,1,1,1)==HUD_EYE);
        assert(hitHud(hand,y,1,1,1)==HUD_HAND);
        mouseEye(0);mouseEye(0);
        assert(fabsf(vertices[3][0]-icon)<.00001f && fabsf(vertices[4][3]-lower)<.00001f);
        assert(hitHud(eye,112*alto/480,1,1,1)==HUD_OTHER);
        zone=14;fitHud();
        for (int i=0;i<9;i++) assert(vertices[i][0]>1);
        assert(!hitHud(hand,y,1,1,1));
    }
    hudHD=0;zone=5;fitHud();
    assert(vertices[0][0]>1);
    for (int cursor=0;cursor<=3;cursor++) {
        int a=beforeExamine(cursor,0),b=beforeExamine(cursor,1);
        assert((a+1==2)==(cursor==2) && b==1-a);
        for (int i=-4;i<=4;i++) {
            int d=i*120,rotated=cycleFocus(cursor,&d,120);
            assert(!d && ((rotated==2)==((cursor==2)^(i%2!=0))));
        }
    }
    int rest=70;
    assert(cycleFocus(0,&rest,120)==0 && rest==70);
    rest+=90;
    assert(cycleFocus(0,&rest,120)==2 && rest==40);
    for (int i=0;i<9;i++) free(quads[i]-4);
    return 0;
}
