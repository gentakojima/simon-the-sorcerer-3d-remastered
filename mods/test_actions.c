/* 081. Test the same menu geometry as the renderer and the mouse. */
#include <assert.h>
#include <stddef.h>
#include "recursos/plus/action_layout.h"
#include "recursos/plus/title_input.h"

static void checkTitleInput(void) {
    assert(titleChoice(1,4,0)==TITLE_SETTINGS);
    assert(titleChoice(1,4,1)==TITLE_BOOK);
    assert(titleChoice(TITLE_BOOK,3,0)==TITLE_BOOK);
    assert(titleChoice(TITLE_SETTINGS,3,1)==4);
    assert(titleChoice(2,5,1)==6);
    TitleInput input={.screen=TITLE_ROWS};
    int x=888,y=150;
    titleDown(&input,912,614);
    titleDown(&input,808,135);
    assert(titlePress(input,NULL,TITLE_ROWS,0,&x,&y) && x==912 && y==614);
    assert(!titlePress(input,NULL,TITLE_OFF,1,&x,&y));
    assert(!titlePress(input,NULL,TITLE_CREDITS,1,&x,&y));
    input=(TitleInput){.screen=TITLE_SCENE};
    assert(!titlePress(input,NULL,TITLE_ROWS,1,&x,&y));
    assert(titlePress(input,NULL,TITLE_SCENE,1,&x,&y));
    assert(!titlePress(input,NULL,TITLE_SCENE,0,&x,&y));
    input=(TitleInput){0};
    titleDown(&input,912,614);
    assert(!input.pressed && !titlePress(input,NULL,TITLE_ROWS,1,&x,&y));

    /* A sampled click over Credits is followed by the actual message
       for Settings. Never activate the row the cursor moved to. */
    TitleInput next={0},after={0};
    input.screen=TITLE_ROWS;
    assert(!titlePress(input,&next,TITLE_ROWS,1,&x,&y));
    next.screen=TITLE_ROWS;
    assert(titlePress(next,&after,TITLE_ROWS,0,&x,&y) && x==912 && y==614);
    titleDown(&next,904,777);
    assert(titlePress(next,&after,TITLE_ROWS,1,&x,&y) && x==904 && y==777);
    assert(!after.pressed);
}

int main(void) {
    checkTitleInput();
    assert(!canOfferActions(1,0,0));
    assert(canOfferActions(1,VERB_EXAMINE,0));
    assert(canOfferActions(1,0,1));
    assert(canOfferActions(0,0,0));
    const int screens[][2]={{640,480},{800,600},{1024,768},{1280,720},{1920,1080},
                            {3440,1440},{3840,2160},{5120,1440},{1280,1024}};
    for (size_t s=0;s<sizeof screens/sizeof screens[0];s++) {
        int w=screens[s][0],h=screens[s][1];
        for (int mask=0;mask<8;mask++) {
            for (int x=0;x<=w;x+=w/8) {
                ActionLayout a=verbLayout(w,h,x,h-1,mask|VERB_FAIRY);
                assert(a.count>=1 && a.count<=4 && actionAt(&a,a.count-1)==ACT_FAIRY);
                assert(a.left>=0 && a.left+a.w<=w && a.top>=0 && a.top+a.h<=h);
                assert(actionHit(&a,x,h-1)==-1);
                assert(actionHit(&a,a.left+a.w/2,a.top+a.h-a.pad-1)==ACT_FAIRY);
                a=verbLayout(w,h,x,h/2,mask|VERB_FAIRY);
                assert(actionHit(&a,x,h/2)==-1);
                int fy=a.top+a.pad+(a.count-1)*a.row+a.row/2;
                /* The portrait, text and ruby all select the same action. */
                assert(actionHit(&a,a.left+a.pad+a.row/2,fy)==ACT_FAIRY);
                assert(actionHit(&a,a.left+a.w/2,fy)==ACT_FAIRY);
                assert(actionHit(&a,a.left+a.w-a.pad-a.row/2,fy)==ACT_FAIRY);
                assert(actionHit(&a,a.left+a.w-a.pad,fy)==-1);
            }
        }
        for (int mask=1;mask<8;mask++) {
            ActionLayout a=verbLayout(w,h,w-1,h-1,mask);
            int row=0;
            for (int id=ACT_INTERACT;id<=ACT_USE;id++) if (mask&(1<<id)) {
                assert(actionAt(&a,row)==id);
                assert(actionHit(&a,a.left+a.w/2,a.top+a.pad+row*a.row)==id);
                row++;
            }
            assert(a.count==row && actionAt(&a,-1)==-1 && actionAt(&a,row)==-1);
            assert(actionHit(&a,w-1,h-1)==-1);
            assert(a.top+a.h<=h && a.left+a.w<=w);
        }
        for (int item=0;item<2;item++) for (int view=0;view<2;view++)
            for (int i=0;i<=10;i++) for (int j=0;j<=10;j++) {
                int x=(w-1)*i/10,y=(h-1)*j/10;
                ActionLayout a=actionLayout(w,h,x,y,view,item);
                assert(a.count==2+(!view && item));
                assert(a.first==(view?ACT_LOOK:ACT_INTERACT));
                assert(a.left>=0 && a.left+a.w<=w && a.top>=0 && a.top+a.h<=h);
                assert(actionHit(&a,x,y)==-1);
                int tx=a.left+a.w/2,ty=a.top+a.pad;
                assert(actionHit(&a,a.left,ty)==-1);
                assert(actionHit(&a,a.left+a.w,ty)==-1);
                assert(actionHit(&a,tx,ty-1)==-1);
                assert(actionHit(&a,tx,ty+a.count*a.row)==-1);
                for (int k=0;k<a.count;k++) {
                    int start=ty+k*a.row;
                    assert(actionHit(&a,tx,start)==a.first+k);
                    assert(actionHit(&a,tx,start+a.row-1)==a.first+k);
                }
            }
    }
    return 0;
}
