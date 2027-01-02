/* 102. Draw the player's own Data/fairy.nif without installing a scripted
   NPC, taking over the game's camera, or changing the save's node list.
   Both shipped models have the same object layout. All vertices, textures,
   bind poses and animation keys are read from that file at runtime. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene_math.h"

enum { FAIRY_SIZE=256, FAIRY_NIF=1170198 };
typedef struct {
    uint8_t nif[FAIRY_NIF];
    uint8_t *paint;
    uint32_t color[FAIRY_SIZE*FAIRY_SIZE];
    float depth[FAIRY_SIZE*FAIRY_SIZE];
} FairyModel;

static int loadFairy(FairyModel *model,const char *path) {
    FILE *f=fopen(path,"rb");
    if (!f) return 0;
    int ok=fread(model->nif,1,FAIRY_NIF,f)==FAIRY_NIF && fgetc(f)==EOF;
    fclose(f);
    if (!ok) return 0;
    uint32_t check=2166136261u;
    for (unsigned i=0;i<FAIRY_NIF;i++) check=(check^model->nif[i])*16777619u;
    return check==0x4d63e52bu;
}
/* Bind poses, linear quaternion keys and parent index. */
static const struct { unsigned pose,track,n,parent; } fairyRig[]={
    {   4717,   4870, 731, 0}, /*  1 Bip01 */
    { 887487, 887632,1499, 1}, /*  2 Bip01_R_Thigh */
    { 398706, 398851,1190, 2}, /*  3 Bip01_R_Calf */
    { 744638, 744783,1586, 3}, /*  4 Bip01_R_Foot */
    { 230108,      0,   0, 4}, /*  5 Bip01_R_Toe0 */
    {  88918,      0,   0, 4}, /*  6 fshoel01 */
    { 245143,      0,   0, 6}, /*  7 fshoel01 */
    { 555428,      0,   0, 3}, /*  8 flegrbot */
    {1142960,      0,   0, 2}, /*  9 flegrtop */
    { 246020, 246165,1434, 1}, /* 10 Bip01_L_Thigh */
    {  90044,  90189,1358,10}, /* 11 Bip01_L_Calf */
    {1059232,1059377,1540,11}, /* 12 Bip01_L_Foot */
    { 398284,      0,   0,12}, /* 13 Bip01_L_Toe0 */
    {1142195,      0,   0,12}, /* 14 fshoel */
    { 552517,      0,   0,14}, /* 15 fshoel */
    {   1616,      0,   0,11}, /* 16 fleglbot01 */
    {  88790,      0,   0,10}, /* 17 flegltop01 */
    {  62220,      0,   0, 1}, /* 18 Bip01_Pelvis */
    {  62917,      0,   0,18}, /* 19 Bip01_Spine1 */
    { 230288,      0,   0,19}, /* 20 fairybod */
    { 451258,      0,   0,20}, /* 21 fairbodbot01 */
    { 232611,      0,   0,20}, /* 22 fbodtop */
    {  75765,  75902,   3,20}, /* 23 fwingl */
    {1142648,1142785,   3,20}, /* 24 fwingr */
    { 552665, 552806,  53,19}, /* 25 Bip01_R_Clavicle */
    { 152094, 152239,1613,25}, /* 26 Bip01_R_UpperArm */
    { 621313, 621458,1617,26}, /* 27 Bip01_R_Forearm */
    { 957402, 957543,1336,27}, /* 28 Bip01_R_Hand */
    { 817409,      0,   0,28}, /* 29 rhandandwand */
    {1155640,      0,   0,29}, /* 30 wand */
    { 397448,      0,   0,30}, /* 31 fwand */
    {1156164,      0,   0,30}, /* 32 Box01 */
    {1155416,      0,   0,29}, /* 33 fhandr */
    { 227748,      0,   0,27}, /* 34 fbotarmr */
    { 744366,      0,   0,26}, /* 35 ftoparmr */
    { 953651, 953792,  49,19}, /* 36 Bip01_L_Clavicle */
    { 820141, 820286,1508,36}, /* 37 Bip01_L_UpperArm */
    {1029600,1029745, 658,37}, /* 38 Bip01_L_Forearm */
    { 692665, 692806,1090,38}, /* 39 Bip01_L_Hand */
    { 815395,      0,   0,39}, /* 40 fhandl */
    { 744494,      0,   0,38}, /* 41 fbotarml */
    { 555556,      0,   0,37}, /* 42 ftoparml */
    {   1854,      0,   0,19}, /* 43 Bip01_Neck */
    { 309510, 309655,1619,43}, /* 44 Bip01_Head */
    { 227136,      0,   0,44}, /* 45 fairyhead */
    {  49255,      0,   0,45}, /* 46 fhair3 */
    { 227316,      0,   0,45}, /* 47 fhair1 */
    { 227488,      0,   0,45}, /* 48 fhair2 */
    {1155938,      0,   0,45}, /* 49 fhed */
    {1170086,      0,   0,43}, /* 50 fnek */
};
typedef struct { unsigned pose,parent,vertices,n,faces,color,size,channels; } FairyPart;
static const FairyPart fairyParts[]={
    { 955987, 7, 956081,18, 20, 232750, 64,3}, /* fshoel01 */
    {1028732, 8,1028826,13, 10,1016381, 64,3}, /* flegrbot */
    { 451382, 9, 451476,26, 14,1016381, 64,3}, /* flegrtop */
    { 230486,15, 230580,18, 20, 232750, 64,3}, /* fshoel */
    {  89179,16,  89273,13, 10,1016381, 64,3}, /* fleglbot01 */
    { 150333,17, 150427,26, 14,1016381, 64,3}, /* flegltop01 */
    { 817735,21, 817829, 9,  8, 452798, 64,3}, /* fairbodbot01 */
    { 741116,22, 741210,29, 40, 555727,128,4}, /* fbodtop */
    {1168809,23,1168907,20, 18, 465128,128,4}, /* fwingl */
    {    155,24,    253,20, 18, 465128,128,4}, /* fwingr */
    { 743270,31, 743356,24, 12,      0,  0,0}, /* fwand */
    { 232071,32, 232169, 8,  4, 380945, 64,4}, /* Box01 */
    {1127276,33,1127370,32, 56,1129832, 64,3}, /* fhandr */
    { 814656,34, 814750,10, 10,  49536, 64,3}, /* fbotarmr */
    { 225878,35, 225972,17, 22,  76469, 64,3}, /* ftoparmr */
    {   2163,40,   2257,32, 56,1129832, 64,3}, /* fhandl */
    { 227872,41, 227966,10, 10,  49536, 64,3}, /* fbotarml */
    { 228835,42, 228929,17, 22,  76469, 64,3}, /* ftoparml */
    { 818392,46, 818486,24, 32,  63253, 64,3}, /* fhair3 */
    { 223682,47, 223776,28, 40,  63253, 64,3}, /* fhair1 */
    { 815644,48, 815738,24, 32,  63253, 64,3}, /* fhair2 */
    { 547236,49, 547330,74,112,1156494, 64,3}, /* fhed */
    { 886677,50, 886771,10,  8,1143099, 64,3}, /* fnek */
};

