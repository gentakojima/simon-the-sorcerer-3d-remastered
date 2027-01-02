/* 081. Keep the pointer just outside the first row when opening. A
   simple click leaves the menu open. A drag can pick a row on release. */
enum { ACT_INTERACT, ACT_EXAMINE, ACT_USE, ACT_LOOK, ACT_CROUCH, ACT_FAIRY, ACT_COUNT };
enum { VERB_ACTION=1<<ACT_INTERACT, VERB_EXAMINE=1<<ACT_EXAMINE, VERB_USE=1<<ACT_USE,
       VERB_FAIRY=1<<ACT_FAIRY };
static int canOfferActions(int targeting,int verbs,int nearby) {
    return !targeting || verbs || nearby;
}
typedef struct {
    int left,top,w,h,row,pad,count,first,verbs;
} ActionLayout;
static ActionLayout verbLayout(int w,int h,int x,int y,int verbs) {
    int row=h/18;
    if (row<28) row=28;
    if (row>w/12) row=w/12;
    int pad=(row+4)/7,offset=row/4;
    /* A medallion and a jewelled finial flank the label. Keep the whole
       frame on the same side of the cursor even on a narrow display. */
    int width=row*(verbs&VERB_FAIRY?8:5),rows=0,first=-1;
    if (width>w/2-offset-pad) width=w/2-offset-pad;
    for (int id=ACT_INTERACT;id<ACT_COUNT;id++) if (verbs&(1<<id)) {
        if (first<0) first=id;
        rows++;
    }
    int height=rows*row+2*pad;
    int left=x+offset+width+pad<=w?x+offset:x-width-offset;
    int top=y-pad-row/2;
    if (left<pad) left=pad;
    if (top<pad) top=pad;
    if (top+height+pad>h) top=h-height-pad;
    return (ActionLayout){left,top,width,height,row,pad,rows,first,verbs};
}
static ActionLayout actionLayout(int w,int h,int x,int y,int view,int item) {
    int verbs=view?(1<<ACT_LOOK)|(1<<ACT_CROUCH):VERB_ACTION|VERB_EXAMINE|(item?VERB_USE:0);
    return verbLayout(w,h,x,y,verbs);
}
static int actionAt(const ActionLayout *a,int row) {
    if (row<0 || row>=a->count) return -1;
    for (int id=a->first;id<ACT_COUNT;id++)
        if ((a->verbs&(1<<id)) && !row--) return id;
    return -1;
}
static int actionHit(const ActionLayout *a,int x,int y) {
    x-=a->left;
    y-=a->top+a->pad;
    if (x<a->pad || x>=a->w-a->pad || y<0 || y>=a->count*a->row) return -1;
    return actionAt(a,y/a->row);
}
