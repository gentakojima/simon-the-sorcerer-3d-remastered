/* 101. Wrap the two painted swatches, follow the old worn patches and
   project the resulting meadow back onto the raised contest lawn. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { SIDE=2048, W=1024, TILE=768, FADE=96, PERIOD=TILE-FADE };
typedef struct { uint8_t c[3]; } Pixel;
typedef struct { float x,y,u,v; } Vertex;
typedef struct { float x,y; } Point;
static Pixel source[3][TILE][TILE], wear[128][128], meadow[SIDE][SIDE], lawn[SIDE][W];
static const double turfMean[]={49.9,90.7,18.0};
static Point border[6];
static const double tau=6.283185307179586;

static double mix(double a,double b,double t) { return a+(b-a)*t; }
static double ramp(double t) {return t<0?0:t>1?1:t*t*(3-2*t);}
static uint8_t channel(double v) {return v<0?0:v>255?255:(uint8_t)(v+.5);}

static double sample(const Pixel *p,int n,double x,double y,int c) {
    int i=floor(x),j=floor(y);
    double a=x-i,b=y-j;
    i&=n-1;j&=n-1;
    int k=(i+1)&(n-1),l=(j+1)&(n-1);
    return mix(mix(p[j*n+i].c[c],p[j*n+k].c[c],a),
               mix(p[l*n+i].c[c],p[l*n+k].c[c],a),b);
}

/* Overlap the two ends of each axis, including all four corners. */
static double paint(int material,int x,int y,int c) {
    x=(x%PERIOD+PERIOD)%PERIOD;
    y=(y%PERIOD+PERIOD)%PERIOD;
    Pixel (*swatch)[TILE]=source[material];
    double a=ramp(1.-(double)x/FADE),b=ramp(1.-(double)y/FADE);
    int xx=x<FADE?x+PERIOD:x,yy=y<FADE?y+PERIOD:y;
    return mix(mix(swatch[y][x].c[c],swatch[y][xx].c[c],a),
               mix(swatch[yy][x].c[c],swatch[yy][xx].c[c],a),b);
}

static double brush(int material,double u,double v,int c) {
    double x=u*PERIOD,y=v*PERIOD;
    int i=floor(x),j=floor(y);
    return mix(mix(paint(material,i,j,c),paint(material,i+1,j,c),x-i),
               mix(paint(material,i,j+1,c),paint(material,i+1,j+1,c),x-i),y-j);
}

static void ground(void) {
    /* Integer winding numbers let the two rotations meet across every edge.
       Vary the dominant direction to keep clumps from lining up in rows. */
    const double green[]={19,65,6}, tan[]={180,142,87};
    const double grassMean[]={33.5,73.2,1.3}, soilMean[]={184.4,136.3,65.1};
    for (int j=0;j<SIDE;j++) for (int i=0;i<SIDE;i++) {
        double u=(i+.5)/SIDE,v=(j+.5)/SIDE;
        double a=sin(tau*(u*5+v*2)),b=sin(tau*(u*2-v*7));
        double x=u+.007*b+.0025*sin(tau*(u*11+v*17));
        double y=v+.007*a+.0025*sin(tau*(u*19-v*9));
        double f=ramp(.5+.47*sin(tau*(u*3+v))+.36*b);
        double t=sample(&wear[0][0],128,x*128-.5,y*128-.5,0);
        double blade[3],soil[3];
        for (int c=0;c<3;c++) {
            double g=brush(0,8*x+3*y,8*y-3*x,c)-grassMean[c];
            double turf=brush(2,2*x-4*y,4*x+2*y,c)-turfMean[c];
            blade[c]=green[c]+mix(g,turf,.32+.53*f)*1.48;
            soil[c]=tan[c]+1.56*(brush(1,6*x-3*y,3*x+6*y,c)-soilMean[c]);
        }
        /* Let tufts overhang the dirt and keep the original soft shoulders. */
        double amount=(t-15)/159;
        double ragged=.011*(65-blade[1])+.004*(soil[1]-142);
        double edge=ramp((amount-.04)/.28)*ramp((1-amount)/.26);
        amount=.42*amount+.58*ramp(amount+edge*ragged);
        for (int c=0;c<3;c++)
            meadow[j][i].c[c]=channel(mix(blade[c],soil[c],amount));
    }
}

static double distanceToEdge(double x,double y) {
    double best=1e9;
    for (int i=0;i<6;i++) {
        Point p=border[i],q=border[(i+1)%6];
        double dx=q.x-p.x,dy=q.y-p.y;
        double t=((x-p.x)*dx+(y-p.y)*dy)/(dx*dx+dy*dy);
        t=fmin(1,fmax(0,t));
        best=fmin(best,hypot(x-p.x-t*dx,y-p.y-t*dy));
    }
    return best;
}

/* The ground has an opening under the raised lawn. At the narrowest
   point the two surfaces overlap by just 14 texels. Keep three for
   filtering and finish the transition before the underlying mesh ends. */
static void stripe(int i,int j,double u,double v) {
    double x=i+.5,y=j+.5;
    double mown=ramp((distanceToEdge(x,y)-3)/10);
    double band=tanh(3.2*sin(tau*(x-15)/83.0));
    const double color[]={20,79,6};
    double wind=sin(y/59+x/33)*.035;
    for (int c=0;c<3;c++) {
        double shortGrass=color[c]+.87*(brush(2,x/324.+wind,y/342.-wind,c)-turfMean[c]);
        double base=sample(&meadow[0][0],SIDE,u*SIDE-.5,v*SIDE-.5,c);
        lawn[j][i].c[c]=channel(mix(base,shortGrass*(1+.085*band),mown));
    }
}

static void project(Vertex a,Vertex b,Vertex c) {
    int x0=fmax(0,floor(fmin(a.x,fmin(b.x,c.x)))),x1=fmin(W,ceil(fmax(a.x,fmax(b.x,c.x))));
    int y0=fmax(0,floor(fmin(a.y,fmin(b.y,c.y)))),y1=fmin(SIDE,ceil(fmax(a.y,fmax(b.y,c.y))));
    double bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y,det=bx*cy-cx*by;
    if (fabs(det)<1e-6) return;
    for (int j=y0;j<y1;j++) for (int i=x0;i<x1;i++) {
        double x=i+.5-a.x,y=j+.5-a.y;
        double s=(x*cy-y*cx)/det,t=(y*bx-x*by)/det;
        if (s>=-1e-6 && t>=-1e-6 && s+t<=1.000001)
            stripe(i,j,a.u+s*(b.u-a.u)+t*(c.u-a.u),a.v+s*(b.v-a.v)+t*(c.v-a.v));
    }
}

int main(void) {
    if (!fread(source,sizeof source,1,stdin) || !fread(wear,sizeof wear,1,stdin) ||
        !fread(border,sizeof border,1,stdin)) return 1;
    ground();
    Vertex tri[3];
    while (fread(tri,sizeof tri,1,stdin)) project(tri[0],tri[1],tri[2]);
    for (int y=0;y<SIDE;y++) for (int x=0;x<W;x++)
        if (!lawn[y][x].c[1]) {
            if (distanceToEdge(x+.5,y+.5)<13) return 1;
            stripe(x,y,0,0);
        }
    if (!fwrite(meadow,sizeof meadow,1,stdout) || !fwrite(lawn,sizeof lawn,1,stdout)) return 1;
    return 0;
}