/* 111. Keep the rig and animation offsets in the original file. Open
   the same 256-square textures as the speaking actor only on demand.
   The rows below pair pixel offsets in the original and expanded NIF. */
static const struct { unsigned original,hd,channels; } fairyPaint[]={
    {49536,49536,3}, {63253,247573,3}, {76469,445109,3},
    {232750,785710,3}, {380945,1118225,4}, {452798,1435838,3},
    {465128,1632488,4}, {530738,1894706,4}, {555727,2165455,4},
    {1016381,2822717,3}, {1129832,3120488,3}, {1143099,3318075,3},
    {1156494,3515790,3}
};
static int fairyPaintLoad(FairyModel *model,const char *path) {
    enum { SIZE=3713814 };
    FILE *f=fopen(path,"rb");
    if (!f) return 0;
    uint8_t *data=malloc(SIZE);
    int ok=data && fread(data,1,SIZE,f)==SIZE && fgetc(f)==EOF;
    fclose(f);
    for (unsigned i=0;ok && i<sizeof fairyPaint/sizeof *fairyPaint;i++) {
        unsigned off=fairyPaint[i].hd;
        uint32_t header[]={256,256,fairyPaint[i].channels-2};
        ok=off+256*256*fairyPaint[i].channels<=SIZE &&
            !memcmp(data+off-12,header,12) &&
            !memcmp(data+off-24,model->nif+fairyPaint[i].original-24,12);
    }
    if (!ok) {free(data);return 0;}
    free(model->paint);
    model->paint=data;
    return 1;
}

