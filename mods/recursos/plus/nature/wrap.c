/* Blend a narrow overhang into the opposite edge of a painted tile.
   Leave the vertical edges of the bank and standing crop independent. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

static double ramp(int i,int length) {
    if (i>=length) return 0;
    double x=(i+.5)/length;
    return 1-x*x*(3-2*x);
}

int main(int argc,char **argv) {
    if (argc!=4) return 2;
    int w=atoi(argv[1]),h=atoi(argv[2]);
    if (w<16 || h<16 || w>2048 || h>2048) return 2;
    int padx=w/8,pady=atoi(argv[3])?h/8:0;
    int stride=(w+padx)*3;
    size_t size=stride*(h+pady);
    uint8_t *input=malloc(size);
    if (!input || fread(input,1,size,stdin)!=size || getchar()!=EOF) return 1;
    for (int y=0;y<h;y++) {
        const uint8_t *a=input+y*stride,*b=y<pady?a+h*stride:a;
        double v=ramp(y,pady);
        for (int x=0;x<w;x++) {
            double u=ramp(x,padx);
            for (int c=0;c<3;c++) {
                int i=x*3+c,j=x<padx?i+3*w:i;
                double left=(1-v)*a[i]+v*b[i],right=(1-v)*a[j]+v*b[j];
                putchar((int)(left+(right-left)*u+.5));
            }
        }
    }
    free(input);
    return ferror(stdout)!=0;
}
