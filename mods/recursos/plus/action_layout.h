/* 081. Keep the pointer just outside the first row when opening. A
   simple click leaves the menu open. A drag can pick a row on release. */
enum { ACT_INTERACT, ACT_EXAMINE, ACT_USE, ACT_LOOK, ACT_CROUCH };
typedef struct {
    int left,top,w,h,row,pad,count,first;
} ActionLayout;
static ActionLayout actionLayout(int w,int h,int x,int y,int view,int item) {
    int row=h/19;
    if (row<28) row=28;
    if (row>w/12) row=w/12;
    int pad=(row+6)/8,offset=row/4;
    int width=row*9/2,rows=view || !item?2:3;
    int height=rows*row+2*pad;
    int left=x+offset+width+pad<=w?x+offset:x-width-offset;
    int top=y-pad-row/2;
    if (left<pad) left=pad;
    if (top<pad) top=pad;
    if (top+height+pad>h) top=h-height-pad;
    return (ActionLayout){left,top,width,height,row,pad,rows,view?ACT_LOOK:ACT_INTERACT};
}
static int actionHit(const ActionLayout *a,int x,int y) {
    x-=a->left;
    y-=a->top+a->pad;
    if (x<a->pad || x>=a->w-a->pad || y<0 || y>=a->count*a->row) return -1;
    return a->first+y/a->row;
}
