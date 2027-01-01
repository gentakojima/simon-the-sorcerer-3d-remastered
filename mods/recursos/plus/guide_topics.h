/* One menu model for mouse, keyboard and controller. Page navigation
   never chooses a route. Only an explicit destination starts a walk. */
enum { FAIRY_OFFER, FAIRY_DESTINATION, FAIRY_TASKS, FAIRY_CLUE, FAIRY_ANSWER, FAIRY_LATER };
enum { TALK_CONTINUE=-2, TALK_DONE=-1, TASKS_PER_PAGE=4 };
typedef struct {
    int page,selected,travel,advice,first,task;
    int count,number,pages;
    const char *row[1+TASKS_PER_PAGE+2];
    HintList list;
} FairyTalk;

static void talkRows(FairyTalk *t,int page,int select) {
    t->page=page;
    t->number=t->pages=0;
    int n=0;
    const char *done="That’s all, thanks.";
    switch (page) {
    case FAIRY_OFFER:
        t->row[n++]=t->travel?"Lost, Simon? Shall I show you the way?":"What do you need, Simon?";
        if (t->travel) t->row[n++]="Yes, I could use a guide.";
        if (t->advice) t->row[n++]="What should I do now?";
        t->row[n++]="No, thanks. I’m fine.";
        break;
    case FAIRY_DESTINATION:
        t->row[n++]="Where shall I take you?";
        t->row[n++]="Poliganis";
        t->row[n++]="Acre Gap";
        t->row[n++]="The nearest telephone box";
        t->row[n++]="Back";
        break;
    case FAIRY_TASKS:
        t->row[n++]=t->list.goal;
        t->number=1+t->first/TASKS_PER_PAGE;
        t->pages=(t->list.count+TASKS_PER_PAGE-1)/TASKS_PER_PAGE;
        for (int i=t->first;i<t->list.count && i<t->first+TASKS_PER_PAGE;i++)
            t->row[n++]=t->list.topic[i].title;
        if (t->pages>1) t->row[n++]="More objectives";
        t->row[n++]="Back";
        break;
    case FAIRY_CLUE:
    case FAIRY_ANSWER:
        t->row[n++]=page==FAIRY_CLUE?t->list.topic[t->task].clue:t->list.topic[t->task].answer;
        if (page==FAIRY_CLUE) t->row[n++]="Tell me exactly what to do.";
        t->row[n++]=done;
        t->row[n++]="Back";
        break;
    case FAIRY_LATER:
        t->row[n++]=t->list.goal;
        t->row[n++]=done;
        t->row[n++]="Back";
        break;
    }
    t->selected=select;
    t->count=n;
}

static int talkReply(FairyTalk *t,int reply) {
    if (reply<1 || reply>=t->count) return TALK_CONTINUE;
    int back=reply==t->count-1;
    if (!back || t->page==FAIRY_OFFER) guideRemember("Simon",t->row[reply]);
    switch (t->page) {
    case FAIRY_OFFER:
        if (back) return TALK_DONE;
        if (t->travel && reply==1) talkRows(t,FAIRY_DESTINATION,1);
        else {
            hintObjectives(&t->list);
            t->first=0;
            talkRows(t,t->list.count?FAIRY_TASKS:FAIRY_LATER,1);
        }
        break;
    case FAIRY_DESTINATION:
        if (!back) return reply-1;
        talkRows(t,FAIRY_OFFER,1);
        break;
    case FAIRY_TASKS:
        if (back) talkRows(t,FAIRY_OFFER,t->travel+1);
        else if (t->pages>1 && reply==t->count-2) {
            t->first=t->number==t->pages?0:t->first+TASKS_PER_PAGE;
            talkRows(t,FAIRY_TASKS,1);
            return TALK_CONTINUE;
        } else {
            t->task=t->first+reply-1;
            talkRows(t,FAIRY_CLUE,1);
        }
        break;
    case FAIRY_LATER:
        if (!back) return TALK_DONE;
        talkRows(t,FAIRY_OFFER,t->travel+1);
        break;
    case FAIRY_CLUE:
    case FAIRY_ANSWER:
        if (back) talkRows(t,FAIRY_TASKS,t->task-t->first+1);
        else if (t->page==FAIRY_CLUE && reply==1) talkRows(t,FAIRY_ANSWER,1);
        else return TALK_DONE;
        break;
    }
    if (!back) guideRemember("Fairy",t->row[0]);
    return TALK_CONTINUE;
}
