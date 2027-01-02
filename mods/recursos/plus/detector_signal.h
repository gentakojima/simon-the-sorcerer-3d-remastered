/* 107. Match only the detector's distance checks. Other puzzles share
   their scratch flags. The two halves of the forest even reuse flag 211. */
#include <math.h>
#include <string.h>

typedef struct {
    const char *procedure,*target;
    int sample,cleared;
    float range,found;
} DetectorSite;
static const DetectorSite detectorSites[]={
    {"Z2CHECKTREASUREHOLEDISTANCE","GROUNDU2test13",210,352,4000,130},
    {"Z2CHECKTREASUREPILE1DISTANCE","GROUNDUHUT06",211,424,2000,300},
    {"Z2CHECKTREASUREPILE2DISTANCE","GROUNDUHUT08",212,425,2000,300},
    {"Z2CHECKTREASUREPILE3DISTANCE","poughholetop01",213,426,2000,300},
    {"Z2CHECKTREASUREPILE4DISTANCE","Z2TREASUREFAKETRIG",211,478,2000,300}
};

static const DetectorSite *detectorSite(const char *name) {
    if (!name || strnicmp(name,"Z2CHECKTREASURE",15)) return NULL;
    for (unsigned i=0;i<sizeof detectorSites/sizeof *detectorSites;i++) {
        const DetectorSite *s=detectorSites+i;
        size_t n=strlen(s->procedure);
        if (!strnicmp(name,s->procedure,n) && (!name[n] || !stricmp(name+n,".txt"))) return s;
    }
    return NULL;
}

typedef struct {
    const DetectorSite *site;
    unsigned line;
    float clock,deadline,ping;
} DetectorBeat;
typedef struct {float bars,pulse;} DetectorReading;

static DetectorReading detectorReading(DetectorBeat *beat,const DetectorSite *site,
                                       float distance,float now,unsigned line,float deadline) {
    if (!site || !isfinite(now) || !isfinite(deadline) || !isfinite(distance) || distance<0) {
        *beat=(DetectorBeat){0};
        return (DetectorReading){0};
    }
    /* Each loop plays sound 196, waits the distance in frames, then
       waits another two frames. Only the return to the first wait is
       a ping. Use game time (4800 ticks/sec) so a pause freezes it. */
    if (beat->site!=site || now<beat->clock ||
        (deadline!=beat->deadline && line<=beat->line)) beat->ping=now;
    beat->site=site;
    beat->clock=now;
    beat->line=line;
    beat->deadline=deadline;
    float strength=(site->range-distance)/(site->range-site->found);
    float decay=fmaxf(0,1-(now-beat->ping)/720.f);
    return (DetectorReading){1+6*fminf(1,fmaxf(0,strength)),decay*decay};
}
