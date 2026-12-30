/* 084. Accept only the named telephone procedures used by the forest
   and city. Other scripts can use the same camera, map or spin effects. */
#include <string.h>
enum { BOOTH_OFF, BOOTH_DOOR, BOOTH_EXIT, BOOTH_SPIN, BOOTH_MAP };
typedef struct { int phase; float fadeStart,applied; } BoothTiming;
static int boothTask(const char *name) {
    static const struct {const char *name; int phase;} procedures[]={
        {"Z2ACTIONPHONEBOX",BOOTH_DOOR},{"Z3ACTIONPHONEBOX",BOOTH_DOOR},
        {"Z2PHONEBOXSEQUENCEENTER",BOOTH_DOOR},{"Z2PHONEBOXSEQUENCEEXIT",BOOTH_EXIT},
        {"Z3_EXITTELEPHONEBOX",BOOTH_DOOR},
        {"Z2CHEESYSIMONSPIN",BOOTH_SPIN},{"Z2CHEESYSIMONSPIN2",BOOTH_SPIN}
    };
    if (!name) return BOOTH_OFF;
    for (unsigned i=0;i<sizeof procedures/sizeof *procedures;i++) {
        size_t n=strlen(procedures[i].name);
        if (!strnicmp(name,procedures[i].name,n) &&
            (!name[n] || !stricmp(name+n,".txt"))) return procedures[i].phase;
    }
    return BOOTH_OFF;
}
static void boothTiming(BoothTiming *b,int phase,float now,float *divisor,
                        float *deadline,short *turn) {
    /* Only undo our own change. A script can set a different time scale. */
    if (b->applied && *divisor==b->applied) *divisor=1.f;
    b->applied=0;
    if (phase!=BOOTH_SPIN || b->phase!=phase) b->fadeStart=0;
    b->phase=phase;
    if (phase==BOOTH_OFF || phase==BOOTH_MAP || *divisor!=1.f) return;
    if (phase==BOOTH_EXIT && deadline && *deadline-now>2.6f*4800.f &&
        *deadline-now<=3.01f*4800.f) {
        /* The first three seconds of the forest exit are solid black. */
        *deadline=now+.5f*4800.f;
    }
    if (phase==BOOTH_SPIN && turn) {
        /* Both scripts start the sound loop and two-second alpha change
           at turn 4 and clean up at turn 10. Only trim repeated turns
           outside that fade. Never jump past either scripted event. */
        if (*turn==1) *turn=3;
        if (*turn==4 && !b->fadeStart) b->fadeStart=now;
        if (*turn>=6 && *turn<9 && b->fadeStart && now-b->fadeStart>=9600.f) *turn=9;
    }
    b->applied=.2f;
    *divisor=b->applied;
}
