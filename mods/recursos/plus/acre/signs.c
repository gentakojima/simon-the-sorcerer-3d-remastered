/* 096. Typeset the competition banners and chalk the five scoreboard states.
   Run from the plus folder with the output directory as the sole argument. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "../lettering/type.h"
#include "labels.h"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
enum { GOLD, ARCH, RED, CHALK };
static const char *out;

static cairo_t *canvas(const char *file, int w, int h) {
    cairo_surface_t *source=cairo_image_surface_create_from_png(file);
    if (cairo_surface_status(source)) {
        fprintf(stderr,"Cannot read %s\n",file);
        exit(1);
    }
    cairo_surface_t *target=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
    cairo_t *c=cairo_create(target);
    cairo_surface_destroy(target);
    cairo_save(c);
    cairo_scale(c,(double)w/cairo_image_surface_get_width(source),
                 (double)h/cairo_image_surface_get_height(source));
    cairo_set_source_surface(c,source,0,0);
    cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BEST);
    cairo_pattern_set_extend(cairo_get_source(c),CAIRO_EXTEND_PAD);
    cairo_paint(c);
    cairo_restore(c);
    cairo_surface_destroy(source);
    cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
    return c;
}

static void save(cairo_t *c, const char *name, const char *lang, int top, int rows, int append) {
    cairo_surface_t *image=cairo_get_target(c);
    if (cairo_status(c) || cairo_surface_status(image)) exit(1);
    int w=cairo_image_surface_get_width(image);
    if (w>1024 || top+rows>cairo_image_surface_get_height(image)) exit(1);
    char file[4096];
    int n=snprintf(file,sizeof file,"%s/%s%s%s.rgb",out,name,lang?".":"",lang?lang:"");
    if (n<0 || (size_t)n>=sizeof file) exit(1);
    FILE *f=fopen(file,append?"ab":"wb");
    if (!f) {perror(file);exit(1);}
    cairo_surface_flush(image);
    const unsigned char *data=cairo_image_surface_get_data(image);
    for (int y=top;y<top+rows;y++) {
        const uint32_t *p=(const uint32_t*)(data+y*cairo_image_surface_get_stride(image));
        unsigned char row[1024*3];
        for (int x=0;x<w;x++) {
            row[3*x]=p[x]>>16;
            row[3*x+1]=p[x]>>8;
            row[3*x+2]=p[x];
        }
        if (fwrite(row,3,w,f)!=(size_t)w) exit(1);
    }
    if (fclose(f)) exit(1);
    cairo_destroy(c);
}

/* Clear the top of the target as seen from the firing line. Bend the
   outlines, including the accents, along the same shallow arc. */
static void arch(cairo_t *c) {
    cairo_save(c);
    cairo_identity_matrix(c);
    cairo_path_t *path=cairo_copy_path(c);
    for (int i=0;i<path->num_data;i+=path->data[i].header.length) {
        for (int j=1;j<path->data[i].header.length;j++) {
            cairo_path_data_t *p=&path->data[i+j];
            double u=(p->point.x-512)/464;
            p->point.y+=68*u*u;
        }
    }
    cairo_new_path(c);
    cairo_append_path(c,path);
    cairo_path_destroy(path);
    cairo_restore(c);
}

