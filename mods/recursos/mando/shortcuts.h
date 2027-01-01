/* The Back button is shared by History and Call the Fairy. Choose on
   the press edge, so releasing the trigger first cannot open the book. */
#include <stdint.h>
enum { PAD_IDLE, PAD_HISTORY, PAD_FAIRY };
typedef struct {
    uint32_t started;
    int down,action;
} PadShortcut;

static int padShortcut(PadShortcut *key,int down,int call,uint32_t now) {
    if (down && !key->down &&
        (call || key->action!=PAD_HISTORY || now-key->started>=500)) {
        key->started=now;
        key->action=call?PAD_FAIRY:PAD_HISTORY;
    }
    key->down=down;
    return now-key->started<100?key->action:PAD_IDLE;
}
