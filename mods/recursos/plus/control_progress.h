/* Read the current save when opening the guide. The title book can still
   have the last game's flags and inventory in memory. */
enum {
    CONTROL_SPRINT   = 1u << 0,
    CONTROL_CROUCH   = 1u << 1,
    CONTROL_CHAKARA  = 1u << 2,
    CONTROL_DETECTOR = 1u << 3,
    CONTROL_LOOK     = 1u << 4,
    CONTROL_FAIRY    = 1u << 5
};

/* The HUD also uses these flags. Never walk the inventory per frame. */
static unsigned tutorialControls(void) {
    /* Z1Temple records each lesson separately. Some later rooms temporarily
       disable running or crawling without undoing what Simon learned. */
    int later=hintChapter()>=2;
    unsigned known=0;
    if (later || hintBit(1008)) known|=CONTROL_SPRINT;
    if (later || hintBit(1010)) known|=CONTROL_LOOK;
    if (later || hintBit(1013)) known|=CONTROL_CROUCH;
    return known;
}

static unsigned controlProgress(int inGame) {
    if (!inGame) return 0;
    unsigned known=tutorialControls();
    if (hintChapter()>=2) known|=CONTROL_FAIRY;
    /* Use the actual inventory (including the hand). The hunter script
       sets bit 256 before Simon receives the detector. */
    if (hintOwn("YoYo")) known|=CONTROL_CHAKARA;
    if (hintOwn("MetalDetector")) known|=CONTROL_DETECTOR;
    return known;
}