static void line(cairo_t *c, int face, const char *s, double x, double y,
                 double w, double h, int style, int left) {
    cairo_save(c);
    cairo_glyph_t *glyphs=NULL;
    int count=0;
    cairo_text_extents_t b=measureLine(c,face,s,&glyphs,&count);
    double sy=h/b.height;
    double sx=fmin(w/b.width,sy*(style==CHALK ? 1.03 : 1.28));
    cairo_translate(c,x,y);
    cairo_scale(c,sx,sy);
    cairo_matrix_t tilt={1,0,style==RED?-.12:style==CHALK?-.08:0,1,0,0};
    cairo_transform(c,&tilt);
    cairo_translate(c,-b.x_bearing-(left?0:b.width*.5),-b.y_bearing-b.height*.5);
    if (style==CHALK) {
        /* Small pen variations, fixed for the same word in every frame. */
        for (int i=0;i<count;i++) glyphs[i].y+=1.8*sin(1.7*i);
    }
    lettering(c,face,glyphs,count);
    cairo_glyph_free(glyphs);
    if (style==ARCH) arch(c);
    if (style==GOLD || style==ARCH) {
        cairo_set_source_rgb(c,.35,.035,.01);
        cairo_set_line_width(c,7.5);
        cairo_stroke_preserve(c);
        cairo_set_source_rgb(c,1,.69,.07);
        cairo_set_line_width(c,3);
        cairo_stroke_preserve(c);
        cairo_set_source_rgb(c,1,.89,.34);
    } else if (style==RED) {
        cairo_set_source_rgb(c,.39,.01,.015);
        cairo_set_line_width(c,6);
        cairo_stroke_preserve(c);
        cairo_set_source_rgb(c,.72,.03,.025);
    } else {
        cairo_set_source_rgba(c,1,.97,.86,.44);
        cairo_set_line_width(c,1.8);
        cairo_stroke_preserve(c);
        cairo_set_source_rgba(c,1,.98,.89,.89);
    }
    cairo_fill(c);
    cairo_restore(c);
}

static void rule(cairo_t *c,double x,double y,double x2,double y2) {
    cairo_move_to(c,x,y);
    cairo_curve_to(c,.7*x+.3*x2+1,.7*y+.3*y2-2,.3*x+.7*x2-1,.3*y+.7*y2+2,x2,y2);
    cairo_stroke(c);
}

/* Preserve the 9 and 8 already on the board. The game supplies Simon's
   choice of entrant by switching textures, with an empty score at right. */
static cairo_t *standings(const char *third) {
    cairo_t *c=canvas("acre/art/Slate.png",1024,512);
    cairo_set_source_rgba(c,1,.96,.81,.62);
    cairo_set_line_width(c,4.2);
    for (int i=0;i<4;i++) rule(c,70,82+i*115,954,83+i*115);
    rule(c,71,82,70,428);
    rule(c,758,80,759,429);
    rule(c,955,82,954,429);
    line(c,HANDWRITING,"Lord Fnah",98,140,632,74,CHALK,1);
    line(c,HANDWRITING,"The Fragmaster",98,255,632,80,CHALK,1);
    line(c,HANDWRITING,"9",857,140,100,75,CHALK,0);
    line(c,HANDWRITING,"8",857,255,100,75,CHALK,0);
    if (third) line(c,HANDWRITING,third,98,370,632,76,CHALK,1);
    return c;
}

int main(int argc, char **argv) {
    if (argc!=2 || loadLettering()) return 1;
    out=argv[1];
    save(standings(NULL),"Standings",NULL,0,512,0);
    for (size_t i=0;i<COUNT(entrants);i++)
        save(standings(entrants[i]),"Entrants",NULL,312,112,i!=0);
    save(standings(spanishAlias),"Alias","es",312,112,0);
    for (size_t i=0;i<COUNT(labels);i++) {
        const char *id=labels[i].id;
        int face=!strcmp(id,"ru")?CYRILLIC:UNCIAL;
        cairo_t *banner=canvas("acre/art/Festival.png",1024,512);
        line(banner,face,labels[i].first,512,166,928,146,GOLD,0);
        line(banner,face,labels[i].second,512,344,928,146,GOLD,0);
        save(banner,"Banner",id,0,512,0);
        banner=canvas("acre/art/Festival.png",1024,512);
        line(banner,face,labels[i].first,512,118,912,98,ARCH,0);
        line(banner,face,labels[i].second,512,243,912,110,ARCH,0);
        save(banner,"Banner",id,0,512,1);
        cairo_t *scores=canvas("acre/art/Scores.png",512,256);
        line(scores,face,labels[i].scores,256,128,442,134,RED,0);
        save(scores,"Scores",id,0,256,0);
        char band[32];
        snprintf(band,sizeof band,"%s.band",id);
        save(standings(labels[i].answer),"Standings",band,312,112,0);
    }
    freeLettering();
    return 0;
}
