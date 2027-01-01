#include <assert.h>
#include "recursos/plus/guide_depth.h"

int main(void) {
    float z[16*16]={0};
    FairyDepth tile={z,16};
    NavPoint a={2,2,.01f},b={2,14,.01f},c={14,2,.01f};
    fairyCover(tile,a,b,c);
    assert(fairyHidden(tile,4,4,110));
    assert(!fairyHidden(tile,4,4,90));
    assert(!fairyHidden(tile,14,14,150));
    /* A nearer sleeve should hide the wand even if the body and hat
       triangles reach the mask afterwards in opposite winding. */
    a.z=b.z=c.z=.02f;
    fairyCover(tile,c,b,a);
    a.z=b.z=c.z=.01f;
    fairyCover(tile,a,b,c);
    assert(fairyHidden(tile,4,4,60));
    assert(!fairyHidden(tile,4,4,40));
    /* Projected distances vary with depth across a triangle. */
    a.z=.035f;
    fairyCover(tile,a,b,c);
    assert(fairyHidden(tile,3,3,35));
    assert(!fairyHidden(tile,10,3,35));
    /* Partially visible, degenerate and behind-camera geometry. */
    a=(NavPoint){-4,-4,.04f};
    b=(NavPoint){-4,38,.04f};
    c=(NavPoint){38,-4,.04f};
    fairyCover(tile,a,b,c);
    assert(fairyHidden(tile,0,0,30) && fairyHidden(tile,15,15,30));
    c.z=0;
    a.z=b.z=.1f;
    fairyCover(tile,a,b,c);
    fairyCover(tile,a,b,a);
    assert(!fairyHidden(tile,0,0,15));
    assert(!fairyHidden((FairyDepth){0},0,0,100));
    return 0;
}
