/* 061. The third rebirth pad leaves GlidingCam in front of Simon.
   A save restores the camera name but loses its transform. Recover
   the approach from the scene's own pad and doorway, without rewriting
   a save or changing the eye's visibility checks. */
static int eyeCamera;
/* Mirror Camera LookBetweenNodes. The glide starts from one NiCamera
   and interpolates towards a second one. A save omits both targets. */
static void eyeTarget(BYTE *cam,BYTE *simon,BYTE *eye,NavPoint player) {
    BYTE *driver=*(BYTE**)(cam+0xc);
    float *pos=(float*)(cam+0x30);
    pos[0]=navClamp(player.x,-1192,-302);
    pos[1]=fminf(player.y+600,2400);
    pos[2]=-2493;
    *(BYTE**)(driver+0x18)=simon;
    *(BYTE**)(driver+0x14)=eye;
    memcpy(driver+0x71,"simon",sizeof "simon");
    memcpy(driver+0xc1,"Z1R4EYEBALL",sizeof "Z1R4EYEBALL");
    *(WORD*)(driver+0x34)=3;
}

static void templeEye(void) {
    motion.followPan=0;
    if (!eyeCamera || !mundo || !playableScene() || FLAG(512)!=5 || FLAG(105)!=3) return;
    BYTE *cam=CAMPO(BYTE*,0x294),*simon=CAMPO(BYTE*,0x59c);
    if (!cam || !simon || *(DWORD*)cam!=0x5bb7f8) return;
    BYTE *(__attribute__((thiscall)) *find)(BYTE*,const char*)=(void*)0x411540;
    if (cam!=find(juego,"GlidingCam")) return;
    BYTE *driver=*(BYTE**)(cam+0xc);
    NavPoint pad,gate,p;
    if (!driver || !getCutTrigger("LifePad03",&pad) || !getCutTrigger("Z1R4TRIG3A",&gate)) return;
    memcpy(&p,simon+0x30,sizeof p);
    if (!navFinite(p) || fabsf(p.z-pad.z)>165 || gate.x-pad.x<950 || gate.x-pad.x>1150) return;
    WORD *mode=(WORD*)(driver+0x34);
    float *pos=(float*)(cam+0x30);
    float x=pad.x-190,y=pad.y,z=pad.z+323;
    int lost=pos[0]==0 && pos[1]==0 && pos[2]==0;
    int owned=*mode==4 && fabsf(pos[0]-x)<.1f && fabsf(pos[1]-y)<.1f && fabsf(pos[2]-z)<.1f;
    int rebirth=*mode==1 && fabsf(pos[0]-pad.x-90)<3 && fabsf(pos[1]-pad.y+8)<3 &&
                fabsf(pos[2]-pad.z-154)<3;
    if ((p.x>=gate.x-178 || (p.x>pad.x+590 && p.y<pad.y-205)) &&
        p.x<gate.x+1200 && p.y>0 && p.y<pad.y+225) {
        /* The native camera keeps panning once the doorway has returned
           control. Re-evaluate the screen basis as it sweeps across Simon. */
        motion.followPan=1;
        if (lost && cam==CAMPO(BYTE*,0x4e8)) {
            BYTE *goal=CAMPO(BYTE*,0x4e4),*eye=find(juego,"Z1R4EYEBALL");
            if (goal && *(DWORD*)goal==0x5bb7f8 && *(BYTE**)(goal+0xc) && eye) {
                eyeTarget(goal,simon,eye,p);
                eyeTarget(cam,simon,eye,p);
                motion.device=0;
            }
        }
        return;
    }
    if ((!lost && !owned && !rebirth) || p.x<pad.x-220 || p.y>pad.y+225 || p.y<pad.y-1100) return;
    if (!owned) motion.device=0;
    /* A held direction can arrive one frame before LookAtPoint updates
       the world matrix. Don't latch the old, reversed basis on rebirth. */
    motion.followPan=1;
    pos[0]=x;pos[1]=y;pos[2]=z;
    /* Native LookAtPoint. Keep Simon in the lower half of the shot, then
       raise the view to the open gate. Bound yaw near the doorposts. */
    float *aim=(float*)(driver+0x38);
    *mode=4;
    /* Pan around the corner if Simon heads back to the lava room. */
    float back=navClamp((y-p.y-60)/215,0,1);
    back=back*back*(3-2*back);
    aim[0]=p.x+68*(1-back);
    float lateral=(aim[0]-x)*navClamp((gate.y-p.y)/fmaxf(615,gate.x-p.x),-.13f,.13f);
    aim[1]=y+lateral*(1-back)+(p.y-y-36)*back;
    aim[2]=pad.z+53;
    float height=.68f-.0002f*navClamp(fmaxf(p.x-pad.x+111,(y-p.y)*back),0,900);
    float *fr=(float*)(cam+0x160);
    fr[2]=height/pickScale(*(float*)(cam+0xc0));fr[3]=-fr[2];
    fr[1]=fr[2]*ancho/alto;fr[0]=-fr[1];
}
