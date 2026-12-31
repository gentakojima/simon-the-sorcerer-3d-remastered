/* Build four alpha masks per language. The game animates each paragraph
   independently and applies its own perspective, lighting and fade. */
#include <cairo/cairo-ft.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "recap.h"

enum { SIDE=1024, SIZE=SIDE*SIDE, PLANES=4 };
static unsigned char masks[PLANES*SIZE];

static cairo_text_extents_t measure(cairo_t *cr,const char *s) {
    cairo_glyph_t *glyphs=NULL;
    int count=0;
    if (cairo_scaled_font_text_to_glyphs(cairo_get_scaled_font(cr),0,0,s,-1,
            &glyphs,&count,NULL,NULL,NULL) || !count) exit(1);
    for (int i=0;i<count;i++) if (!glyphs[i].index) {
        fprintf(stderr,"Missing glyph in %s\n",s);
        exit(1);
    }
    cairo_glyph_free(glyphs);
    cairo_text_extents_t bounds;
    cairo_text_extents(cr,s,&bounds);
    return bounds;
}

static void line(cairo_t *cr,const char *s,double y,double sx,double sy,int bottom) {
    cairo_text_extents_t b=measure(cr,s);
    sx=fmin(sx,954/b.width);
    /* The first two meshes trim the last rows of the source image.
       Check the actual ink extents including ascenders and accents. */
    if (y+sy*b.y_bearing<16 || y+sy*(b.y_bearing+b.height)>bottom-16) {
        fprintf(stderr,"Outside the crawl mesh: %s\n",s);
        exit(1);
    }
    cairo_save(cr);
    cairo_translate(cr,SIDE*.5-sx*(b.width*.5+b.x_bearing),y);
    cairo_scale(cr,sx,sy);
    cairo_move_to(cr,0,0);
    cairo_text_path(cr,s);
    cairo_fill(cr);
    cairo_restore(cr);
}

static void plane(cairo_font_face_t *font,unsigned language,int n) {
    cairo_surface_t *target=cairo_image_surface_create_for_data(
            masks+n*SIZE,CAIRO_FORMAT_A8,SIDE,SIDE,SIDE);
    cairo_t *cr=cairo_create(target);
    cairo_font_options_t *opts=cairo_font_options_create();
    cairo_font_options_set_hint_style(opts,CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_hint_metrics(opts,CAIRO_HINT_METRICS_OFF);
    cairo_set_font_options(cr,opts);
    cairo_font_options_destroy(opts);
    cairo_set_font_face(cr,font);
    cairo_set_font_size(cr,100);
    cairo_set_source_rgba(cr,1,1,1,1);
    if (!n) {
        line(cr,"SIMON THE SORCERER",218,1.05,1.48,721);
        line(cr,editions[language].episodes,404,.84,1.12,721);
        line(cr,editions[language].recap,651,.89,1.12,721);
    } else {
        const char *const *body=editions[language].body[n-1];
        int rows=0;
        double widest=0;
        while (rows<8 && body[rows]) {
            widest=fmax(widest,measure(cr,body[rows]).width);
            rows++;
        }
        /* Use one width per paragraph. Taller letters compensate for
           foreshortening as they recede towards the vanishing point. */
        int bottom=n==1?962:1024;
        double pitch=fmin(138,(bottom-76.)/rows);
        double sx=fmin(.72,950/widest),sy=.83*pitch/100;
        double y=(bottom-(rows-1)*pitch)/2.+sy*30;
        for (int row=0;row<rows;row++)
            line(cr,body[row],y+pitch*row,sx,sy,bottom);
    }
    cairo_surface_flush(target);
    if (cairo_status(cr) || cairo_surface_status(target)) exit(1);
    cairo_destroy(cr);
    cairo_surface_destroy(target);
}

int main(int argc,char **argv) {
    FT_Library library;
    FT_Face face;
    if (argc!=3 || FT_Init_FreeType(&library) || FT_New_Face(library,argv[2],0,&face)) {
        fprintf(stderr,"Expected output folder and DejaVu Sans Condensed Bold TTF\n");
        return 1;
    }
    cairo_font_face_t *font=cairo_ft_font_face_create_for_ft_face(face,FT_LOAD_NO_HINTING);
    if (cairo_font_face_status(font)) return 1;
    for (unsigned i=0;i<sizeof editions/sizeof *editions;i++) {
        memset(masks,0,sizeof masks);
        for (int n=0;n<PLANES;n++) plane(font,i,n);
        char file[4096];
        int n=snprintf(file,sizeof file,"%s/Recap.%s.a8z",argv[1],editions[i].lang);
        if (n<0 || (size_t)n>=sizeof file) return 1;
        uLongf length=compressBound(sizeof masks);
        unsigned char *packed=malloc(length);
        if (!packed || compress2(packed,&length,masks,sizeof masks,9)!=Z_OK) return 1;
        FILE *f=fopen(file,"wb");
        if (!f || fwrite(packed,1,length,f)!=length || fclose(f)) return 1;
        free(packed);
    }
    cairo_font_face_destroy(font);
    cairo_debug_reset_static_data();
    FT_Done_Face(face);
    FT_Done_FreeType(library);
    return 0;
}
