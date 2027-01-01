/* 102. Entries on the forest's two outdoor maps. All positions are in
   world space, at Simon's feet. Re-read the active registries on each
   request because the scripts replace them during a crossing or load. */
enum { GUIDE_POLIGANIS, GUIDE_ACRE, GUIDE_PHONE, GUIDE_MAX_GOALS=7 };

static int guideRegistryHas(BYTE *registry,const char *name) {
    if (!registry) return 0;
    BYTE **entry=(BYTE**)(registry+0x2c);
    for (int i=0;entry && i<4096;i++,entry=(BYTE**)entry[1]) {
        const char *part=*entry?*(const char**)(*entry+8):NULL;
        if (part && !stricmp(part,name)) return 1;
    }
    return 0;
}

static int guideLand(void) {
    if (FLAG(512)!=6) return 0;
    /* Flag 242 is also 1 inside the witch's cottage and gnome village.
       Both interiors remove the main floors. The contest keeps GROUNDL5
       and the path by the mine installs its own floor list. */
    BYTE *floor=CAMPO(BYTE*,0x610);
    switch (FLAG(242)) {
        case 1:return guideRegistryHas(floor,"GROUNDL5") ||
                      guideRegistryHas(floor,"DWARFCAVEFLOOR01");
        case 2:return guideRegistryHas(floor,"GROUNDU3")?2:0;
        default:return 0; /* Temple grounds */
    }
}

static int guideTransfer(int land,int destination) {
    if (land==1 && destination==GUIDE_POLIGANIS) return 2;
    if (land==2 && destination==GUIDE_ACRE) return 1;
    return 0;
}

static int guideCityBridge(void) {
    /* On the first visit BRICKBRIDGE01 owns the tightrope puzzle, even
       before Simon can use it. Later visits add a walkable rope bridge. */
    BYTE **entry=(BYTE**)(juego+0x2644);
    for (int i=0;entry && i<4096;i++,entry=(BYTE**)entry[1]) {
        BYTE *node=*entry?*(BYTE**)*entry:NULL;
        const char *name=node?*(const char**)(node+8):NULL;
        if (name && !stricmp(name,"BRICKBRIDGE01")) return 1;
    }
    return 0;
}

static int guidePhoneAvailable(const char *name) {
    /* Same point IDs and status values as travelRead. The church phone
       is underwater until the lake recedes, and the mine can be hidden. */
    BYTE *map=CAMPO(BYTE*,0x2c44);
    if (map) {
        BYTE **points,**end;
        memcpy(&points,map+4,sizeof points);
        memcpy(&end,map+4+sizeof points,sizeof end);
        if (points && (size_t)end>(size_t)points &&
            (size_t)end-(size_t)points<=64*sizeof(*points)) {
            for (;points<end;points++) {
                BYTE *p=*points;
                if (!p || stricmp((const char*)p,name)) continue;
                int status=*(int*)(p+0x28);
                return status==1 || status==3; /* Green or flashing */
            }
        }
    }
    return stricmp(name,"CHURCHISLAND") && stricmp(name,"DWARFCAVE");
}

static int guideGoals(int land,int destination,NavPoint goals[GUIDE_MAX_GOALS]) {
    if (land!=1 && land!=2) return 0;
    if (guideTransfer(land,destination)) {
        /* Aim just beyond the two standing crossings in the original
           NIFs. Their triggers stop Simon and load the other land.
           The third passage requires crawling. On the night visit the
           game blocks both exits and disables the crossing triggers. */
        if (land==1) {
            goals[0]=(NavPoint){-25440,-6910,1031};
            goals[1]=(NavPoint){-13895,-1400,1344};
        } else {
            if (guideRegistryHas(CAMPO(BYTE*,0x608),"Z2V2BIGTUNNELBLOCK")) return 0;
            goals[0]=(NavPoint){-26150,-7560,857};
            goals[1]=(NavPoint){-14366,-1540,1254};
        }
        return 2;
    }
    if (destination==GUIDE_POLIGANIS) {
        /* Stop short of Bumfrey's conversation or the city zone trigger. */
        goals[0]=guideCityBridge()?(NavPoint){20814,21565,3125}:(NavPoint){23034,24644,2917};
        return 1;
    }
    if (destination==GUIDE_ACRE) {
        goals[0]=(NavPoint){-9812,-29450,-111}; /* Inside the contest gate */
        return 1;
    }
    if (destination!=GUIDE_PHONE) return 0;
    /* Z2SETUPPHONEBOXES provides buried model pivots. Stand in front of
       PHONE_bustdoor01, at the terrain height and within its action radius. */
    static const struct { int land; const char *name; NavPoint feet; } booths[]={
        {1,"DIVINGBOARD",    {-1742,-10264,-90}},
        {1,"CHURCHISLAND",   {13113,-11513,-719}},
        {1,"GNOMEVILLAGE",   {-20005,-17143,67}},
        {1,"WITCHCOTTAGE",   {-23938,-30096,-161}},
        {1,"GNOMECONTEST",   {-11453,-30280,-164}},
        {1,"LOWERLANDBRIDGE",{24226,-12104,-6}},
        {1,"DWARFCAVE",      {-29740,-2156,111}},
        {2,"ROLEPLAYERHUT",  {-28544,5186,2055}},
        {2,"FOOLCOW",        {-4550,8494,2084}},
        {2,"TALKINGSIGNPOST",{20092,11720,1967}},
        {2,"WATERGATEHUT",   {14112,-2358,2039}},
        {2,"DWARFBATTLE",    {-14933,12796,2084}},
        {2,"CITYROPEBRIDGE", {19595,21663,3170}}
    };
    int count=0;
    for (size_t i=0;i<sizeof booths/sizeof *booths && count<GUIDE_MAX_GOALS;i++)
        if (booths[i].land==land && guidePhoneAvailable(booths[i].name))
            goals[count++]=booths[i].feet;
    return count;
}
