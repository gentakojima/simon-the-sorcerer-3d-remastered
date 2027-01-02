#include <assert.h>
#include <strings.h>
#define stricmp strcasecmp
enum {JB_LIMIT=512};
#include "recursos/plus/journal_pair.h"

int main(void) {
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
