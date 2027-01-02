/* Script transitions relevant to the fairy. No game files are needed. */
#include <assert.h>
#include <string.h>

static int flags[513],bits[2000];
static const char *items[24];
#define FLAG(n) flags[n]
static int hintChapter(void) { return FLAG(198); }
static int hintGroats(void) { return FLAG(500); }
static int hintBit(int n) { return bits[n]; }
static int hintOwn(const char *id) {
    for (unsigned i=0;i<sizeof items/sizeof *items;i++)
        if (items[i] && !strcmp(items[i],id)) return 1;
    return 0;
}
#include "recursos/plus/fairy_hints.h"

static HintList list;
static void reset(void) {
    memset(flags,0,sizeof flags);
    memset(bits,0,sizeof bits);
    memset(items,0,sizeof items);
    FLAG(198)=2;FLAG(242)=1;FLAG(500)=20;
}
static void refresh(void) {
    /* Reuse the same destination, even across a save or chapter change. */
    hintObjectives(&list);
    assert(list.goal && *list.goal);
    assert(list.count>=0 && (unsigned)list.count<=sizeof list.topic/sizeof *list.topic);
    for (int i=0;i<list.count;i++) {
        HintTopic t=list.topic[i];
        assert(t.clue && *t.clue && t.answer && *t.answer);
        assert(t.place==GUIDE_NONE || (t.place>=0 && t.place<GUIDE_STOP_COUNT &&
                                       guideStops[t.place].name));
        for (int j=0;j<i;j++) assert(t.task!=list.topic[j].task);
    }
}
static const HintTopic *topic(HintTask task) {
    for (int i=0;i<list.count;i++)
        if (list.topic[i].task==task) return &list.topic[i];
    return NULL;
}
static void expect(HintTask task,int place,const char *detail) {
    const HintTopic *t=topic(task);
    assert(t && t->place==place && strstr(t->answer,detail));
}

