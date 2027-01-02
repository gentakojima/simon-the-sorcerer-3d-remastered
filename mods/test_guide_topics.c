/* No native UI needed. Exercise the same replies used by pointer and pad. */
#include <assert.h>
#include <string.h>
static int chapter=2,prize,flags[600],bits[600],cash=20;
#define FLAG(n) flags[n]
static int hintOwn(const char *id) {return prize && !strcmp(id,"Trophy");}
static int hintGroats(void) {return cash;}
static int hintChapter(void) {return chapter;}
static int hintBit(int n) {return bits[n];}
#include "recursos/plus/fairy_hints.h"

static const char *last;
static void guideRemember(const char *speaker,const char *line) {
    assert(!strcmp(speaker,"Simon") || !strcmp(speaker,"Fairy"));
    last=line;
}
#include "recursos/plus/guide_topics.h"

static void choose(FairyTalk *t,int reply,int page) {
    assert(talkReply(t,reply)==TALK_CONTINUE);
    assert(t->page==page && t->selected>0 && t->selected<t->count);
    assert((unsigned)t->count<=sizeof t->row/sizeof *t->row);
    for (int i=0;i<t->count;i++) assert(t->row[i] && *t->row[i]);
}
static int findRow(FairyTalk *t,const char *text) {
    for (int i=1;i<t->count;i++) if (!strcmp(text,t->row[i])) return i;
    return 0;
}
static int hasTask(FairyTalk *t,HintTask task) {
    for (int i=0;i<t->choices.list.count;i++)
        if (t->choices.list.topic[i].task==task) return 1;
    return 0;
}

