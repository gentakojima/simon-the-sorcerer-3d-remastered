/* NiCamera sends the world-space view-plane normal, up and right to
   the renderer. These can rotate relative to the camera node. In the
   eye room GlidingCam can inherit any intermediate roll of CrawlCam,
   even through death. Never infer the screen axes from a camera name. */
#include "scene_math.h"
#include <string.h>

static int renderedBasis(float *out,const float *eye,const float *normal,
                         const float *up,const float *right) {
    NavPoint f={-normal[0],-normal[1],-normal[2]};
    NavPoint u={up[0],up[1],up[2]},r={right[0],right[1],right[2]};
    /* A camera being set up may not have a complete world frame yet. */
    if (!(fabsf(dotPoint(f,f)-1)<.01f && fabsf(dotPoint(u,u)-1)<.01f &&
          fabsf(dotPoint(r,r)-1)<.01f && dotPoint(crossPoint(f,u),r)>.99f)) return 0;
    memcpy(out,eye,3*sizeof(float));
    memcpy(out+3,&f,sizeof f);
    memcpy(out+6,up,3*sizeof(float));
    memcpy(out+9,right,3*sizeof(float));
    return 1;
}
