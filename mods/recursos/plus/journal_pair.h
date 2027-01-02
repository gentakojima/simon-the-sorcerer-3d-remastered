/* Combination scripts can free both objects and rebuild the whole list.
   Compare the IDs including multiplicity, never native pointers or slots. */
#include <string.h>

typedef struct {
    int pending,source,target;
    char ids[JB_LIMIT][86]; /* same limit as readItemIcon */
} InventoryPair;
typedef struct {
    int count,indices[JB_LIMIT];
} InventoryProducts;

static int inventoryId(InventoryPair *pair,int index,const char *id) {
    if (!id || !*id || strlen(id)>=sizeof pair->ids[index]) return 0;
    strcpy(pair->ids[index],id);
    return 1;
}

static int newInventoryItem(const InventoryPair *pair,unsigned char *matched,const char *id) {
    for (int i=0;i<pair->pending;i++) {
        if (matched[i] || stricmp(pair->ids[i],id)) continue;
        matched[i]=1;
        return 0;
    }
    return 1;
}

/* Source is one-based. Merely pressing or dragging never changes the
   engine's hand. A cancelled gesture must not count as a click either. */
typedef struct {int source,x,y,moved;} ItemDrag;
static void trackItemDrag(ItemDrag *drag,int x,int y,int threshold) {
    int dx=x-drag->x,dy=y-drag->y;
    if (drag->source && dx*dx+dy*dy>=threshold*threshold) drag->moved=1;
}
enum { ITEM_CANCEL,ITEM_CLICK,ITEM_COMBINE };
static int itemRelease(ItemDrag drag,int target) {
    if (!drag.source || target<0) return ITEM_CANCEL;
    if (target==drag.source-1) return drag.moved?ITEM_CANCEL:ITEM_CLICK;
    return drag.moved?ITEM_COMBINE:ITEM_CANCEL;
}
