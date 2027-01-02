/* One menu for mouse, keyboard and controller. Store the action with
   each visible reply so hiding a question can never redirect a click. */
#include "guide_choices.h"

enum { FAIRY_OFFER, FAIRY_DESTINATION, FAIRY_TASKS, FAIRY_CLUE, FAIRY_ANSWER, FAIRY_LATER,
       FAIRY_EXPLORE, FAIRY_MORE, FAIRY_NEXT, FAIRY_GO, FAIRY_DONE, FAIRY_BACK };
enum { TALK_CONTINUE=-2, TALK_DONE=-1, TASKS_PER_PAGE=4 };
typedef struct {
    int page,selected,travel,advice,first,task,idea,home;
    int count,number,pages;
    const char *row[1+TASKS_PER_PAGE+3];
    struct { int action,value; } reply[1+TASKS_PER_PAGE+3];
    GuideChoices choices;
} FairyTalk;

static void talkAdd(FairyTalk *t,const char *label,int action,int value) {
    t->row[t->count]=label;
    t->reply[t->count].action=action;
    t->reply[t->count++].value=value;
}

static void talkRows(FairyTalk *t,int page,int select) {
    GuideChoices *c=&t->choices;
    t->page=page;
    t->number=t->pages=0;
    t->count=1;
    t->selected=select;
    switch (page) {
    case FAIRY_OFFER:
        t->row[0]=t->travel?"Lost, Simon? Shall I show you the way?":"What do you need, Simon?";
        if (t->travel) talkAdd(t,"Yes, I could use a guide.",FAIRY_DESTINATION,0);
        if (t->advice && (c->list.count || !c->suggestions))
            talkAdd(t,"What should I do now?",c->list.count?FAIRY_TASKS:FAIRY_LATER,0);
        if (c->suggestions) talkAdd(t,"Where could I go now?",FAIRY_EXPLORE,0);
        talkAdd(t,"No, thanks. I’m fine.",FAIRY_DONE,0);
        return;
    case FAIRY_DESTINATION:
    case FAIRY_TASKS: {
        int travel=page==FAIRY_DESTINATION;
        int total=travel?c->stops:c->list.count;
        t->row[0]=travel?"Where shall I take you?":c->list.goal;
        t->number=1+t->first/TASKS_PER_PAGE;
        t->pages=(total+TASKS_PER_PAGE-1)/TASKS_PER_PAGE;
        for (int i=t->first;i<total && i<t->first+TASKS_PER_PAGE;i++) {
            if (travel) talkAdd(t,guideStops[c->stop[i]].name,FAIRY_GO,c->stop[i]);
            else talkAdd(t,c->subject[i],FAIRY_CLUE,i);
        }
        if (travel) talkAdd(t,guideStops[GUIDE_PHONE].name,FAIRY_GO,GUIDE_PHONE);
        if (t->pages>1) talkAdd(t,travel?"More places":"More objectives",FAIRY_MORE,0);
        break;
    }
    case FAIRY_EXPLORE: {
        int place=c->suggestion[t->idea];
        t->row[0]=guideDirection(place);
        if (t->travel) talkAdd(t,"Take me there.",FAIRY_GO,place);
        if (c->suggestions>1) talkAdd(t,"Any other ideas?",FAIRY_NEXT,0);
        break;
    }
    case FAIRY_CLUE:
    case FAIRY_ANSWER: {
        HintTopic h=c->list.topic[t->task];
        t->row[0]=page==FAIRY_CLUE?h.clue:h.answer;
        if (page==FAIRY_CLUE) talkAdd(t,"Tell me exactly what to do.",FAIRY_ANSWER,0);
        int place=page==FAIRY_CLUE?h.place:h.answerPlace;
        if (t->travel && place!=GUIDE_NONE) talkAdd(t,"Take me there.",FAIRY_GO,place);
        talkAdd(t,"That’s all, thanks.",FAIRY_DONE,0);
        break;
    }
    case FAIRY_LATER:
        t->row[0]=c->list.goal;
        talkAdd(t,"That’s all, thanks.",FAIRY_DONE,0);
        break;
    }
    talkAdd(t,"Back",FAIRY_BACK,0);
}

static void talkOpen(FairyTalk *t,uint64_t visited) {
    guideChoices(&t->choices,visited);
    t->first=t->idea=0;
    talkRows(t,FAIRY_OFFER,1);
}

static int talkReply(FairyTalk *t,int reply) {
    if (reply<1 || reply>=t->count) return TALK_CONTINUE;
    int action=t->reply[reply].action,value=t->reply[reply].value;
    if (action==FAIRY_BACK) {
        if (t->page==FAIRY_CLUE || t->page==FAIRY_ANSWER)
            talkRows(t,FAIRY_TASKS,t->task-t->first+1);
        else talkRows(t,FAIRY_OFFER,t->home);
        return TALK_CONTINUE;
    }
    guideRemember("Simon",t->row[reply]);
    if (t->page==FAIRY_OFFER) {t->home=reply;t->first=0;}
    switch (action) {
    case FAIRY_DONE:return TALK_DONE;
    case FAIRY_GO:return value;
    case FAIRY_MORE:
        t->first=t->number==t->pages?0:t->first+TASKS_PER_PAGE;
        talkRows(t,t->page,1);
        return TALK_CONTINUE;
    case FAIRY_NEXT:
        t->idea=(t->idea+1)%t->choices.suggestions;
        talkRows(t,FAIRY_EXPLORE,1);
        break;
    default:
        if (action==FAIRY_CLUE) t->task=value;
        talkRows(t,action,1);
        break;
    }
    guideRemember("Fairy",t->row[0]);
    return TALK_CONTINUE;
}
