/* No native UI needed. Exercise the same replies used by pointer and pad. */
#include <assert.h>
#include <string.h>
static int chapter=2,prize;
#define FLAG(n) 0
static int hintOwn(const char *id) {return prize && !strcmp(id,"Trophy");}
static int hintGroats(void) {return 20;}
static int hintChapter(void) {return chapter;}
static int hintBit(int n) {(void)n;return 0;}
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

int main(void) {
    FairyTalk t={.travel=1};
    talkRows(&t,FAIRY_OFFER,1);
    assert(t.count==3 && talkReply(&t,2)==TALK_DONE);
    for (int i=0;i<3;i++) {
        choose(&t,1,FAIRY_DESTINATION);
        assert(t.count==5 && talkReply(&t,1+i)==i);
        choose(&t,4,FAIRY_OFFER);
    }
    t.advice=1;
    talkRows(&t,FAIRY_OFFER,1);
    assert(t.count==4 && talkReply(&t,3)==TALK_DONE);
    choose(&t,2,FAIRY_TASKS);
    assert(t.pages>1);
    int seen=0;
    for (int page=1;page<=t.pages;page++) {
        assert(t.number==page);
        for (int j=1;j<t.count-2;j++) {
            choose(&t,j,FAIRY_CLUE);
            assert(last==t.list.topic[seen].clue && t.task==seen);
            choose(&t,1,FAIRY_ANSWER);
            assert(last==t.list.topic[seen].answer);
            choose(&t,t.count-1,FAIRY_TASKS);
            assert(t.number==page && t.selected==j);
            seen++;
        }
        choose(&t,t.count-2,FAIRY_TASKS);
    }
    assert(seen==t.list.count && t.first==0);
    choose(&t,t.count-1,FAIRY_OFFER);
    assert(t.selected==2);
    /* Outside the forest and with only mod 103, there is no route. */
    t.travel=0;prize=1;
    talkRows(&t,FAIRY_OFFER,1);
    assert(t.count==3);
    choose(&t,1,FAIRY_TASKS);
    assert(t.count==3 && t.pages==1);
    choose(&t,1,FAIRY_CLUE);
    assert(talkReply(&t,2)==TALK_DONE);
    for (chapter=3;chapter<=6;chapter++) {
        talkRows(&t,FAIRY_OFFER,1);
        choose(&t,1,FAIRY_LATER);
        assert(strstr(t.row[0],"Chapter Two") && talkReply(&t,1)==TALK_DONE);
        choose(&t,2,FAIRY_OFFER);
        assert(t.selected==1);
    }
    /* A later return to the forest still permits physical guidance. */
    chapter=4;t.travel=1;
    talkRows(&t,FAIRY_OFFER,1);
    choose(&t,2,FAIRY_LATER);
    choose(&t,2,FAIRY_OFFER);
    choose(&t,1,FAIRY_DESTINATION);
    assert(talkReply(&t,3)==2);
    return 0;
}
