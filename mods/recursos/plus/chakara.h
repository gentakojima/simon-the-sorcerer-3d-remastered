/* 080. The game calls the Chakara "YoYo". Pose the existing first-person
   mesh, leaving the fire command, projectile timer and hit tests alone. */
#include "chakara_pose.h"
static int chakaraEnabled,restoreHand;
static float handSample,returnOffset[3];
static int inChakaraMode(BYTE *game) {
    return chakaraEnabled && game && game[0x6cb] && game[0x6e0];
}
/* The carnival uses zone zero and locks Simon into the shooting gallery
   with YoYoLocked. Allow aim input there without enabling world actions. */
static int galleryAim(BYTE *game) {
    return game && game[0x95] && game[0x6cb] && game[0x6e0];
}
typedef void (__attribute__((thiscall)) *HandUpdate)(BYTE*);
static void updateHand(BYTE *root) {
    ((HandUpdate)(*(void***)root)[0x38/4])(root);
}
static void sampleHand(BYTE *anim,float t) {
    ((void (__attribute__((thiscall)) *)(BYTE*,float))0x404050)(anim,t);
}
/* Draw a raised hand during the wind-up and recovery only. Restore
   the original keyframe before the game can advance the simulation. */
static void drawThrow(BYTE *game,int restore) {
    int phase=*(WORD*)0x66c04c;
    if (phase!=0 && phase!=3) return;
    BYTE *root=((BYTE* (__attribute__((thiscall)) *)(BYTE*,const char*))0x411540)(game,"Interface");
    if (!root) return;
    BYTE *anim=((BYTE* (__attribute__((thiscall)) *)(BYTE*,BYTE*))0x404470)(game,root);
    if (!anim || !anim[0x3c]) return;
    BYTE *ring=phase==3?((BYTE* (__attribute__((thiscall)) *)(BYTE*,const char*))0x411540)
                       (game,"Interface_YoYo"):NULL;
    float t=*(float*)(anim+0x4c);
    if (restore) {
        if (t!=chakaraPose(phase,handSample)) return;
        if (ring) memcpy(ring+0x30,returnOffset,sizeof returnOffset);
        sampleHand(anim,handSample);
    } else {
        float sample=chakaraPose(phase,t);
        if ((!ring && t==sample) || !isfinite(sample)) return;
        /* The final flight step can overshoot the palm. Once the hit
           checks are over, draw the ring in its socket for the catch. */
        if (ring) {
            memcpy(returnOffset,ring+0x30,sizeof returnOffset);
            memset(ring+0x30,0,sizeof returnOffset);
        }
        handSample=t;
        restoreHand=1;
        sampleHand(anim,sample);
    }
    updateHand(root);
}
static int prepareHand(BYTE *game,BYTE *root,BYTE *parent) {
    BYTE *(__attribute__((thiscall)) *find)(BYTE*,const char*)=(void*)0x411540;
    BYTE *(__attribute__((thiscall)) *animation)(BYTE*,BYTE*)=(void*)0x404470;
    BYTE *ring=find(game,"Interface_YoYo");
    if (!ring) return 0;
    BYTE *anim=animation(game,root);
    if (!anim) {
        ((void (__attribute__((thiscall)) *)(BYTE*,BYTE*))0x4044c0)(game,root);
        anim=animation(game,root);
    }
    if (!anim) return 0;
    *(float*)(root+0x60)=.1f;
    memset(ring+0x30,0,3*sizeof(float));
    typedef void (__attribute__((thiscall)) *Attach)(BYTE*,BYTE*,int);
    ((Attach)(*(void***)parent)[0x98/4])(parent,root,0);
    typedef void (__attribute__((thiscall)) *Show)(BYTE*,int);
    ((Show)(*(void***)root)[0x64/4])(root,0);
    /* Include just the lights that would illuminate the real throw. */
    for (BYTE **entry=(BYTE**)(game+0x2754);entry && *entry;entry=(BYTE**)entry[1]) {
        BYTE *light=((BYTE* (__attribute__((thiscall)) *)(BYTE*,BYTE*))0x42d9a0)(game,*entry);
        if (light && light[0xb0])
            ((void (__attribute__((thiscall)) *)(BYTE*,BYTE*))0x4ada50)(light,root);
    }
    /* Sample the wind-up once, just before release. Leave the automatic
       animation stopped until Action starts the engine's own clip. */
    anim[0x3c]=0;
    ((void (__attribute__((thiscall)) *)(BYTE*,float,float))0x4041c0)(anim,35200.f,36320.f);
    sampleHand(anim,CHAKARA_READY);
    return 1;
}
static void readyChakara(BYTE *game,BYTE *cam) {
    static int posed;
    if (!inChakaraMode(game)) {posed=0;return;}
    if (game[0x6cc]) {
        posed=0;
        if (!restoreHand && cam==*(BYTE**)(game+0x50c)) drawThrow(game,0);
        return;
    }
    if (!game[0xa9] || game[0x6c9] || cam!=*(BYTE**)(game+0x50c)) return;
    BYTE *(__attribute__((thiscall)) *find)(BYTE*,const char*)=(void*)0x411540;
    BYTE *root=find(game,"Interface"),*target=find(game,"Interface_TARGETCAM");
    BYTE *parent=*(BYTE**)0x66c09c;
    if (!parent || !root || !target || !*(BYTE**)(target+0x10)) return;
    if (!posed || *(float*)(root+0x60)!=.1f) {
        if (!prepareHand(game,root,parent)) return;
        posed=1;
    }
    /* Align the model's target camera with the live head camera. The
       asset's axes are left, back and up. Use the actual basis so that
       pitch, yaw and camera motion stay in sync at any aspect ratio. */
    const float *eye=(const float*)(cam+0xcc);
    float *p=(float*)(root+0x30),*m=p+3;
    if (!chakaraAxes(m,eye)) return;
    memset(p,0,3*sizeof(float));
    updateHand(root);
    const float *anchor=(const float*)(*(BYTE**)(target+0x10)+8);
    for (int i=0;i<3;i++) p[i]=eye[i]-anchor[i];
    updateHand(root);
}
