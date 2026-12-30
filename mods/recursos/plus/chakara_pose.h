/* Visual samples from the game's throw. The native clip starts and ends
   below the frame. Use a short wind-up and settle at the ready pose. */
#include <math.h>
#define CHAKARA_READY 36165.f
static float chakaraPose(int phase,float sample) {
    if (phase==0 && sample>=35200.f && sample<=36320.f) {
        float t=(sample-35200.f)/1120.f;
        float u=t<.4f?t/.4f:(t-.4f)/.6f;
        u=u*u*(3.f-2.f*u);
        return t<.4f?CHAKARA_READY-90.f*u:36075.f+245.f*u;
    }
    if (phase==3 && sample>=36320.f && sample<=37760.f) {
        float t=(sample-36320.f)/1440.f;
        return 36320.f+155.f*t*(2.f-t);
    }
    return sample;
}
static int chakaraAxes(float *m,const float *eye) {
    for (int i=0;i<12;i++) if (!isfinite(eye[i])) return 0;
    for (int i=0;i<3;i++) {
        m[3*i]=-eye[9+i];m[3*i+1]=-eye[3+i];m[3*i+2]=eye[6+i];
    }
    return 1;
}