static void chapters(void) {
    reset();refresh();
    assert(topic(TASK_BRIDGE) && topic(TASK_JAR) && topic(TASK_COW));
    /* The forest map also occurs after chapter two. */
    for (int chapter=0;chapter<=6;chapter++) {
        if (chapter==2) continue;
        FLAG(198)=chapter;refresh();
        assert(!list.count && strstr(list.goal,"Chapter Two"));
    }
    FLAG(198)=2;refresh();
    assert(list.count>1);
}
static void treasure(void) {
    reset();refresh();
    assert(topic(TASK_FIELD) && topic(TASK_SIGN));
    assert(strstr(topic(TASK_FIELD)->clue,"waterfall"));
    FLAG(213)=1;refresh();
    assert(strstr(topic(TASK_DETECTOR)->clue,"peach"));
    expect(TASK_DETECTOR,GUIDE_HOLE,"Chakara");
    expect(TASK_DETECTOR,GUIDE_HOLE,"black box");
    /* The detector can be picked up before taking the warning sign. */
    bits[256]=1;refresh();
    assert(!topic(TASK_DETECTOR) && topic(TASK_SIGN));
    items[0]="WoodwormSign";refresh();
    expect(TASK_DIG,GUIDE_STONES,"detector");
    bits[423]=1;refresh();
    expect(TASK_DIG,GUIDE_STONES,"sign");
    items[0]="Pole";items[1]="RustyWasher";bits[352]=1;refresh();
    assert(!topic(TASK_DIG) && !topic(TASK_SIGN));
    expect(TASK_SHINE,GUIDE_TEMPLE,"5");
    items[2]="ColaFull";refresh();
    expect(TASK_SHINE,GUIDE_NONE,"Combine");
    items[1]="CleanWasher";items[2]="ColaOpen";refresh();
    assert(!topic(TASK_SHINE));
}
static void money(void) {
    reset();
    refresh();
    expect(TASK_JOIN,GUIDE_ACRE,"work");
    assert(!strstr(topic(TASK_JOIN)->answer,"detector") && !strstr(topic(TASK_JOIN)->answer,"butterfl"));
    bits[369]=1;refresh();
    expect(TASK_JOIN,GUIDE_DESK,"work");
    /* A conversation or the pickup animation is not an inventory item. */
    FLAG(213)=1;bits[256]=1;refresh();
    assert(!strstr(topic(TASK_JOIN)->answer,"detector"));
    items[0]="MetalDetector";refresh();
    expect(TASK_JOIN,GUIDE_DESK,"detector");
    assert(topic(TASK_JOIN)->answerPlace==GUIDE_RESERVOIR);
    bits[424]=bits[425]=bits[426]=bits[478]=1;refresh();
    assert(!strstr(topic(TASK_JOIN)->answer,"detector"));
    reset();
    items[0]="ButterflyNet";items[1]="EmperorJar";refresh();
    expect(TASK_JOIN,GUIDE_ACRE,"Sell butterflies");
    assert(topic(TASK_JOIN)->answerPlace==GUIDE_COLLECTOR);
    assert(!strstr(topic(TASK_JOIN)->answer,"detector"));
    assert(!topic(TASK_JAR));
    expect(TASK_COINS,GUIDE_BOOK,"pocket");
    bits[422]=1;refresh();expect(TASK_COINS,GUIDE_NONE,"book");
    bits[284]=1;refresh();expect(TASK_COINS,GUIDE_COLLECTOR,"250");
    items[1]="PeacockJar";refresh();expect(TASK_COINS,GUIDE_COLLECTOR,"sell");
    items[1]="SpecimenJar";refresh();expect(TASK_COINS,GUIDE_MEADOW,"net");
    assert(topic(TASK_JOIN)->answerPlace==GUIDE_MEADOW);
    items[2]="CleanWasher";bits[256]=bits[352]=1;
    FLAG(500)=54;refresh();
    assert(topic(TASK_COINS)); /* Registration plus a can. */
    FLAG(500)=55;refresh();
    assert(!topic(TASK_COINS));
    expect(TASK_JOIN,GUIDE_DESK,"50");
    assert(topic(TASK_JOIN)->answerPlace==GUIDE_DESK);
    /* With the jar gone, the detector still works in either forest. */
    items[1]="DynamiteJar";bits[454]=1;FLAG(500)=10;refresh();
    expect(TASK_JOIN,GUIDE_ACRE,"50");
    assert(!strstr(topic(TASK_JOIN)->answer,"butterfl") && !strstr(topic(TASK_JOIN)->answer,"detector"));
    items[3]="MetalDetector";refresh();
    expect(TASK_JOIN,GUIDE_ACRE,"detector");
    assert(!topic(TASK_COINS) && !topic(TASK_JAR));
    expect(TASK_FIND,GUIDE_RESERVOIR,"Bridge");
    FLAG(242)=2;refresh();expect(TASK_FIND,GUIDE_FIELD,"ploughed");
    bits[426]=bits[478]=1;refresh();expect(TASK_FIND,GUIDE_HAY_WEST,"hayfield");
    bits[424]=1;refresh();expect(TASK_FIND,GUIDE_HAY_EAST,"hayfield");
    bits[425]=1;refresh();
    assert(!strstr(topic(TASK_JOIN)->answer,"detector"));
    assert(!topic(TASK_FIND));
    expect(TASK_CASH,GUIDE_ACRE,"Fnar");
    FLAG(205)=1;refresh();expect(TASK_CASH,GUIDE_TEMPLE,"cans");
    FLAG(205)=0;FLAG(227)=2;refresh();assert(!topic(TASK_CASH));
}
static void fishing(void) {
    reset();bits[293]=1;refresh();
    expect(TASK_MINE,GUIDE_TEMPLE,"telescope");
    bits[275]=1;refresh();expect(TASK_MINE,GUIDE_FUSE,"fuse");
    bits[294]=1;refresh();
    assert(!topic(TASK_MINE) && topic(TASK_DYNAMITE));
    bits[357]=1;items[0]="ButterflyNet";items[1]="AdonisJar";refresh();
    assert(!topic(TASK_DYNAMITE));
    expect(TASK_FISH,GUIDE_COLLECTOR,"sell");
    items[1]="SpecimenJar";refresh();expect(TASK_FISH,GUIDE_LADDER,"lens");
    bits[299]=1;refresh();expect(TASK_FISH,GUIDE_NONE,"empty");
    bits[299]=0;refresh();expect(TASK_FISH,GUIDE_LADDER,"lens"); /* Fuse went out. */
    bits[299]=bits[454]=1;items[1]="DynamiteJar";refresh();
    expect(TASK_FISH,GUIDE_LADDER,"tip");
    bits[299]=0;bits[301]=1;items[1]=NULL;refresh();
    assert(!topic(TASK_JAR)); /* The jar has been consumed. */
    expect(TASK_FISH,GUIDE_FISH,"water");
    bits[302]=1;refresh();expect(TASK_FISH,GUIDE_PRINCE,"prince");
    bits[298]=1;refresh();
    assert(!topic(TASK_FISH) && !topic(TASK_JAR));
}
static void cottage(void) {
    reset();bits[413]=1;refresh();
    /* Reading the recipe before meeting the farmer does not set 343. */
    assert(topic(TASK_COW) && !topic(TASK_RECIPE));
    expect(TASK_NEEDLE,GUIDE_COTTAGE,"spinning");
    FLAG(214)=1;bits[346]=1;refresh();
    assert(!topic(TASK_COW) && topic(TASK_RECIPE));
    expect(TASK_NEEDLE,GUIDE_COTTAGE,"outside");
    assert(!topic(TASK_FROG));
    bits[349]=1;refresh();
    expect(TASK_NEEDLE,GUIDE_CLOTHES,"clothes");
    expect(TASK_FROG,GUIDE_COTTAGE,"oven");
    bits[343]=bits[347]=bits[349]=bits[317]=1;refresh();
    assert(!topic(TASK_RECIPE) && !topic(TASK_JOIN));
    expect(TASK_BELL,GUIDE_TEMPLE,"needle");
    expect(TASK_FROG,GUIDE_COTTAGE,"oven");
    expect(TASK_CHILLI,GUIDE_CHILLI,"bowl");
    bits[244]=bits[350]=bits[338]=1;items[0]="ColaFull";refresh();
    expect(TASK_BELL,GUIDE_TEMPLE,"Take");
    assert(!topic(TASK_FROG) && !topic(TASK_CHILLI));
    bits[466]=1;
    /* Each ingredient can be last. A consumed ingredient is no longer
       present in inventory, but Simon must not be sent back for it. */
    bits[359]=bits[361]=1;refresh();expect(TASK_BREW,GUIDE_COTTAGE,"Cola");
    bits[360]=1;items[0]=NULL;bits[359]=0;refresh();expect(TASK_BREW,GUIDE_COTTAGE,"frog");
    bits[359]=1;bits[361]=0;refresh();expect(TASK_BREW,GUIDE_COTTAGE,"beans");
    bits[361]=bits[351]=1;refresh();
    assert(!topic(TASK_BREW) && !topic(TASK_BELL));
    expect(TASK_BUTTER,GUIDE_FARM,"farmer");
    bits[321]=1;refresh();expect(TASK_BUTTER,GUIDE_TEMPLE,"pull");
    bits[320]=1;refresh();expect(TASK_BUTTER,GUIDE_TEMPLE,"slot");
    bits[322]=1;refresh();assert(!topic(TASK_BUTTER));
}
static void contest(void) {
    reset();bits[275]=bits[357]=bits[317]=bits[322]=1;
    items[0]="CleanWasher";items[1]="SoulBell";items[2]="WarHammer";refresh();
    expect(TASK_GNOME,GUIDE_TREE,"mushroom");
    bits[378]=1;refresh();expect(TASK_GNOME,GUIDE_TREE,"bell");
    bits[378]=0;refresh();expect(TASK_GNOME,GUIDE_TREE,"mushroom"); /* Escaped. */
    bits[308]=1;items[1]=NULL;refresh();expect(TASK_GNOME,GUIDE_TREE,"hammer");
    bits[310]=1;refresh();expect(TASK_GNOME,GUIDE_TREE,"Lift");
    bits[308]=0;bits[311]=1;items[3]="StunnedGnome";refresh();
    assert(!topic(TASK_GNOME) && !topic(TASK_BUTTER));
    expect(TASK_GUN,GUIDE_NONE,"butter");
    items[3]="GreasedGnome";refresh();expect(TASK_GUN,GUIDE_NONE,"dynamite");
    items[4]="GnomeGun";refresh();expect(TASK_GUN,GUIDE_NONE,"greased");
    items[3]="LoadedGnomeGun";items[4]=NULL;refresh();
    assert(list.count==1 && topic(TASK_SHOT));
    bits[341]=1;refresh();expect(TASK_SHOT,GUIDE_RANGE,"your turn");
    bits[341]=0;refresh();expect(TASK_SHOT,GUIDE_RANGE,"re-enter");
}
static void crossing(void) {
    reset();bits[315]=1;refresh();
    assert(!topic(TASK_BRIDGE) && topic(TASK_JOIN));
    bits[368]=1;refresh();
    assert(list.count==1);
    expect(TASK_COUNT,GUIDE_COUNT,"trophy");
    bits[315]=0;refresh();expect(TASK_COUNT,GUIDE_BRIDGE,"trophy");
    bits[315]=1;
    bits[318]=1;refresh();expect(TASK_ROPE,GUIDE_ROPE,"right");
    FLAG(240)=66;bits[355]=1;refresh(); /* Fall on the very last step. */
    assert(list.count==1 && topic(TASK_ROPE));
    FLAG(240)=0;bits[355]=0;refresh();assert(topic(TASK_ROPE));
    FLAG(240)=66;refresh();
    assert(list.count==1);
    expect(TASK_GATE,GUIDE_GATE,"Poliganis");
    reset();refresh();assert(!topic(TASK_GATE));
}
int main(void) {
    chapters();treasure();money();fishing();cottage();contest();crossing();
    return 0;
}
