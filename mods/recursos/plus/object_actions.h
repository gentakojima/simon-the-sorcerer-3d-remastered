/* 091. Read the game's active CTRLNodes. The temporary ray batch lasts
   one call. Only names, coordinates and verbs survive a frame boundary. */
#include "object_pick.h"

typedef struct {
    char name[96],icon[86];
    int zone,verbs;
    NavTarget hit;
} PointedObject;
typedef struct {
    NavPicker ray[1+PICK_EXTRA];
    BYTE *owner[1+PICK_EXTRA];
    int count;
} ObjectTrace;
static PointedObject hoverObject,pressedObject;
static struct {
    PointedObject subject;
    int action,speed,retries;
    DWORD stopped;
} order;
static DWORD hoverTime;
static int hoverX,hoverY;

static int objectVerbs(BYTE *ctrl) {
    if (!ctrl || !ctrl[0x10] || (CAMPO(BYTE,0x2fc) && !ctrl[0x38])) return 0;
    return (*(char**)(ctrl+8)?VERB_ACTION:0) | (*(char**)(ctrl+12)?VERB_EXAMINE:0);
}
static void objectFace(void *context,NavPoint a,NavPoint b,NavPoint c,int kind) {
    ObjectTrace *batch=context;
    for (int i=0;i<batch->count;i++) {
        NavPicker *ray=batch->ray+i;
        if (kind==ACTION_MESH || i==0 || batch->owner[i]) pickFace(ray,a,b,c,kind);
    }
}
static const char *objectIcon(BYTE *ctrl) {
    const char *icon=*(char**)(ctrl+0x34);
    return icon?icon:"";
}
static void objectGeometry(SceneGeometry *scene,BYTE *node) {
    /* Only the high priest's face is registered as a CTRLNode. Include
       the moving body and the seat without claiming the staircase. */
    const char *name=*(char**)(node+8);
    if (FLAG(512)==6 && name && !stricmp(name,"c3hed01")) {
        geometry(scene,sceneNode("Z2TEMPLEHIGHPRIEST"),ACTION_MESH,0);
        geometry(scene,sceneNode("Z2CHAIRback"),ACTION_MESH,0);
        geometry(scene,sceneNode("Z2CHAIRARM"),ACTION_MESH,0);
        geometry(scene,sceneNode("Z2CHAIRARM3"),ACTION_MESH,0);
    }
    geometry(scene,node,ACTION_MESH,0);
    /* The carved top of the starting altar is a separate walkable
       surface. Only associate it while the tomb itself is active. */
    if (FLAG(512)!=5 || !name || strcmp(name,"Z1R1TOMB")) return;
    BYTE *registry=CAMPO(BYTE*,0x610);
    if (!registry) return;
    BYTE **entry=(BYTE**)(registry+0x2c);
    for (int i=0;entry && i<4096;i++,entry=(BYTE**)entry[1]) {
        const char *part=*entry?*(char**)(*entry+8):NULL;
        if (part && !strcmp(part,"Z1R1ALTERBASE2")) {
            geometry(scene,*entry,ACTION_MESH,0);
            return;
        }
    }
}
static int traceObject(int x,int y,PointedObject *object) {
    BYTE *cam=CAMPO(BYTE*,0x294),*simon=CAMPO(BYTE*,0x59c);
    if (!cam || !simon || !ancho || !alto) return 0;
    float basis[12];
    const float *c=viewBasis(juego,cam,basis),*fr=(float*)(cam+0x160);
    float zoom=*(float*)(cam+0xc0);
    float dir[3];
    screenRay(dir,c,fr,zoom,(x+.5f)/ancho,(y+.5f)/alto);
    ObjectTrace batch={.count=1+PICK_EXTRA};
    NavPicker *center=batch.ray;
    beginPicking(center,c,dir);
    if (!center->enabled) return 0;
    if (fr[4]>0 && fr[5]>fr[4]) {center->nearPlane=fr[4];center->farPlane=fr[5];}
    nearbyRays(center+1,center,c,(fr[2]-fr[3])*pickScale(zoom));
    SceneGeometry scene={.face=objectFace,.context=&batch};
    int any=0;
    BYTE **entry=(BYTE**)(juego+0x2644);
    for (int i=0;entry && !scene.exhausted && i<4096;i++,entry=(BYTE**)entry[1]) {
        BYTE *ctrl=*entry;
        NavPoint focus;
        if (!objectVerbs(ctrl) || !objectFocus(ctrl,&focus)) continue;
        float range=*(float*)(ctrl+4);
        if (!(range>0 && range<1.e6f)) continue;
        float depth[1+PICK_EXTRA];
        for (int j=0;j<batch.count;j++) {
            depth[j]=center[j].hit[ACTION_MESH].t;
            center[j].focus=focus;
            center[j].range=range;
        }
        objectGeometry(&scene,*(BYTE**)ctrl);
        for (int j=0;j<batch.count;j++) if (center[j].hit[ACTION_MESH].t!=depth[j]) {
            batch.owner[j]=ctrl;any=1;
        }
    }
    if (!any || scene.exhausted) return 0;

    /* Only check solid geometry on a potential hit. Avoid allocating
       a navigation grid or running a path search on pointer motion. */
    visitRegistry(&scene,CAMPO(BYTE*,0x608),WALL_MESH);
    visitRegistry(&scene,CAMPO(BYTE*,0x610),FLOOR_MESH);
    NavPoint feet;
    memcpy(&feet,simon+0x30,sizeof feet);
    int index;
    NavTarget hit;
    if (scene.exhausted || !navFinite(feet) || !pickRay(center,center+1,feet,&hit,&index) ||
        !hit.object || !batch.owner[index]) return 0;
    BYTE *ctrl=batch.owner[index];
    const char *name=*(char**)(*(BYTE**)ctrl+8),*icon=objectIcon(ctrl);
    if (!name || !*name || strlen(name)>=sizeof object->name || strlen(icon)>=sizeof object->icon)
        return 0;
    strcpy(object->name,name);strcpy(object->icon,icon);
    object->zone=FLAG(512);
    object->verbs=objectVerbs(ctrl);
    object->hit=objectApproach(hit,center[index].hit[ACTION_MESH].focus,feet);
    return 1;
}

