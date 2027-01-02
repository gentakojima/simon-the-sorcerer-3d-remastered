/* Optional argv[1] points to the installed Data/fairy.nif. */
#include <assert.h>
#include "recursos/plus/guide_actor.h"

static FairyModel model;

static void joint(void) {
    /* Two linear keys in the NIF's unaligned 11-float format. The second
       quaternion uses the opposite sign for a 90 degree rotation. */
    const float h=.707106781f;
    float keys[22]={[5]=1,[11]=2,[16]=-h,[19]=-h};
    uint8_t bytes[1+sizeof keys];
    memcpy(bytes+1,keys,sizeof keys);
    FairyPose arm={{3,0,1},{0}},tip={{4,0,2},{1,0,0,0,1,0,0,0,1}};
    fairyRotate(arm.m,bytes+1,2,1,1);
    FairyPose result=fairyAttach(&arm,&tip);
    assert(fabsf(result.p.x-3-4*h)<.0001f && fabsf(result.p.y-4*h)<.0001f);
    assert(result.p.z==3);
    /* A blended pose at the end of the entrance still preserves limb length. */
    fairyRotate(arm.m,bytes+1,2,1,.91f);
    result=fairyAttach(&arm,&tip);
    assert(fabsf(hypotf(result.p.x-3,result.p.y)-4)<.0001f);
}

static void depth(void) {
    FairyVertex a={2,2,3,0,0,1},b={2,24,3,0,0,1},c={24,2,3,0,0,1};
    FairyPart flat={.color=64,.size=1,.channels=4};
    uint8_t *rgba=model.nif+flat.color;
    rgba[0]=255;rgba[3]=255;
    unsigned center=6*FAIRY_SIZE+6;
    fairyTriangle(&model,&flat,a,b,c);
    assert(model.color[center]==0xffff0000u && model.depth[center]==3);
    rgba[0]=0;rgba[1]=255;
    a.z=b.z=c.z=4;
    fairyTriangle(&model,&flat,a,b,c);
    assert(model.color[center]==0xffff0000u);
    a.z=b.z=c.z=2;
    rgba[3]=0; /* The holes in the wings must leave the face visible. */
    fairyTriangle(&model,&flat,a,b,c);
    assert(model.color[center]==0xffff0000u && model.depth[center]==3);
    rgba[3]=255;
    fairyTriangle(&model,&flat,a,b,c);
    assert(model.color[center]==0xff00ff00u && model.depth[center]==2);
}

static void installed(const char *file) {
    assert(loadFairy(&model,file));
    FairyPose front={{0},{1,0,0,0,0,1,0,1,0}};
    static uint32_t first[FAIRY_SIZE*FAIRY_SIZE];
    renderFairy(&model,&front,0,0);
    memcpy(first,model.color,sizeof first);
    renderFairy(&model,&front,100,0);
    assert(memcmp(first,model.color,sizeof first));
    renderFairy(&model,&front,16000,0);
    assert(!memcmp(first,model.color,sizeof first));
    renderFairyArrival(&model,&front,0);
    assert(memcmp(first,model.color,sizeof first));
    renderFairyArrival(&model,&front,16000);
    assert(!memcmp(first,model.color,sizeof first));
    for (unsigned i=0;i<80;i++) {
        float yaw=i*.51f,pitch=(i%13)*.11f-.16f;
        float x=cosf(yaw),y=sinf(yaw),a=cosf(pitch),b=sinf(pitch);
        FairyPose view={{0},{x,y,0,-y*b,x*b,a,-y*a,x*a,-b}};
        renderFairy(&model,&view,i*113,i%2);
        unsigned count=0;
        for (unsigned j=0;j<FAIRY_SIZE*FAIRY_SIZE;j++) if (model.color[j]) {
            unsigned col=j%FAIRY_SIZE,row=j/FAIRY_SIZE;
            assert(col && col<FAIRY_SIZE-1 && row && row<FAIRY_SIZE-1);
            assert(isfinite(model.depth[j]));
            count++;
        }
        assert(count>3000 && count<11000);
    }
}

int main(int argc,char **argv) {
    joint();
    depth();
    if (argc>1) installed(argv[1]);
    if (argc>2) {
        FairyPose front={{0},{1,0,0,0,0,1,0,1,0}};
        static uint32_t original[FAIRY_SIZE*FAIRY_SIZE];
        renderFairy(&model,&front,0,0);
        memcpy(original,model.color,sizeof original);
        assert(!fairyPaintLoad(&model,argv[1]));
        assert(fairyPaintLoad(&model,argv[2]));
        renderFairy(&model,&front,0,0);
        assert(memcmp(original,model.color,sizeof original));
        free(model.paint);
    }
    return 0;
}
