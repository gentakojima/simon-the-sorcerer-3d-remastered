/* An unsolved puzzle is not necessarily a puzzle Simon knows about.
   Keep the script's full dependency list private. The phone map already
   contains unexplored locations, so it cannot serve as a discovery log. */
#include <stdint.h>
#include <string.h>

typedef struct {
    HintList list;
    const char *subject[HINT_CAPACITY];
    int stop[GUIDE_STOP_COUNT],suggestion[GUIDE_STOP_COUNT];
    int stops,suggestions;
} GuideChoices;

static uint64_t guideVisit(int place) {
    return (unsigned)place<GUIDE_STOP_COUNT?UINT64_C(1)<<place:0;
}

static int guideAcreKnown(void) {
    return hintBit(369) || hintBit(314) || hintBit(317) || hintBit(330) ||
           hintBit(336) || hintBit(337) || hintBit(461) || FLAG(236)>0 || FLAG(227)>0 ||
           FLAG(233)>0 || FLAG(234)>0;
}

static int guideVillageKnown(void) {
    return hintBit(303) || hintBit(304) || hintBit(306) || hintBit(335) || hintBit(331) || hintBit(334);
}

static const char *guideSubject(HintTopic h,uint64_t visited) {
    int there=!!(visited&guideVisit(h.place));
    switch (h.task) {
    case TASK_SIGN:return there?"The warning on the road":hintBit(423)?"The detector":NULL;
    case TASK_BRIDGE:return there?"The broken bridge":NULL;
    case TASK_PARTS:return FLAG(207)>0 || FLAG(210)>0?"The top of the temple":NULL;
    case TASK_FIELD:
        if (there) return "The large hole";
        return FLAG(211)>0?"The cry for help":NULL;
    case TASK_DETECTOR:case TASK_DIG:return "The detector";
    case TASK_SHINE:return "The rusty washers";
    case TASK_JAR:return there || FLAG(216)>0 || hintBit(422)?"The butterfly collector":NULL;
    case TASK_COINS:return "The collector’s offer";
    case TASK_FIND:
        if (hintBit(424) || hintBit(425) || hintBit(426) || hintBit(478)) return "Find buried coins";
        return FLAG(234)>0?"The entry fee":NULL;
    case TASK_CASH:return FLAG(234)>0 || hintBit(317)?"Scrape together a little more money":NULL;
    case TASK_JOIN:
        if (there || guideAcreKnown()) return "The contest at Acre Gap";
        return hintBit(315)?"Win the trophy":NULL;
    case TASK_CHILLI:return "The bowl";
    case TASK_COW:return there?"Daisy’s field":NULL;
    case TASK_CANDY:return there || FLAG(315)>0?"The sweets":NULL;
    case TASK_NEEDLE:
        if (h.place==GUIDE_CLOTHES) return "The hero’s clothes";
        return hintBit(345) || hintBit(346)?"The spinning wheel":"The candy cottage";
    case TASK_BELL:return hintBit(244)?"Borrow the temple bell":"The sleeping needle";
    case TASK_BUTTER:return hintBit(321)?"Daisy at the temple":"The magic beans";
    case TASK_RECIPE:return hintBit(344)?"The spell book":"The farmer’s deal";
    case TASK_FROG:return "The frog";
    case TASK_BREW:return "The recipe";
    case TASK_MINE:
        return (visited&guideVisit(GUIDE_MINE)) || hintBit(473) || FLAG(228)>0 ||
               hintBit(290) || hintBit(291) || hintBit(292) || hintBit(293)?"The cave entrance":NULL;
    case TASK_DYNAMITE:return "The dwarf’s supplies";
    case TASK_FISH:return "The dwarf’s request";
    case TASK_GNOME:
        if (there || guideVillageKnown()) return "The gnome village";
        return hintBit(317)?"The contest rules":NULL;
    case TASK_GUN:
        if (hintBit(332) || hintOwn("GnomeGun")) return "Build the launcher";
        return hintBit(317)?"Win the trophy":NULL;
    case TASK_SHOT:return "Win the trophy";
    case TASK_COUNT:return hintBit(315)?"Give the count his prize":"The trophy";
    case TASK_ROPE:return "Balance on the rope";
    case TASK_GATE:return "Enter Poliganis";
    }
    return NULL;
}