typedef struct { NavPoint p; float m[9]; } FairyPose;
typedef struct { float x,y,z,u,v,light; } FairyVertex;
static NavPoint fairyVector(const FairyPose *a,NavPoint v) {
    const float *m=a->m;
    return (NavPoint){m[0]*v.x+m[1]*v.y+m[2]*v.z,
                      m[3]*v.x+m[4]*v.y+m[5]*v.z,
                      m[6]*v.x+m[7]*v.y+m[8]*v.z};
}
static FairyPose fairyAttach(const FairyPose *parent,const FairyPose *child) {
    FairyPose out;
    out.p=offsetPoint(parent->p,fairyVector(parent,child->p),1);
    for (int i=0;i<9;i+=3) for (int j=0;j<3;j++)
        out.m[i+j]=parent->m[i]*child->m[j]+parent->m[i+1]*child->m[j+3]+parent->m[i+2]*child->m[j+6];
    return out;
}

/* The fixed-rate 3DS tracks use unaligned floats. The quaternion starts
   after the time, angle and axis. Interpolate on the short arc. */
static float fairyFloat(const uint8_t *p) {
    float f; memcpy(&f,p,sizeof f); return f;
}
static float fairyTween(const uint8_t **track,unsigned count,int stride,float t) {
    unsigned lo=0,hi=count-1;
    while (lo+1<hi) {
        unsigned mid=(lo+hi)/2;
        if (fairyFloat(*track+mid*stride)>t) hi=mid; else lo=mid;
    }
    *track+=lo*stride;
    float start=fairyFloat(*track),span=fairyFloat(*track+stride)-start;
    return span>0 ? navClamp((t-start)/span,0,1) : 0;
}
static void fairyBlend(float *a,const float *b,float u) {
    float w=0;
    for (int i=0;i<4;i++) w+=a[i]*b[i];
    for (int i=0;i<4;i++) a[i]=a[i]*(1-u)+b[i]*(w<0?-u:u);
}
static void fairyKey(float *a,const uint8_t *keys,unsigned count,float t) {
    float b[4];
    float u=fairyTween(&keys,count,44,t);
    memcpy(a,keys+20,sizeof b);memcpy(b,keys+64,sizeof b);
    fairyBlend(a,b,u);
}
static void fairyRotate(float *m,const uint8_t *keys,unsigned count,float t,float arrival) {
    float a[4],len=0;
    fairyKey(a,keys,count,t);
    if (arrival<1) {
        float start[4];
        fairyKey(start,keys,count,(1+58*arrival)/30);
        fairyBlend(a,start,navClamp((1-arrival)*6,0,1));
    }
    for (int i=0;i<4;i++) len+=a[i]*a[i];
    if (!(len>.01f)) return;
    float k=2/len,r=a[0],x=a[1],y=a[2],z=a[3];
    m[0]=1-k*(y*y+z*z); m[1]=k*(x*y-z*r); m[2]=k*(x*z+y*r);
    m[3]=k*(x*y+z*r); m[4]=1-k*(x*x+z*z); m[5]=k*(y*z-x*r);
    m[6]=k*(x*z-y*r); m[7]=k*(y*z+x*r); m[8]=1-k*(x*x+y*y);
}