static BYTE *findObject(const PointedObject *object,NavPoint *focus) {
    if (!object->verbs || object->zone!=FLAG(512)) return NULL;
    BYTE **entry=(BYTE**)(juego+0x2644);
    for (int i=0;entry && i<4096;i++,entry=(BYTE**)entry[1]) {
        BYTE *ctrl=*entry;
        if (objectVerbs(ctrl)!=object->verbs || !*(BYTE**)ctrl) continue;
        const char *name=*(char**)(*(BYTE**)ctrl+8);
        if (name && !strcmp(object->name,name) && !strcmp(object->icon,objectIcon(ctrl)) &&
            objectFocus(ctrl,focus)) return ctrl;
    }
    return NULL;
}
static void cancelOrder(void) {
    if (order.subject.verbs) andando=0;
    order.subject.verbs=0;
}
static void clearObjects(void) {
    cancelOrder();
    hoverObject.verbs=pressedObject.verbs=0;
    hoverTime=0;
    pointerVerb=0;
}
static void hoverAt(int inside,int down) {
    pointerVerb=0;
    if (!objectActions || !inside || !mundo || dispositivo!=RATON || panel || choosing ||
        hudHover || apuntando || dere || !playableScene() || (GetAsyncKeyState(VK_TAB)&0x8000)) {
        hoverObject.verbs=0;hoverTime=0;
        return;
    }
    int changed=px!=hoverX || py!=hoverY;
    if (down || !hoverTime || ahora-hoverTime>=(changed?24u:95u)) {
        hoverX=px;hoverY=py;hoverTime=ahora;
        hoverObject.verbs=0;
        traceObject(px,py,&hoverObject);
    }
    if (hoverObject.verbs)
        pointerVerb=hoverObject.verbs&VERB_ACTION?VERB_ACTION:VERB_EXAMINE;
}
static const PointedObject *previewObject(void) {
    if (!objectActions || !mundo || dispositivo!=RATON || choosing || apuntando || hudHover ||
        drag.held || dere || inChakaraMode(juego) || !playableScene()) return NULL;
    if (panel) return pressedObject.verbs?&pressedObject:NULL;
    return hoverObject.verbs?&hoverObject:NULL;
}

