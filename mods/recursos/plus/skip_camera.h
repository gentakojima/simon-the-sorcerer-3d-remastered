/* Mod 025. A child procedure can own a long camera move before anyone
   speaks. Match both the procedure and the shot. For example, after the
   700-frame flyby the same procedure switches to Z2TEMPLECAM1 and holds
   Up for 50 frames to clear the doorway. That wait must run in real time. */
#include <string.h>
static int cameraWait(int zone,const char *procedure,const char *camera) {
    static const struct { const char *procedure,*camera; } shots[]={
        {"Z2SUB2CUTSCENE2A",       "CS2A_CAMERA01"},
        {"Z2V2PLAYPIZZERINA",     "SIMONPIZZAMAN_PIZZACAM1"},
        {"Z2V2PIZZABRIDGECROSS",  "PIZZABRIDGE_BCROSSCAM"},
        {"Z2V2PIZZAMANANDSIGNPOST","PIZZASIGN_BIKESIGNCAM"}
    };
    if (zone!=6 || !procedure || !camera) return 0;
    for (size_t i=0;i<sizeof shots/sizeof *shots;i++) {
        size_t n=strlen(shots[i].procedure);
        if (!strnicmp(procedure,shots[i].procedure,n) &&
            (!procedure[n] || !stricmp(procedure+n,".txt")))
            return !stricmp(camera,shots[i].camera);
    }
    return 0;
}
