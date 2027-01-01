/* Stops use floor coordinates at Simon's feet, not the often buried
   object origins. Approach from the side that enables the interaction.
   The same IDs identify a task, a dialogue choice and a path target. */
#ifndef SIMON_GUIDE_STOPS_H
#define SIMON_GUIDE_STOPS_H
#include "scene_math.h"

enum {
    GUIDE_NONE=-1, GUIDE_POLIGANIS, GUIDE_ACRE, GUIDE_PHONE,
    GUIDE_BRIDGE, GUIDE_COUNT, GUIDE_ROPE, GUIDE_GATE, GUIDE_SIGN,
    GUIDE_TEMPLE, GUIDE_HUNTER, GUIDE_HOLE, GUIDE_STONES,
    GUIDE_COLLECTOR, GUIDE_BOOK, GUIDE_MEADOW, GUIDE_FARM,
    GUIDE_HAY_WEST, GUIDE_HAY_EAST, GUIDE_FIELD, GUIDE_RESERVOIR,
    GUIDE_DESK, GUIDE_CHILLI, GUIDE_RANGE, GUIDE_SWEETS, GUIDE_COTTAGE,
    GUIDE_CLOTHES, GUIDE_MINE, GUIDE_FUSE, GUIDE_POWDER, GUIDE_PRINCE,
    GUIDE_LADDER, GUIDE_FISH, GUIDE_TREE, GUIDE_STOP_COUNT
};
typedef struct {
    const char *name;
    int land;
    NavPoint feet;
    float lookX,lookY;
} GuideStop;

static const GuideStop guideStops[GUIDE_STOP_COUNT]={
    /* The original tour remains available on later visits. The phone
       is always resolved against the active map when the trip begins. */
    [GUIDE_POLIGANIS]={"Poliganis",2,{23034,24644,2917},23212,24620},
    [GUIDE_ACRE]={"Acre Gap",1,{-9812,-29450,-111},-9400,-29450},
    [GUIDE_PHONE]={"The nearest telephone box",0,{0,0,0},0,0},

    [GUIDE_BRIDGE]={"The bridge to Poliganis",2,{20814,21565,3125},20857,21688},
    [GUIDE_COUNT]={"The count at the bridge",2,{20833,21642,3126},21974,24043},
    [GUIDE_ROPE]={"The tightrope",2,{20860,21567,3124},20911,21637},
    [GUIDE_GATE]={"The gates of Poliganis",2,{23034,24644,2917},23212,24620},
    [GUIDE_HUNTER]={"The large hole",2,{13221,11229,2087},13233,11500},
    [GUIDE_HOLE]={"The large hole",2,{13221,11330,2086},13259,11491},
    [GUIDE_STONES]={"The stone circle",2,{1123,12704,2084},1123,12809},
    [GUIDE_COLLECTOR]={"The butterfly collector",2,{-17593,2832,2084},-17598,2916},
    [GUIDE_BOOK]={"The butterfly collector",2,{-17600,3040,2084},-17601,2943},
    [GUIDE_MEADOW]={"The butterfly meadow",2,{-11878,4967,2084},-11878,5500},
    [GUIDE_FARM]={"Daisy’s field",2,{-4858,9254,2084},-4857,9337},
    [GUIDE_HAY_WEST]={"The hayfield by the Lonely Hut",2,{-32923,10428,2084},-32923,10508},
    [GUIDE_HAY_EAST]={"The hayfield by the Lonely Hut",2,{-27937,13646,2084},-27937,13726},
    [GUIDE_FIELD]={"The ploughed field",2,{10802,-1056,2084},10802,-976},

    [GUIDE_RESERVOIR]={"The Pointless Bridge",1,{20268,283,618},20268,363},
    [GUIDE_SIGN]={"The warning sign",1,{-6166,-8361,-27},-6183,-8301},
    [GUIDE_TEMPLE]={"The Temple of Life",1,{1584,-2260,19},1584,-2122},
    [GUIDE_DESK]={"Acre Gap · Registration",1,{-2708,-27956,406},-2738,-27762},
    [GUIDE_CHILLI]={"Acre Gap · Chilli pot",1,{-2608,-28543,406},-2609,-28662},
    [GUIDE_RANGE]={"Acre Gap · Firing range",1,{-3692,-27769,406},-3685,-26406},
    [GUIDE_SWEETS]={"The start of the sweet trail",1,{-23757,-24649,865},-23612,-24649},
    [GUIDE_COTTAGE]={"The candy cottage",1,{-23735,-26932,-160},-23725,-26809},
    [GUIDE_CLOTHES]={"The candy cottage",1,{-23732,-26962,-160},-23757,-27051},
    [GUIDE_MINE]={"The blocked cave",1,{-29241,-724,158},-29173,-584},
    [GUIDE_FUSE]={"The blocked cave",1,{-29253,-708,158},-29280,-609},
    [GUIDE_POWDER]={"The dwarf’s cave",1,{-29100,217,170},-29185,242},
    [GUIDE_PRINCE]={"The dwarf prince",1,{-29684,-1118,136},-29620,-1084},
    [GUIDE_LADDER]={"The diving board",1,{-425,-11900,-195},-442,-11962},
    [GUIDE_FISH]={"The beach",1,{-704,-12498,-235},-718,-12599},
    [GUIDE_TREE]={"The gnomes’ tree",1,{-20675,-17973,111},-20780,-17973}
};
#endif