static int positionForAction(BYTE *ctrl,NavPoint focus) {
    BYTE *simon=CAMPO(BYTE*,0x59c);
    if (!simon || !mundo || !playableScene()) return 0;
    float *p=(float*)(simon+0x30);
    NavPoint feet={p[0],p[1],p[2]};
    if (!navFinite(feet)) return 0;
    route.zone=FLAG(512);
    route.attempts=route.turning=0;
    route.target=order.subject.hit;
    route.target.focus=focus;
    route.goal=route.target.goal;
    if (ctrl==CAMPO(BYTE*,0xc08) || ctrl==CAMPO(BYTE*,0xc0c)) {
        route.index=route.curved=0;route.used=route.turning=1;
        route.way[0]=feet;
    } else {
        /* Reuse the object picked at button-down, even after the player
           moves the cursor across the action list or the camera cuts. */
        if (order.retries) {
            NavPoint normal=flatUnit(minusPoint(feet,focus));
            route.goal=offsetPoint(focus,normal,32);
            route.goal.z=feet.z;
        }
        if (planRoute(p,NULL,NULL,(EdgeClick){0})<=0) return 0;
    }
    destinoX=route.way[0].x;destinoY=route.way[0].y;
    startWalking(p,order.speed);
    order.stopped=0;
    return 1;
}
static void requestAction(int action,int speed) {
    cancelOrder();
    if (action<ACT_INTERACT || action>ACT_USE ||
        (action==ACT_USE?!usableItem():!(pressedObject.verbs&(1<<action)))) return;
    NavPoint focus;
    BYTE *ctrl=findObject(&pressedObject,&focus);
    if (!ctrl) return;
    order.action=action;order.speed=speed;order.retries=0;
    order.subject=pressedObject;
    if (!positionForAction(ctrl,focus)) cancelOrder();
}
static void updateOrder(void) {
    if (!order.subject.verbs) return;
    NavPoint focus;
    BYTE *ctrl=findObject(&order.subject,&focus);
    if (!ctrl || !mundo || dispositivo!=RATON || panel || choosing || apuntando || !playableScene() ||
        inChakaraMode(juego) || (order.action==ACT_USE && !usableItem())) {
        cancelOrder();return;
    }
    int examine=order.action==ACT_EXAMINE;
    int slot=interactionSlot(ctrl==CAMPO(BYTE*,0xc08),ctrl==CAMPO(BYTE*,0xc0c),examine);
    if (andando) {
        route.target.focus=focus;
        if (slot>=0 && !route.turning && !route.rangeGoal) {
            /* Stop before bumping into a prop. A route to the edge of a
               large actor's range already ends well short of its body.
               Finish that step so a single frame of focus at the outer
               limit cannot leave Simon facing an out-of-range target. */
            route.turning=1;progreso=ahora;
            necesarias[VK_UP]=necesarias[VK_LSHIFT]=0;
            mouseStride=0;
        }
        return;
    }
    if (!order.stopped) order.stopped=ahora;
    if (slot<0) {
        /* Head tracking can lag a turn by a few frames. Try one closer
           approach if the scripted point is offset from the visible face. */
        if (ahora-order.stopped<250) return;
        if (!order.retries++ && positionForAction(ctrl,focus)) return;
        cancelOrder();return;
    }
    if (enviadas[VK_UP] || necesarias[VK_UP] || enviadas[VK_LEFT] || enviadas[VK_RIGHT]) return;
    int action=order.action;
    cancelOrder();
    CAMPO(int,0x2b10)=slot;
    /* Same methods as the native Enter / X / Alt key handlers. The
       game owns the script, animation, item checks and any camera cut. */
    if (examine) ((BookMethod)0x470d30)(juego);
    else if (action==ACT_USE) ((BookMethod)0x470970)(juego);
    else ((BookMethod)0x470b10)(juego);
    hoverTime=0;
    hoverObject.verbs=pressedObject.verbs=pointerVerb=0;
}
