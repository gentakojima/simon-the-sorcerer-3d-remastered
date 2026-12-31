/* The wayposts, the original poster and the contest banners share type. */
#ifndef SIMON_SIGN_LETTERING_H
#define SIMON_SIGN_LETTERING_H

#include <cairo/cairo-ft.h>
#include <stdio.h>
#include <stdlib.h>

enum { UNCIAL, BLACKLETTER, CYRILLIC, HANDWRITING, FONTS };
static const char *paths[FONTS]={
    "lettering/uncialantiqua/UncialAntiqua-Regular.ttf",
    "lettering/unifrakturcook/UnifrakturCook-Bold.ttf",
    "lettering/triodion/Triodion-Regular.ttf",
    "lettering/pangolin/Pangolin-Regular.ttf"
};
static cairo_font_face_t *fonts[FONTS];
static FT_UInt uncialG;

/* The open uncial g looks like an s on a foreshortened board. Give it
   a closed bowl and a curved descender in the same 100-unit pen size. */
static void lettering(cairo_t *cr,int face,cairo_glyph_t *glyphs,int count) {
    for (int i=0;i<count;i++) {
        if (face!=UNCIAL || glyphs[i].index!=uncialG) {
            cairo_glyph_path(cr,glyphs+i,1);
            continue;
        }
        cairo_save(cr);
        cairo_translate(cr,glyphs[i].x,glyphs[i].y);
        cairo_move_to(cr,43,-50);
        cairo_curve_to(cr,22,-63,2,-45,2,-25);
        cairo_curve_to(cr,2,-1,25,9,43,-7);
        cairo_curve_to(cr,43,12,25,19,7,6);
        cairo_line_to(cr,4,12);
        cairo_curve_to(cr,22,28,57,20,57,-6);
        cairo_line_to(cr,57,-43);
        cairo_curve_to(cr,57,-48,59,-51,61,-54);
        cairo_line_to(cr,45,-54);
        cairo_close_path(cr);
        cairo_move_to(cr,43,-34);
        cairo_curve_to(cr,44,-21,39,-7,28,-7);
        cairo_curve_to(cr,12,-7,14,-47,31,-47);
        cairo_curve_to(cr,39,-47,43,-42,43,-34);
        cairo_close_path(cr);
        cairo_restore(cr);
    }
}

static cairo_text_extents_t measureLine(cairo_t *cr,int face,const char *label,
                                        cairo_glyph_t **glyphs,int *count) {
    cairo_set_font_face(cr,fonts[face]);
    cairo_set_font_size(cr,100);
    cairo_font_options_t *opts=cairo_font_options_create();
    cairo_font_options_set_hint_metrics(opts,CAIRO_HINT_METRICS_OFF);
    cairo_font_options_set_hint_style(opts,CAIRO_HINT_STYLE_NONE);
    cairo_set_font_options(cr,opts);
    cairo_font_options_destroy(opts);
    if (cairo_scaled_font_text_to_glyphs(cairo_get_scaled_font(cr),0,0,label,-1,
            glyphs,count,NULL,NULL,NULL)!=CAIRO_STATUS_SUCCESS || !*count) exit(1);
    for (int i=0;i<*count;i++) if (!(*glyphs)[i].index) {
        fprintf(stderr,"Missing character for %s in %s\n",label,paths[face]);
        exit(1);
    }
    cairo_text_extents_t bounds;
    cairo_glyph_extents(cr,*glyphs,*count,&bounds);
    if (!bounds.width || !bounds.height) exit(1);
    return bounds;
}

static FT_Library library;
static FT_Face faces[FONTS];

static int loadLettering(void) {
    if (FT_Init_FreeType(&library)) return 1;
    for (int i=0;i<FONTS;i++) {
        if (FT_New_Face(library,paths[i],0,&faces[i])) {
            fprintf(stderr,"Could not load %s\n",paths[i]);
            return 1;
        }
        fonts[i]=cairo_ft_font_face_create_for_ft_face(faces[i],FT_LOAD_NO_HINTING);
        if (cairo_font_face_status(fonts[i])) return 1;
    }
    uncialG=FT_Get_Char_Index(faces[UNCIAL],'g');
    if (!uncialG) return 1;
    return 0;
}

static void freeLettering(void) {
    for (int i=0;i<FONTS;i++) cairo_font_face_destroy(fonts[i]);
    cairo_debug_reset_static_data();
    for (int i=0;i<FONTS;i++) FT_Done_Face(faces[i]);
    FT_Done_FreeType(library);
}
#endif
