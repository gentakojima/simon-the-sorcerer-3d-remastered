/* Mod 022. A click belongs to the title screen state and position at
   button-down, even if the player releases and moves before the next flip. */
enum { TITLE_OFF, TITLE_SCENE, TITLE_ROWS, TITLE_CREDITS };
enum { TITLE_SETTINGS=5, TITLE_BOOK=7 };
enum { TITLE_SAMPLE=1, TITLE_MESSAGE };
typedef struct { int screen,pressed,x,y; } TitleInput;

/* The fifth label opens the journal through the adapter. A pending
   keyboard or controller confirmation must also survive mouse motion. */
static int titleChoice(int current,int row,int click) {
    if (current==TITLE_BOOK || (row+1==TITLE_SETTINGS && click)) return TITLE_BOOK;
    return row+1;
}

static void titleDown(TitleInput *input,int x,int y) {
    if (!input->screen || input->pressed==TITLE_MESSAGE) return;
    input->pressed=TITLE_MESSAGE;
    input->x=x;
    input->y=y;
}
static int titlePress(TitleInput input,TitleInput *next,int screen,int sample,int *x,int *y) {
    if (!screen || screen!=input.screen) return 0;
    if (input.pressed) {
        *x=input.x;*y=input.y;
        return 1;
    }
    if (!sample) return 0;
    if (!next) return 1;
    /* Wine can report a press before dispatching its window message, by
       which time the pointer may be over another row. Allow one message
       pump before using the sample on drivers that omit button events. */
    next->pressed=TITLE_SAMPLE;
    next->x=*x;
    next->y=*y;
    return 0;
}