/* Knowing the question does not mean you know its answer. For example
   hearing a shout unlocks a question, but doesn't identify the hole. */
static int guideNamed(int place,uint64_t visited) {
    if (visited&guideVisit(place)) return 1;
    switch (place) {
    case GUIDE_TEMPLE:case GUIDE_COUNT:case GUIDE_ROPE:case GUIDE_GATE:
    case GUIDE_HOLE:case GUIDE_POWDER:case GUIDE_PRINCE:case GUIDE_CLOTHES:
    case GUIDE_FUSE:case GUIDE_FISH:case GUIDE_RANGE:return 1;
    case GUIDE_STONES:return hintBit(423);
    case GUIDE_COLLECTOR:case GUIDE_BOOK:return FLAG(216)>0 || hintBit(422);
    case GUIDE_FARM:return FLAG(214)>0;
    case GUIDE_ACRE:return guideAcreKnown();
    case GUIDE_DESK:return FLAG(234)>0 || hintBit(369) || hintBit(330);
    case GUIDE_CHILLI:return hintBit(317);
    case GUIDE_SWEETS:return FLAG(315)>0;
    case GUIDE_COTTAGE:return hintBit(413);
    case GUIDE_MINE:return hintBit(473) || FLAG(228)>0 || hintBit(290) || hintBit(291) || hintBit(292);
    case GUIDE_TREE:return guideVillageKnown();
    default:return 0;
    }
}

static const char *guideDirection(int place) {
    switch (place) {
    case GUIDE_SIGN:return "I’d follow the road from the temple towards Poliganis. Do try reading the signs for a change.";
    case GUIDE_BRIDGE:return "Take the high road past the waterfall. See how far you get on the way to Poliganis.";
    case GUIDE_TEMPLE:return "Have you been all the way up the pyramid? It’s quite a view.";
    case GUIDE_HUNTER:return "Take a look through the gate near the waterfall. Mind your step.";
    case GUIDE_COLLECTOR:case GUIDE_BOOK:return "Try the little gate off the crossroads by the big tree. Someone over there could use a hand.";
    case GUIDE_MEADOW:return "Try the meadow across the road. And keep your eyes open.";
    case GUIDE_FARM:return "I’d have a word with the locals in the field on the way to the waterfall.";
    case GUIDE_ACRE:case GUIDE_DESK:return "Try the path between the hills near the pink clearing. Sounds like quite a crowd down there.";
    case GUIDE_SWEETS:return "Follow the river to the fence. See anything colourful on the ground?";
    case GUIDE_MINE:return "Follow the shallows around the big rock at the water’s edge. You may get your feet wet. How dreadful.";
    case GUIDE_LADDER:return "Try the beach near the temple. That view might give you an idea.";
    case GUIDE_TREE:return "Take a closer look at the biggest tree by the river. Try looking a bit lower down.";
    case GUIDE_HAY_WEST:case GUIDE_HAY_EAST:case GUIDE_FIELD:case GUIDE_RESERVOIR:
        return "I’d explore the fields and the shore. Take your metal detector with you.";
    case GUIDE_STONES:return "Try the ring of stones near the waterfall.";
    default:return NULL;
    }
}

static void guideOfferPlace(int *places,int *count,int place) {
    for (int i=0;i<*count;i++)
        if (!strcmp(guideStops[place].name,guideStops[places[i]].name)) return;
    places[(*count)++]=place;
}

static void guideChoices(GuideChoices *c,uint64_t visited) {
    *c=(GuideChoices){0};
    HintList all;
    hintObjectives(&all);
    c->list.goal=all.goal;
    if (hintChapter()!=2) {
        c->stop[c->stops++]=GUIDE_POLIGANIS;
        c->stop[c->stops++]=GUIDE_ACRE;
        return;
    }
    for (int i=0;i<all.count;i++) {
        HintTopic h=all.topic[i];
        const char *subject=guideSubject(h,visited);
        if (subject) {
            c->subject[c->list.count]=subject;
            c->list.topic[c->list.count++]=h;
        }
        if (h.place==GUIDE_NONE) continue;
        if (subject && guideNamed(h.place,visited))
            guideOfferPlace(c->stop,&c->stops,h.place);
        else if (guideDirection(h.place))
            guideOfferPlace(c->suggestion,&c->suggestions,h.place);
    }
}
