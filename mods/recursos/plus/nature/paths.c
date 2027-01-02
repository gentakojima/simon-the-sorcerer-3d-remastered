/* The temple path, burnt patch and church island. Work in the same colour
   space and at the same blade size as the Acre Gap meadow. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { SIDE=512, FADE=64, INPUT=SIDE+FADE, ISLAND=1024 };
typedef struct { uint8_t c[3]; } Pixel;
static Pixel paint[3][INPUT*INPUT], swatch[3][SIDE*SIDE], output[ISLAND*ISLAND];
static Pixel grass[32*32], straight[64*64], cross[64*64], end[64*64];
static Pixel patch[32*32], scorch[32*32], island[128*128], rut[64];
static const double tau=6.283185307179586;

static double mix(double a,double b,double t) { return a+(b-a)*t; }
static double ramp(double t) { return t<0?0:t>1?1:t*t*(3-2*t); }
static uint8_t byte(double a) { return a<=0?0:a>=255?255:(uint8_t)(a+.5); }

/* Close both axes in the painted swatches before sampling them at an angle. */
static void wrap(void) {
    for (int n=0;n<3;n++) for (int y=0;y<SIDE;y++) for (int x=0;x<SIDE;x++) {
        int i=x+y*INPUT, dx=x<FADE?SIDE:0, dy=y<FADE?SIDE*INPUT:0;
        double a=ramp(1.-(double)x/FADE), b=ramp(1.-(double)y/FADE);
        const Pixel *p=paint[n]+i;
        for (int c=0;c<3;c++)
            swatch[n][y*SIDE+x].c[c]=byte(mix(mix(p[0].c[c],p[dx].c[c],a),
                                                mix(p[dy].c[c],p[dx+dy].c[c],a),b));
    }
    /* Different sections of the same road meet at different phases. Share
       the worn profile across all three pieces to soften these joins. */
    for (int i=0;i<64;i++) for (int c=0;c<3;c++) {
        int sum=0;
        for (int j=0;j<64;j++) sum+=straight[64*j+i].c[c]+cross[64*i+j].c[c];
        rut[i].c[c]=(sum+64)/128;
    }
}

static double sample(const Pixel *p,int n,double u,double v,int c) {
    double x=u*n-.5, y=v*n-.5;
    int i=floor(x), j=floor(y);
    double a=x-i,b=y-j;
    i&=n-1; j&=n-1;
    int k=(i+1)&(n-1), l=(j+1)&(n-1);
    return mix(mix(p[j*n+i].c[c],p[j*n+k].c[c],a),
               mix(p[l*n+i].c[c],p[l*n+k].c[c],a),b);
}

/* The island covers nearly ten times as much distance per tile. The temple
   tiles share one quiet grass bed across every path and patch boundary. */
static void render(int which) {
    int wide=which==6, n=wide?ISLAND:SIDE;
    const double meanGrass[]={33.5,73.2,1.3}, meanTurf[]={49.9,90.7,18};
    const double meanDirt[]={184.4,136.3,65.1}, green[]={19,65,6};
    for (int j=0;j<n;j++) for (int i=0;i<n;i++) {
        double u=(i+.5)/n,v=(j+.5)/n;
        double x=u, y=v;
        if (wide) {
            x+=.004*sin(tau*(u*5+v*3));
            y+=.004*sin(tau*(v*7-u*2));
        }
        double blade[3], dirt[3], base[3], soil[3];
        double angle=.5+.38*sin(tau*(3*x-y))+.12*cos(tau*(x+6*y));
        for (int c=0;c<3;c++) {
            double g=sample(swatch[0],SIDE,wide?7*x+3*y:x,wide?7*y-3*x:y,c)-meanGrass[c];
            double t=sample(swatch[2],SIDE,wide?2*x-3*y:1-y,wide?3*x+2*y:x,c)-meanTurf[c];
            blade[c]=1.34*mix(g,t,.56);
            double grains=sample(swatch[1],SIDE,wide?6*x-3*y:x,wide?3*x+6*y:y,c);
            double other=sample(swatch[1],SIDE,wide?7*y+x:1-y,wide?7*x-y:x,c);
            dirt[c]=mix(grains,other,wide?angle:.35)-meanDirt[c];
            base[c]=green[c]+.55*(sample(grass,32,u,v,c)-green[c]);
        }
        /* Small tufts interrupt the worn edges instead of exposing the
           original coarse pixel grid. Keep the two road axes in phase. */
        double h=.00066*blade[1], k=.00058*dirt[0];
        double a=u+h,b=v+k,wear=0;
        if (wide) {
            a=x+.35*h; b=y+.35*k;
            for (int c=0;c<3;c++) base[c]=sample(island,128,a,b,c);
            wear=ramp((base[0]-18)/30);
        } else if (which==5) {
            double ash=ramp((74-sample(scorch,32,a,b,1))/48);
            for (int c=0;c<3;c++) base[c]*=1-.77*ash;
            wear=ash*.6;
        } else if (which) {
            /* The crosswise route uses a quarter turn of the straight path.
               The end begins in the same rut, then gives way to grass. */
            if (which==2) {a=v+k; b=1-u-h;}
            for (int c=0;c<3;c++) {
                double path=.5*(sample(straight,64,a,b,c)+sample(cross,64,1-b,a,c));
                double col=a*64-.5;
                int left=floor(col);
                double profile=mix(rut[left&63].c[c],rut[(left+1)&63].c[c],col-left);
                path=mix(path,profile,.46);
                if (which==3) {
                    double stop=sample(end,64,a,fmax(.008,fmin(.992,b)),c);
                    path=mix(path,stop,ramp((v-.27)/.32));
                }
                if (which==4) path=sample(patch,32,a,b,c);
                soil[c]=path;
            }
            double distance=fmin(a,1-a);
            if (which==4) distance=fmin(distance,fmin(b,1-b));
            if (which==3) distance=fmin(distance,1-v);
            wear=ramp((soil[0]-22)/58)*ramp((distance-.053)/.108);
            for (int c=0;c<3;c++) base[c]=mix(base[c],soil[c],wear);
        }
        for (int c=0;c<3;c++) {
            double detail=mix(blade[c],1.2*dirt[c],wear);
            output[j*n+i].c[c]=byte(base[c]+detail);
        }
    }
}

int main(void) {
    if (!fread(paint,sizeof paint,1,stdin) || !fread(grass,sizeof grass,1,stdin) ||
        !fread(straight,sizeof straight,1,stdin) || !fread(cross,sizeof cross,1,stdin) ||
        !fread(end,sizeof end,1,stdin) || !fread(patch,sizeof patch,1,stdin) ||
        !fread(scorch,sizeof scorch,1,stdin) || !fread(island,sizeof island,1,stdin) ||
        getchar()!=EOF) return EXIT_FAILURE;
    wrap();
    const char *names[]={"PathGrass.rgb","PathStraight.rgb","PathCross.rgb","PathEnd.rgb",
                         "PathPatch.rgb","PathScorch.rgb","Island.rgb"};
    for (int i=0;i<7;i++) {
        render(i);
        FILE *out=fopen(names[i],"wb");
        int n=i==6?ISLAND:SIDE;
        if (!out || !fwrite(output,sizeof(Pixel)*n*n,1,out) || fclose(out)) return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
