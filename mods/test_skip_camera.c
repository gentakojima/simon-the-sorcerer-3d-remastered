#include <assert.h>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#include "recursos/plus/skip_camera.h"

int main(void) {
    const char *flight="Z2SUB2CUTSCENE2A", *shot="CS2A_CAMERA01";
    assert(cameraWait(6,flight,shot));
    assert(cameraWait(6,"z2sub2cutscene2a.TXT","cs2a_camera01"));
    /* A tap supplies no camera. The next shot uses the same procedure
       to walk Simon out of the doorway and must keep its full duration. */
    assert(!cameraWait(6,flight,NULL));
    assert(!cameraWait(6,flight,"Z2TEMPLECAM1"));
    assert(!cameraWait(6,flight,"GlidingCam"));
    assert(!cameraWait(6,flight,"CS2A_CAMERA010"));
    assert(!cameraWait(6,NULL,shot));
    assert(!cameraWait(6,"Z2SUB2CUTSCENE2A.txt.bak",shot));
    assert(!cameraWait(5,flight,shot));
    assert(!cameraWait(6,"Z2SUB2EXITTEMPLECUTSCENE","CAMERA03"));
    assert(!cameraWait(6,"Z2PHONEBOXSEQUENCEEXIT",shot));
    assert(cameraWait(6,"Z2V2PLAYPIZZERINA","SIMONPIZZAMAN_PIZZACAM1"));
    assert(cameraWait(6,"Z2V2PIZZABRIDGECROSS","PIZZABRIDGE_BCROSSCAM"));
    assert(cameraWait(6,"Z2V2PIZZAMANANDSIGNPOST","PIZZASIGN_BIKESIGNCAM"));
    assert(!cameraWait(6,"Z2V2PIZZABRIDGECROSS","PIZZASIGN_BIKESIGNCAM"));
    return 0;
}
