/* Read the live quest state on each question. Nothing here opens the
   book, changes the held object, or persists across a load. */
static int hintChapter(void) {
    /* Data.sim sets the chapter separately from the map. Zone 6 also
       includes the temple in chapter one and the later forest visit. */
    return juego?FLAG(198):0;
}

static int hintGroats(void) {
    return juego?FLAG(500):0;
}

static int hintBit(int n) {
    /* SetBitFlag addresses a separate, low-bit-first bank. The engine
       serializes 250 bytes alongside the 2,000 integer flags. */
    if (!juego || (unsigned)n>=2000u) return 0;
    return (CAMPO(BYTE,0x2388+n/8)>>(n%8))&1;
}

static int hintMatches(const BYTE *item,const char *name) {
    if (!item) return 0;
    const char *id;
    memcpy(&id,item+4,sizeof id);
    return id && !stricmp(id,name);
}

static int hintOwn(const char *name) {
    /* Compare the Pickup IDs used by the scripts, not the translated
       descriptions. A carried object can also be the one in hand. */
    if (!juego || !name || !*name) return 0;
    if (hintMatches(CAMPO(BYTE*,0x28c8),name)) return 1;
    const BYTE *entry=juego+0x26ac;
    for (int i=0;entry && i<512;i++) {
        BYTE *node[2];
        memcpy(node,entry,sizeof node);
        if (!node[0]) break;
        if (hintMatches(node[0],name)) return 1;
        entry=node[1];
    }
    return 0;
}
