#include <assert.h>
#include "recursos/mando/shortcuts.h"

int main(void) {
    PadShortcut key={0};
    assert(padShortcut(&key,0,0,1)==PAD_IDLE);
    assert(padShortcut(&key,1,1,20)==PAD_FAIRY);
    /* Release the trigger first. Holding View sends just one pulse. */
    assert(padShortcut(&key,1,0,55)==PAD_FAIRY);
    assert(padShortcut(&key,1,0,120)==PAD_IDLE);
    assert(padShortcut(&key,1,1,800)==PAD_IDLE);
    assert(padShortcut(&key,0,0,950)==PAD_IDLE);
    /* View on its own still opens history, even if RT follows. */
    assert(padShortcut(&key,1,0,980)==PAD_HISTORY);
    assert(padShortcut(&key,1,1,990)==PAD_HISTORY);
    assert(padShortcut(&key,0,0,1080)==PAD_IDLE);
    assert(padShortcut(&key,1,0,1250)==PAD_IDLE);
    assert(padShortcut(&key,0,0,1260)==PAD_IDLE);
    assert(padShortcut(&key,1,1,1270)==PAD_FAIRY);
    assert(padShortcut(&key,0,0,1280)==PAD_FAIRY);
    assert(padShortcut(&key,0,0,1380)==PAD_IDLE);
    assert(padShortcut(&key,1,1,UINT32_MAX-40)==PAD_FAIRY);
    assert(padShortcut(&key,0,0,15)==PAD_FAIRY);
    assert(padShortcut(&key,0,0,60)==PAD_IDLE);
    return 0;
}