int main(void) {
    FairyTalk t={.travel=1,.advice=1};
    /* No discovery. Explore without leaking names, even with money. */
    talkOpen(&t,0);
    assert(t.count==4 && !findRow(&t,"What should I do now?"));
    assert(talkReply(&t,0)==TALK_CONTINUE && talkReply(&t,t.count)==TALK_CONTINUE);
    choose(&t,1,FAIRY_DESTINATION);
    assert(t.count==3 && talkReply(&t,1)==GUIDE_PHONE);
    choose(&t,2,FAIRY_OFFER);
    choose(&t,2,FAIRY_EXPLORE);
    assert(talkReply(&t,1)==GUIDE_SIGN && !strstr(t.row[0],"woodworm"));
    choose(&t,2,FAIRY_EXPLORE);
    assert(talkReply(&t,1)==GUIDE_BRIDGE && !strstr(t.row[0],"count"));
    for (int i=1;i<t.choices.suggestions;i++) choose(&t,2,FAIRY_EXPLORE);
    assert(talkReply(&t,1)==GUIDE_SIGN);
    choose(&t,3,FAIRY_OFFER);
    assert(t.selected==2 && talkReply(&t,t.count-1)==TALK_DONE);

    /* Reading a contest notice with the starting purse and no equipment
       must never reveal the detector, net or jar, even in the full answer. */
    talkOpen(&t,guideVisit(GUIDE_ACRE));
    choose(&t,2,FAIRY_TASKS);
    choose(&t,findRow(&t,"The contest at Acre Gap"),FAIRY_CLUE);
    assert(!strstr(t.row[0],"detector"));
    assert(talkReply(&t,2)==GUIDE_ACRE);
    choose(&t,1,FAIRY_ANSWER);
    assert(strstr(t.row[0],"50") && !strstr(t.row[0],"detector") &&
           !strstr(t.row[0],"jar") && !strstr(t.row[0],"butterfl"));
    assert(talkReply(&t,1)==GUIDE_COLLECTOR);
    for (int i=0;i<t.choices.stops;i++) assert(t.choices.stop[i]!=GUIDE_COLLECTOR);

    cash=100;
    talkOpen(&t,guideVisit(GUIDE_SIGN));
    assert(!hasTask(&t,TASK_JOIN) && hasTask(&t,TASK_SIGN));
    bits[312]=1;flags[211]=1;
    talkOpen(&t,0);
    assert(!hasTask(&t,TASK_SIGN) && hasTask(&t,TASK_FIELD));
    assert(!t.choices.stops);
    choose(&t,2,FAIRY_TASKS);
    assert(t.count==3 && findRow(&t,"The cry for help")==1);
    choose(&t,1,FAIRY_CLUE);
    assert(talkReply(&t,2)==GUIDE_HUNTER);
    choose(&t,1,FAIRY_ANSWER);
    assert(talkReply(&t,1)==GUIDE_HUNTER);

    /* Registration, detector, cottage and cave are independent branches. */
    flags[213]=1;flags[234]=2;flags[207]=22;flags[216]=1;
    bits[413]=bits[345]=bits[473]=1;
    talkOpen(&t,0);
    assert(hasTask(&t,TASK_JOIN) && hasTask(&t,TASK_NEEDLE) && hasTask(&t,TASK_MINE));
    assert(!hasTask(&t,TASK_FIELD) && hasTask(&t,TASK_DETECTOR));
    assert(!hasTask(&t,TASK_FROG) && !hasTask(&t,TASK_CANDY));
    choose(&t,1,FAIRY_DESTINATION);
    assert(t.pages>1 && talkReply(&t,1)==GUIDE_DESK);
    for (int page=1;page<=t.pages;page++) {
        assert(t.number==page);
        assert(talkReply(&t,findRow(&t,"The nearest telephone box"))==GUIDE_PHONE);
        choose(&t,findRow(&t,"More places"),FAIRY_DESTINATION);
    }
    choose(&t,t.count-1,FAIRY_OFFER);
    choose(&t,2,FAIRY_TASKS);
    assert(t.pages>1);
    int seen=0;
    for (int page=1;page<=t.pages;page++) {
        assert(t.number==page);
        for (int j=1;j<t.count-2;j++) {
            HintTopic h=t.choices.list.topic[seen];
            choose(&t,j,FAIRY_CLUE);
            assert(last==h.clue && t.task==seen);
            choose(&t,1,FAIRY_ANSWER);
            assert(last==h.answer && talkReply(&t,1)==h.place);
            choose(&t,t.count-1,FAIRY_TASKS);
            assert(t.number==page && t.selected==j);
            seen++;
        }
        choose(&t,t.count-2,FAIRY_TASKS);
    }
    assert(seen==t.choices.list.count && t.first==0);
    choose(&t,t.count-1,FAIRY_OFFER);
    assert(t.selected==2);
    bits[317]=bits[346]=bits[256]=1;
    talkOpen(&t,0);
    assert(!hasTask(&t,TASK_FROG));
    bits[349]=1;
    talkOpen(&t,0);
    assert(!hasTask(&t,TASK_JOIN) && hasTask(&t,TASK_CHILLI));
    assert(hasTask(&t,TASK_FROG) && !hasTask(&t,TASK_DETECTOR));
    for (int i=0;i<t.choices.stops;i++) for (int j=0;j<i;j++)
        assert(strcmp(guideStops[t.choices.stop[i]].name,guideStops[t.choices.stop[j]].name));

    /* Returning to an earlier save must not retain names or questions. */
    memset(bits,0,sizeof bits);memset(flags,0,sizeof flags);
    cash=20;
    bits[315]=bits[256]=bits[423]=1;
    talkOpen(&t,0);
    assert(!t.choices.stops && !hasTask(&t,TASK_FIND));
    choose(&t,2,FAIRY_TASKS);
    assert(!strstr(t.row[0],"Acre Gap") && findRow(&t,"Win the trophy"));
    assert(findRow(&t,"The detector") && !findRow(&t,"The warning on the road"));
    memset(bits,0,sizeof bits);
    t.travel=0;
    talkOpen(&t,0);
    assert(!t.choices.list.count && t.count==3);
    choose(&t,1,FAIRY_EXPLORE);
    assert(!findRow(&t,"Take me there."));
    prize=1;
    talkOpen(&t,0);
    choose(&t,1,FAIRY_TASKS);
    assert(t.count==3 && findRow(&t,"The trophy")==1 && !strstr(t.row[0],"gorge"));
    choose(&t,1,FAIRY_CLUE);
    assert(talkReply(&t,2)==TALK_DONE);
    t.travel=1;t.advice=0;
    bits[318]=1;
    talkOpen(&t,0);
    choose(&t,1,FAIRY_DESTINATION);
    assert(talkReply(&t,1)==GUIDE_ROPE);
    flags[240]=65;
    talkOpen(&t,0);
    choose(&t,1,FAIRY_DESTINATION);
    assert(talkReply(&t,1)==GUIDE_GATE);

    /* Later visits still permit the original three journeys. */
    t.advice=1;
    for (chapter=3;chapter<=6;chapter++) {
        talkOpen(&t,0);
        assert(t.count==4 && !findRow(&t,"Where could I go now?"));
        choose(&t,2,FAIRY_LATER);
        assert(strstr(t.row[0],"Chapter Two") && talkReply(&t,1)==TALK_DONE);
        choose(&t,2,FAIRY_OFFER);
        assert(t.selected==2);
        choose(&t,1,FAIRY_DESTINATION);
        for (int i=0;i<3;i++) assert(talkReply(&t,i+1)==i);
    }
    return 0;
}
