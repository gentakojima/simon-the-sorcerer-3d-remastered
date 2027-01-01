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
        assert(t.title && *t.title && t.clue && *t.clue && t.answer && *t.answer);
        for (int j=0;j<i;j++) assert(strcmp(t.title,list.topic[j].title));
    }
}
static const char *answer(const char *title) {
    for (int i=0;i<list.count;i++)
        if (strstr(list.topic[i].title,title)) return list.topic[i].answer;
    return NULL;
}
static void expect(const char *title,const char *detail) {
    const char *s=answer(title);
    assert(s && strstr(s,detail));
}

static void chapters(void) {
    reset();refresh();
    assert(answer("Poliganis") && answer("net") && answer("cow"));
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
    assert(answer("treasure hunter") && answer("dig with"));
    FLAG(213)=1;refresh();
    expect("metal detector","Chakara");
    /* The detector can be picked up before taking the warning sign. */
    bits[256]=1;refresh();
    assert(!answer("metal detector") && answer("dig with"));
    items[0]="WoodwormSign";refresh();
    expect("Unearth","detector");
    bits[423]=1;refresh();
    expect("Unearth","sign");
    items[0]="Pole";items[1]="RustyWasher";bits[352]=1;refresh();
    assert(!answer("Unearth") && !answer("dig with"));
    expect("washers","5");
    items[2]="ColaFull";refresh();
    expect("washers","Combine");
    items[1]="CleanWasher";items[2]="ColaOpen";refresh();
    assert(!answer("washers"));
}
static void money(void) {
    reset();
    items[0]="ButterflyNet";items[1]="EmperorJar";refresh();
    assert(!answer("net and"));
    expect("butterflies","pocket");
    bits[422]=1;refresh();expect("butterflies","book");
    bits[284]=1;refresh();expect("butterflies","250");
    items[1]="PeacockJar";refresh();expect("butterflies","sell");
    items[1]="SpecimenJar";refresh();expect("butterflies","net");
    items[2]="CleanWasher";bits[256]=bits[352]=1;
    FLAG(500)=54;refresh();
    assert(answer("butterflies")); /* Registration plus a can. */
    FLAG(500)=55;refresh();
    assert(!answer("butterflies"));
    expect("Enter the contest","50");
    /* With the jar gone, the detector still works in either forest. */
    items[1]="DynamiteJar";bits[454]=1;FLAG(500)=10;refresh();
    assert(!answer("butterflies") && !answer("net and"));
    expect("buried coins","Bridge");
    FLAG(242)=2;refresh();expect("buried coins","ploughed");
    bits[426]=bits[478]=1;refresh();expect("buried coins","hayfield");
    bits[424]=1;refresh();expect("buried coins","hayfield");
    bits[425]=1;FLAG(227)=2;refresh();
    assert(!answer("buried coins"));
}
static void fishing(void) {
    reset();bits[293]=1;refresh();
    expect("Rescue","telescope");
    bits[275]=1;refresh();expect("Rescue","fuse");
    bits[294]=1;refresh();
    assert(!answer("Rescue") && answer("Collect dynamite"));
    bits[357]=1;items[0]="ButterflyNet";items[1]="AdonisJar";refresh();
    assert(!answer("Collect dynamite"));
    expect("hot meal","sell");
    items[1]="SpecimenJar";refresh();expect("hot meal","lens");
    bits[299]=1;refresh();expect("hot meal","empty");
    bits[299]=0;refresh();expect("hot meal","lens"); /* Fuse went out. */
    bits[299]=bits[454]=1;items[1]="DynamiteJar";refresh();
    expect("hot meal","tip");
    bits[299]=0;bits[301]=1;items[1]=NULL;refresh();
    assert(!answer("net and")); /* The jar has been consumed. */
    expect("hot meal","water");
    bits[302]=1;refresh();expect("hot meal","prince");
    bits[298]=1;refresh();
    assert(!answer("hot meal") && !answer("net and"));
}
static void cottage(void) {
    reset();bits[413]=1;refresh();
    /* Reading the recipe before meeting the farmer does not set 343. */
    assert(answer("cow") && !answer("recipe"));
    expect("sleeping needle","spinning");
    FLAG(214)=1;bits[346]=1;refresh();
    assert(!answer("cow") && answer("recipe"));
    expect("sleeping needle","clothes");
    expect("frog sweat","Pick up");
    bits[343]=bits[347]=bits[349]=bits[317]=1;refresh();
    assert(!answer("recipe") && !answer("Enter the contest"));
    expect("temple bell","needle");
    expect("frog sweat","oven");
    expect("kidney beans","bowl");
    bits[244]=bits[350]=bits[338]=1;items[0]="ColaFull";refresh();
    expect("temple bell","Take");
    assert(!answer("frog sweat") && !answer("kidney beans"));
    bits[466]=1;
    /* Each ingredient can be last. A consumed ingredient is no longer
       present in inventory, but Simon must not be sent back for it. */
    bits[359]=bits[361]=1;refresh();expect("Brew","Cola");
    bits[360]=1;items[0]=NULL;bits[359]=0;refresh();expect("Brew","frog");
    bits[359]=1;bits[361]=0;refresh();expect("Brew","beans");
    bits[361]=bits[351]=1;refresh();
    assert(!answer("Brew") && !answer("temple bell"));
    expect("Make butter","farmer");
    bits[321]=1;refresh();expect("Make butter","pull");
    bits[320]=1;refresh();expect("Make butter","slot");
    bits[322]=1;refresh();assert(!answer("Make butter"));
}
static void contest(void) {
    reset();bits[275]=bits[357]=bits[317]=bits[322]=1;
    items[0]="CleanWasher";items[1]="SoulBell";items[2]="WarHammer";refresh();
    expect("Catch a gnome","mushroom");
    bits[378]=1;refresh();expect("Catch a gnome","bell");
    bits[378]=0;refresh();expect("Catch a gnome","mushroom"); /* Escaped. */
    bits[308]=1;items[1]=NULL;refresh();expect("Catch a gnome","hammer");
    bits[310]=1;refresh();expect("Catch a gnome","Lift");
    bits[308]=0;bits[311]=1;items[3]="StunnedGnome";refresh();
    assert(!answer("Catch a gnome") && !answer("Make butter"));
    expect("Build","butter");
    items[3]="GreasedGnome";refresh();expect("Build","dynamite");
    items[4]="GnomeGun";refresh();expect("Build","greased");
    items[3]="LoadedGnomeGun";items[4]=NULL;refresh();
    assert(list.count==1 && answer("Win"));
    bits[341]=1;refresh();expect("Win","your turn");
    bits[341]=0;refresh();expect("Win","re-enter");
}
static void crossing(void) {
    reset();bits[315]=1;refresh();
    assert(!answer("Find the way") && answer("Enter the contest"));
    bits[368]=1;refresh();
    assert(list.count==1 && answer("count"));
    bits[318]=1;refresh();expect("Balance","right");
    FLAG(240)=66;bits[355]=1;refresh(); /* Fall on the very last step. */
    assert(list.count==1 && answer("Balance"));
    FLAG(240)=0;bits[355]=0;refresh();assert(answer("Balance"));
    FLAG(240)=66;refresh();
    assert(list.count==1 && answer("Enter Poliganis"));
    reset();refresh();assert(!answer("Enter Poliganis"));
}
int main(void) {
    chapters();treasure();money();fishing();cottage();contest();crossing();
    return 0;
}
