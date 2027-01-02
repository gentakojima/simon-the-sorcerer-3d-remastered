#include <assert.h>
#include <strings.h>
#define stricmp strcasecmp
enum {JB_LIMIT=512};
#include "recursos/plus/journal_pair.h"
#include "recursos/plus/pickup_flight.h"

static void checkPickups(void) {
    Pickups p={0};
    const char *before[]={"Butter","ColaOpen"};
    observePickups(&p,before,2);
    assert(!p.count && p.ready);
    const char *sorted[]={"colaopen","BUTTER"};
    observePickups(&p,sorted,2);
    assert(!p.count);
    /* A pickup replacing a used object can leave the count unchanged. */
    const char *key[]={"Butter","Key"};
    observePickups(&p,key,2);
    assert(p.count==1 && !strcmp(p.queue[0].name,"Key"));
    advancePickups(&p,100);
    observePickups(&p,key,2);
    assert(p.count==1 && p.queue[0].age==100);
    resetPickups(&p);
    observePickups(&p,key,2);
    assert(!p.count);
    const char *gems[]={"Key","GemGreen","GemYellow","GemBlue","Butter"};
    observePickups(&p,gems,5);
    assert(p.count==3 && !strcmp(p.queue[0].name,"GemGreen"));
    assert(!strcmp(p.queue[1].name,"GemYellow") && !strcmp(p.queue[2].name,"GemBlue"));
    assert(p.queue[1].age==-PICKUP_STEP && p.queue[2].age==-2*PICKUP_STEP);
    advancePickups(&p,180);
    const char *extra[]={"Key","GemGreen","GemYellow","GemBlue","Butter","Butter"};
    observePickups(&p,extra,6);
    assert(p.count==4 && p.queue[3].age==180-3*PICKUP_STEP);
    assert(!strcmp(p.queue[3].name,"Butter"));
    advancePickups(&p,PICKUP_END-180);
    assert(p.count==3 && !strcmp(p.queue[0].name,"GemYellow"));
    assert(p.queue[0].age==PICKUP_END-PICKUP_STEP);
    advancePickups(&p,3*PICKUP_STEP);
    assert(!p.count);
    observePickups(&p,before,2);
    assert(p.count==1 && !strcmp(p.queue[0].name,"ColaOpen"));
    p.ready=0; /* Resuming from a book combination. */
    observePickups(&p,key,2);
    assert(p.count==1);
    const char *invalid[]={NULL};
    observePickups(&p,invalid,1);
    assert(!p.count && !p.ready);
    /* The empty inventory is also a valid starting state in the temple. */
    observePickups(&p,NULL,0);
    observePickups(&p,key+1,1);
    assert(p.count==1 && !strcmp(p.queue[0].name,"Key"));
    Pickup k={.x=620,.y=334};
    for (k.age=0;k.age<=PICKUP_END;k.age++) {
        PickupFrame f=pickupFrame(k,1196,63,96);
        assert(f.x>=620 && f.x<=1196 && f.y>=f.radius && f.y<=334);
        assert(f.alpha>=0 && f.alpha<=1 && f.shine>=0 && f.shine<=1);
        if (k.age==225) assert(f.alpha==1 && f.radius>55);
        if (k.age==PICKUP_LAND) assert(f.alpha==0 && f.shine==1 && f.x==1196 && f.y==63);
        if (k.age==PICKUP_END) assert(!f.shine);
    }
}

int main(void) {
    checkPickups();
    ItemDrag drag={6,523,356,0}; /* full can in the sixth slot */
    trackItemDrag(&drag,526,354,6);
    assert(itemRelease(drag,5)==ITEM_CLICK);
    assert(itemRelease(drag,6)==ITEM_CANCEL);
    trackItemDrag(&drag,375,356,6);
    trackItemDrag(&drag,219,356,6);
    trackItemDrag(&drag,219,486,6);
    assert(itemRelease(drag,6)==ITEM_COMBINE);
    assert(itemRelease(drag,-1)==ITEM_CANCEL);
    /* Crossing a slot, then returning or cancelling, does not pick it up. */
    trackItemDrag(&drag,523,356,6);
    assert(itemRelease(drag,5)==ITEM_CANCEL);
    assert(itemRelease((ItemDrag){0},5)==ITEM_CANCEL);
    assert(itemRelease(drag,14)==ITEM_COMBINE);

    InventoryPair attempt={0};
    assert(!inventoryId(&attempt,0,NULL));
    assert(!inventoryId(&attempt,0,""));
    assert(inventoryId(&attempt,0,"ColaFull"));
    assert(inventoryId(&attempt,1,"RustyWasher"));
    assert(inventoryId(&attempt,2,"WoodenBowl"));
    assert(inventoryId(&attempt,3,"ColaOpen"));
    attempt.pending=4;
    unsigned char matched[JB_LIMIT]={0};
    /* Reordering the same objects after a rejected attempt is not success. */
    assert(!newInventoryItem(&attempt,matched,"rustywasher"));
    assert(!newInventoryItem(&attempt,matched,"ColaFull"));
    assert(!newInventoryItem(&attempt,matched,"ColaOpen"));
    assert(!newInventoryItem(&attempt,matched,"WoodenBowl"));
    memset(matched,0,sizeof matched);
    /* Cleaning the washers returns a second empty can as well. */
    assert(newInventoryItem(&attempt,matched,"CleanWasher"));
    assert(!newInventoryItem(&attempt,matched,"ColaOpen"));
    assert(!newInventoryItem(&attempt,matched,"WoodenBowl"));
    assert(newInventoryItem(&attempt,matched,"ColaOpen"));
    return 0;
}
