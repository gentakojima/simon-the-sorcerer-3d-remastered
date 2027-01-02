/* Check the crosshair against the current frame without starting a throw,
   advancing animations or dispatching any of the game's hit callbacks. */
static int chakaraActive(const BYTE *node) {
    /* A few scripts leave a hit handler installed after a puzzle is solved.
       Use the model IDs, which are the same in all game languages. */
    const char *name=*(char**)(node+8);
    if (!name) return 1;
    if (!stricmp(name,"Z6_BEE_HIVE")) return hintBit(1301) && !hintBit(1302);
    if (!stricmp(name,"PSA_HAM_Bip01")) return !hintBit(1360);
    if (!stricmp(name,"YoYo_hhboyballbod11")) return !hintBit(778);
    return 1;
}

static int sightVisible(void *context,const BYTE *node) {
    const NavPicker *p=context;
    const BYTE *world=*(BYTE**)(node+0x10);
    if (!world || node[0x2c]) return 0;
    /* Use the animated world bound only to discard distant subtrees.
       The bounding spheres of adjacent carnival ducks overlap. */
    NavPoint center;
    memcpy(&center,world+0x40,sizeof center);
    float radius=*(float*)(world+0x4c);
    if (!(radius>0) || !navFinite(center)) return 1;
    NavPoint delta=minusPoint(center,p->eye);
    float t=navClamp(dotPoint(delta,p->ray),p->nearPlane,p->farPlane);
    NavPoint gap=offsetPoint(delta,p->ray,-t);
    return dotPoint(gap,gap)<=(radius+.1f)*(radius+.1f);
}

static void sightFace(void *context,NavPoint a,NavPoint b,NavPoint c,int kind) {
    pickFace(context,a,b,c,kind);
}

static int chakaraTarget(const float *camera,int reach,BYTE **targets,BYTE **walls) {
    if (!targets || !*targets || !camera || reach<0) return 0;
    NavPicker p;
    beginPicking(&p,camera,camera+3);
    if (!p.enabled || fabsf(dotPoint(p.ray,p.ray)-1)>.01f) return 0;
    p.farPlane=reach?reach:150;
    SceneGeometry scene={.face=sightFace,.context=&p,.visible=sightVisible};
    for (int i=0;targets && i<4096 && !scene.exhausted;i++,targets=(BYTE**)targets[1]) {
        BYTE *node=*targets?*(BYTE**)*targets:NULL;
        if (node && chakaraActive(node)) geometry(&scene,node,ACTION_MESH,0);
    }
    float hit=p.hit[ACTION_MESH].t;
    if (!hit || scene.exhausted) return 0;
    /* Some targets double as walls. Only a strictly nearer surface can
       obscure the hit. Avoid walking the scenery on every missed shot. */
    p.farPlane=hit-.1f;
    p.hit[ACTION_MESH].t=0;
    for (int i=0;walls && i<4096 && !scene.exhausted;i++,walls=(BYTE**)walls[1]) {
        geometry(&scene,*walls,ACTION_MESH,0);
        if (p.hit[ACTION_MESH].t) return 0;
    }
    return !scene.exhausted;
}