static uint32_t fairyColor(const uint8_t *data,const FairyPart *part,float u,float v,float light) {
    if (!part->channels) return 0xffe6be63u; /* The wand shaft has no texture. */
    unsigned edge=part->size,n=part->channels;
    float x=u*edge-.5f,y=v*edge-.5f;
    if (!(fabsf(x)<4096 && fabsf(y)<4096)) return 0;
    int i=(int)floorf(x),j=(int)floorf(y);
    float a=x-i,b=y-j;
    unsigned x0=(i&(edge-1))*n,x1=((i+1)&(edge-1))*n;
    const uint8_t *top=data+part->color+(j&(edge-1))*edge*n;
    const uint8_t *bottom=data+part->color+((j+1)&(edge-1))*edge*n;
    float rgba[4]={0};
    for (unsigned k=0;k<n;k++) {
        float first=top[x0+k]*(1-a)+top[x1+k]*a;
        float last=bottom[x0+k]*(1-a)+bottom[x1+k]*a;
        rgba[k]=first*(1-b)+last*b;
    }
    if (n==4 && rgba[3]<82) return 0;
    unsigned r=navMin(255,rgba[0]*light),g=navMin(255,rgba[1]*light),blue=navMin(255,rgba[2]*light);
    return 0xff000000u|(r<<16)|(g<<8)|blue;
}
static void fairyTriangle(FairyModel *model,const FairyPart *part,FairyVertex a,FairyVertex b,FairyVertex c) {
    float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y;
    float det=bx*cy-cx*by;
    if (!(det<-.01f)) return;
    int left=navMax(0,navMin(a.x,navMin(b.x,c.x))),top=navMax(0,navMin(a.y,navMin(b.y,c.y)));
    int right=navMin(FAIRY_SIZE-1,navMax(a.x,navMax(b.x,c.x)));
    int bottom=navMin(FAIRY_SIZE-1,navMax(a.y,navMax(b.y,c.y)));
    bx/=det; by/=det; cx/=det; cy/=det;
    for (int y=top;y<=bottom;y++) for (int x=left;x<=right;x++) {
        float dx=x+.5f-a.x,dy=y+.5f-a.y;
        float u=dx*cy-dy*cx,v=dy*bx-dx*by,w=1-u-v;
        if (u<-.00001f || v<-.00001f || w<-.00001f) continue;
        int i=y*FAIRY_SIZE+x;
        float z=a.z*w+b.z*u+c.z*v;
        if (model->color[i] && model->depth[i]<=z) continue;
        uint32_t rgb=fairyColor(part->size==256 ? model->paint : model->nif,part,
                                a.u*w+b.u*u+c.u*v,a.v*w+b.v*u+c.v*v,
                                a.light*w+b.light*u+c.light*v);
        if (!rgb) continue;
        model->depth[i]=z; model->color[i]=rgb;
    }
}
static void fairyPart(FairyModel *model,const FairyPart *part,const FairyPose *parent) {
    FairyPart hd;
    if (model->paint && part->channels) {
        for (unsigned i=0;i<sizeof fairyPaint/sizeof *fairyPaint;i++) {
            if (part->color!=fairyPaint[i].original || part->channels!=fairyPaint[i].channels) continue;
            hd=*part;
            hd.color=fairyPaint[i].hd;
            hd.size=256;
            part=&hd;
            break;
        }
    }
    FairyPose local;
    memcpy(&local,model->nif+part->pose,sizeof local);
    FairyPose view=fairyAttach(parent,&local);
    FairyVertex p[74];
    const uint8_t *v=model->nif+part->vertices,*uv=v+24*part->n+28;
    const uint8_t *indices=uv+(part->channels?12*part->n:0)+8+16*part->faces;
    for (unsigned i=0;i<part->n;i++) {
        NavPoint point,n;
        memcpy(&point,v+12*i,sizeof point);
        memcpy(&n,v+12*(i+part->n)+4,sizeof n);
        point=offsetPoint(view.p,fairyVector(&view,point),1);
        n=fairyVector(&view,n);
        float diffuse=.57f*n.y-.67f*n.z-.45f*n.x;
        p[i]=(FairyVertex){FAIRY_SIZE*.5f+2.35f*point.x,FAIRY_SIZE*.5f-2.35f*point.y,
            point.z,0,0,.83f+.29f*diffuse};
        if (part->parent==23 || part->parent==24 || part->parent==32)
            p[i].light=1.1f;
        if (part->channels) memcpy(&p[i].u,uv+12*i,8);
        if (!navFinite(point) || !navFinite(n)) return;
    }
    for (unsigned i=0;i<part->faces;i++) {
        uint16_t t[3]; memcpy(t,indices+6*i,sizeof t);
        if (t[0]<part->n && t[1]<part->n && t[2]<part->n)
            fairyTriangle(model,part,p[t[0]],p[t[1]],p[t[2]]);
    }
}

