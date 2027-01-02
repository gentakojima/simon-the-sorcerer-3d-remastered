/* 113. Snapshot names, not object pointers. The game can free an item,
   reorder its inventory or add several identical objects in one tick. */
#include "scene_math.h"
enum { PICKUP_STEP=530, PICKUP_LAND=1060, PICKUP_END=1370 };
typedef struct {
    char name[86];
    int age;
    float x,y;
} Pickup;
typedef struct {
    InventoryPair known;
    int ready,count;
    Pickup queue[JB_LIMIT];
} Pickups;

static void resetPickups(Pickups *p) {
    p->ready=p->known.pending=p->count=0;
}

/* The first visible list belongs to a new or restored game. Compare later
   changes as multisets, with a linear fast path on unchanged frames. */
static void observePickups(Pickups *p,const char *const *ids,int count) {
    if (count<0 || count>JB_LIMIT) {resetPickups(p);return;}
    int changed=count!=p->known.pending;
    for (int i=0;i<count;i++) {
        if (!ids[i] || !*ids[i] || strlen(ids[i])>=sizeof p->queue[0].name) {
            resetPickups(p);return;
        }
        if (!changed && stricmp(p->known.ids[i],ids[i])) changed=1;
    }
    if (p->ready && !changed) return;
    if (p->ready) {
        unsigned char matched[JB_LIMIT]={0};
        for (int i=0;i<count && p->count<JB_LIMIT;i++) {
            if (!newInventoryItem(&p->known,matched,ids[i])) continue;
            Pickup *next=p->queue+p->count;
            next->age=p->count && next[-1].age<PICKUP_STEP?next[-1].age-PICKUP_STEP:0;
            next->x=next->y=0;
            strcpy(next->name,ids[i]);
            p->count++;
        }
    }
    for (int i=0;i<count;i++) inventoryId(&p->known,i,ids[i]);
    p->known.pending=count;
    p->ready=1;
}

static void advancePickups(Pickups *p,int ms) {
    if (!p->count) return;
    int done=0;
    for (int i=0;i<p->count;i++) {
        p->queue[i].age+=ms;
        if (p->queue[i].age>=PICKUP_END) done++;
    }
    if (done) {
        p->count-=done;
        memmove(p->queue,p->queue+done,sizeof *p->queue*p->count);
    }
}

typedef struct {float x,y,radius,alpha,shine;} PickupFrame;
/* Brief overshoot to reveal the icon, then a curved flight. The last
   third of a second lights the frame without changing the held object. */
static PickupFrame pickupFrame(Pickup item,float x,float y,float side) {
    int age=item.age;
    float u=navClamp(age/210.f,0,1)-1;
    float pop=1+u*u*(2.5f*u+1.5f);
    float t=navClamp((age-365.f)/(PICKUP_LAND-365.f),0,1);
    t=t*t*(3-2*t);
    float rise=navClamp(age/365.f,0,1);
    float a=navClamp(age/90.f,0,1)*navClamp((PICKUP_LAND-age)/130.f,0,1);
    float flash=navClamp((age-PICKUP_LAND+100)/100.f,0,1)
               *navClamp((PICKUP_END-age)/(float)(PICKUP_END-PICKUP_LAND),0,1);
    /* Bend right first and approach the hand from below. A high arc
       would pass over the coins and eye, even clipping the top edge. */
    return (PickupFrame){item.x+(x-item.x)*t*(2-t),
        item.y+(y-item.y)*t*t-side*.28f*rise*(2-rise)*(1-t),
        side*(.60f-.27f*t)*pop,a,flash};
}
