/* 065. The game selects complete textures for speech and blinking. Rebuild
   those frames in the same UV space from the two small expression sheets. */
#include <cairo/cairo.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {cairo_surface_t *im; int w,h,stride; const uint32_t *p;} Map;
static Map readMap(const char *file,int w,int h) {
    cairo_surface_t *im=cairo_image_surface_create_from_png(file);
    if (cairo_surface_status(im) || cairo_image_surface_get_width(im)!=w ||
        cairo_image_surface_get_height(im)!=h) {
        fprintf(stderr,"Unexpected source size or unreadable image in %s\n",file);
        exit(1);
    }
    return (Map){im,w,h,cairo_image_surface_get_stride(im)/4,
                 (const uint32_t *)cairo_image_surface_get_data(im)};
}
static double ramp(double x) {return fmin(1,fmax(0,x));}
static uint32_t texel(Map m,double u,double v) {
    int x=(int)(ramp(u)*(m.w-1)+.5),y=(int)(ramp(v)*(m.h-1)+.5);
    return m.p[m.stride*y+x];
}
static int byte(uint32_t c,int channel) {return (c>>channel)&255;}
static uint32_t decal(Map m,uint32_t base,int tile,int col,int row,double u,double v) {
    if (tile<0 || u<0 || u>=1 || v<0 || v>=1 || byte(base,16)<135) return base;
    double x=(tile%col+u)/col,y=(tile/col+v)/row;
    uint32_t src=texel(m,x,y),skin=texel(m,(tile%col+.022)/col,(tile/col+.05)/row);
    /* Feather the flat skin tone of each sheet onto the base, leaving
       the edge of the hair and the nose on the underlying UV map. */
    int diff=0;
    for (int c=0;c<=16;c+=8) {
        int d=abs(byte(src,c)-byte(skin,c));
        if (d>diff) diff=d;
    }
    double weight=ramp((diff-13)/32.)*ramp(40*fmin(fmin(u,1-u),fmin(v,1-v)));
    uint32_t out=0;
    for (int c=0;c<=16;c+=8)
        out|=(uint32_t)(.5+byte(base,c)*(1-weight)+byte(src,c)*weight)<<c;
    return out;
}
static const struct {int record,eye,mouth;} frames[]={
    {5,0,0},{10,1,1},{12,1,0},{13,-1,-1},{17,-1,-1},{26,2,-1},{28,1,2},
    {34,-1,3},{37,3,4},{40,2,-1},{41,1,5},{44,-1,6},{50,4,-1},{57,3,7},
    {58,-1,8},{60,2,6},{61,5,-1},{65,0,9},{69,0,7},{70,3,10},{75,0,11}
};
int main(void) {
    Map neutral=readMap("SimonFace.png",1774,887),base=readMap("SimonHairline.png",1774,887);
    Map eyes=readMap("SimonEyes.png",1448,1086),mouths=readMap("SimonMouths.png",1374,1145);
    FILE *f=fopen("SimonFaces.rgb","wb");
    if (!f) return 1;
    const double origin[]={11.5,10.5,13.8,13.5,14.2,13.7};
    for (size_t i=0;i<sizeof frames/sizeof frames[0];i++) {
        int e=frames[i].eye,m=frames[i].mouth,record=frames[i].record;
        for (int y=0;y<256;y++) {
            uint8_t line[512*3];
            for (int x=0;x<512;x++) {
                int rgb[3]={0};
                for (int j=0;j<4;j++) for (int k=0;k<4;k++) {
                    double u=(x*4+j+.5)/16,v=(y*4+k+.5)/16;
                    double upper=e<0,lower=m<0;
                    double weight=upper+(lower-upper)*ramp((v-32)/8);
                    /* There are two subtly different resting smiles. */
                    double offset=(record==17 || record==40) && v>38 ?
                        .95*ramp((v-38)/4)*ramp((56-v)/7) : 0;
                    uint32_t c=texel(base,u/128,v/64);
                    if (weight>0) {
                        uint32_t f0=texel(neutral,u/128,(v+offset)/64);
                        uint32_t mixed=0;
                        for (int n=0;n<24;n+=8)
                            mixed|=(uint32_t)(.5+byte(f0,n)*weight+byte(c,n)*(1-weight))<<n;
                        c=mixed;
                    }
                    if (e>=0 && v<34 && (v<30 || fabs(u-60)>4))
                        c=decal(eyes,c,e,2,3,(u-36)/48,(v-origin[e])/24);
                    if (m>=0 && v>=37.5)
                        c=decal(mouths,c,m,3,4,(u-44)/32,(v-36.5)/20);
                    for (int n=0;n<3;n++) rgb[n]+=byte(c,16-n*8);
                }
                for (int n=0;n<3;n++) line[3*x+n]=(uint8_t)((rgb[n]+8)/16);
            }
            if (fwrite(line,1,sizeof line,f)!=sizeof line) return 1;
        }
    }
    cairo_surface_destroy(neutral.im);
    cairo_surface_destroy(base.im);
    cairo_surface_destroy(eyes.im);
    cairo_surface_destroy(mouths.im);
    return fclose(f)!=0;
}
