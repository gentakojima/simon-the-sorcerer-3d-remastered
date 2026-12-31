/* Pack the painted sheets in the order used in prologue.py. Keep hair,
   chin, ears and headgear fixed while blinking or moving the jaw. All
   positions below are fractions of one full 2:1 face, prior to wrapping. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RUNT, PRIEST, ADEPT, SAGE, COMPANION };
typedef struct {
    double eyes;      /* 0 is the shut pose. */
    double tilt;      /* Brow movement at the bridge of the nose. */
    double mouth;     /* Positive for speech, negative for compressed teeth. */
    double skew;      /* Lift one corner of the mouth. */
} Pose;
typedef struct {
    const char *name;
    int width, count;
    double eyeY, mouthY, left, top, bottom;
    Pose poses[10];
} Character;

static const Character cast[]={
    [RUNT]={"RuntFace",1024,10,.482,.793,.285,.613,.994,{
        {1,0,0,0}, {1,0,.68,0}, {1,0,1,0}, {1,0,.79,.016},
        {.5,0,0,0}, {0,0,0,0}, {.5,0,-1,.012}, {.5,0,.77,0},
        {.5,0,.90,0}, {.5,0,1,0}}},
    [PRIEST]={"Priest",512,9,.442,.734,.352,.55,.932,{
        {1,0,0,0}, {1,0,.58,.006}, {1,0,.83,0}, {1,0,.58,-.006},
        {.62,.037,0,0}, {.62,.037,.77,0}, {.62,.037,1,0},
        {0,0,0,0}, {1,-.027,0,0}}},
    [ADEPT]={"Adept",512,5,.438,.663,.355,.535,.8,{
        {1,0,0,0}, {1,0,.85,0}, {1,0,1.26,0}, {0,0,0,0}, {.79,.02,0,0}}},
    [SAGE]={"Sage",512,6,.426,.789,.354,.635,.929,{
        {1,0,0,0}, {1,0,.78,0}, {1,0,1.12,0},
        {.58,0,0,0}, {0,0,0,0}, {1,-.023,0,.024}}},
    [COMPANION]={"Companion",512,8,.50,.84,.398,.708,.964,{
        {1,0,0,0}, {1,0,-1,0}, {1,0,-2,0},
        {.78,.026,.55,0}, {.78,.026,.91,0}, {.78,.026,1.31,0},
        {.34,.014,0,0}, {0,0,0,0}}}
};

static unsigned char painted[3][1024*512*3], out[1024*512*3];

static double ramp(double x) {
    double t=fmin(1,fmax(0,x));
    return t*t*(3-2*t);
}

/* Scale around the feature, leaving the edge of its surrounding patch
   pinned to the original texels. This avoids doubling the lips or brows. */
static double stretch(double d,double amount,double radius) {
    double mid=fmin(.65,.65*amount);
    double a=fabs(d)/radius;
    if (a>=1) return d;
    double k=mid/amount;
    double b=a<mid?a/amount:k+(1-k)*(a-mid)/(1-mid);
    return copysign(b*radius,d);
}

static void expression(int actor,const Character *c,Pose p) {
    int w=c->width,h=w/2;
    for (int j=0;j<h;j++) for (int i=0;i<w;i++) {
        double x=(i+.5)/w,y=(j+.5)/h,dx=x-.5;
        int patch=0;
        double v=y,blend=0;
        if (y<c->top) {
            double mid=c->eyeY,limit=actor==RUNT?.297:.19;
            double mask=ramp((.219-fabs(dx))/.035)*ramp((y-limit)/.065)
                       *ramp((c->top-y)/.046);
            int half=actor==RUNT && p.eyes==.5;
            if (p.eyes==0 || half) {
                patch=actor==RUNT && !half?2:1;
                blend=mask;
            } else if (p.eyes!=1 || p.tilt) {
                double d=y-mid-p.tilt*(1-fabs(dx)/.145);
                v=mid+stretch(d,p.eyes,y<mid?.175:c->top-mid);
                blend=mask;
            }
        } else if (y<c->bottom && (p.mouth || p.skew)) {
            double mask=ramp((x-c->left)/.037)*ramp((1-c->left-x)/.037)
                       *ramp((y-c->top)/.038)*ramp((c->bottom-y)/.038);
            patch=p.mouth>0;
            double scale=p.mouth;
            double mid=c->mouthY;
            if (p.mouth<=0) {
                scale=actor==RUNT?.77:1;
                if (actor==COMPANION) {
                    mid=.822+.014*pow(dx/.054,2);
                    scale=1-2*p.mouth;
                }
            }
            double d=y-mid+p.skew*dx/.12;
            v=mid+stretch(d,scale,y<mid?mid-c->top:c->bottom-mid);
            blend=mask;
        }
        int index=3*(j*w+i);
        double row=fmin(h-1,fmax(0,v*h-.5));
        int a=3*((int)row*w+i),b=row<h-1?a+3*w:a;
        double f=row-floor(row);
        for (int k=0;k<3;k++) {
            double sample=(1-f)*painted[patch][a+k]+f*painted[patch][b+k];
            out[index+k]=(unsigned char)lround((1-blend)*painted[0][index+k]+blend*sample);
        }
    }
}

int main(int argc,char **argv) {
    if (argc!=2) return 1;
    for (unsigned actor=0;actor<sizeof cast/sizeof *cast;actor++) {
        const Character *c=cast+actor;
        if (strcmp(c->name,argv[1])) continue;
        size_t size=c->width*c->width/2*3;
        for (int i=0;i<(actor==RUNT?3:2);i++)
            if (fread(painted[i],1,size,stdin)!=size) return 1;
        if (fgetc(stdin)!=EOF || ferror(stdin)) return 1;
        for (int i=0;i<c->count;i++) {
            expression(actor,c,c->poses[i]);
            if (fwrite(out,1,size,stdout)!=size) return 1;
        }
        return fflush(stdout)!=0;
    }
    return 1;
}