/* Z1Temple joins the entrance (1..59) to the idle track (160..320).
   Interpolate the joint poses across the cut, keeping the wings on their
   own continuous 470..476 loop. */
static void fairyPoseAt(FairyModel *model,const FairyPose *view,uint32_t now,
                        int leading,float arrival) {
    FairyPose bones[1+sizeof fairyRig/sizeof *fairyRig];
    bones[0]=*view;
    float t=(160.f+fmodf((now%16000)*.03f,160.f))/30;
    for (unsigned i=0;i<sizeof fairyRig/sizeof *fairyRig;i++) {
        FairyPose node;
        memcpy(&node,model->nif+fairyRig[i].pose,sizeof node);
        if (fairyRig[i].n) {
            int wing=i+1==23 || i+1==24;
            float frame=wing?470.f/30+(now%200)*.001f:
                        i+1==44 && !leading?920.f/30+(now%2000)*.001f:t;
            fairyRotate(node.m,model->nif+fairyRig[i].track,fairyRig[i].n,frame,wing?1:arrival);
        }
        if (!i) {
            const uint8_t *keys=model->nif+37042;
            float w=fairyTween(&keys,761,16,t);
            NavPoint a,b;
            memcpy(&a,keys+4,sizeof a);memcpy(&b,keys+20,sizeof b);
            node.p=offsetPoint(a,minusPoint(b,a),w);
            if (arrival<1) {
                keys=model->nif+37042;
                w=fairyTween(&keys,761,16,(1+58*arrival)/30);
                memcpy(&a,keys+4,sizeof a);memcpy(&b,keys+20,sizeof b);
                NavPoint start=offsetPoint(a,minusPoint(b,a),w);
                node.p=offsetPoint(node.p,minusPoint(start,node.p),navClamp((1-arrival)*6,0,1));
            }
            node.p.z-=33;
        }
        bones[i+1]=fairyAttach(bones+fairyRig[i].parent,&node);
    }
    memset(model->color,0,sizeof model->color);
    for (unsigned i=0;i<sizeof fairyParts/sizeof *fairyParts;i++)
        fairyPart(model,fairyParts+i,bones+fairyParts[i].parent);
}

static void renderFairy(FairyModel *model,const FairyPose *view,uint32_t now,int leading) {
    fairyPoseAt(model,view,now,leading,1);
}
static void renderFairyArrival(FairyModel *model,const FairyPose *view,uint32_t elapsed) {
    fairyPoseAt(model,view,elapsed,0,navMin(1,elapsed/1150.f));
}
