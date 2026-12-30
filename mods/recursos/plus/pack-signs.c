/* 071. Letters are set separately from the grain so that every language
   has the same board, a readable cap height and generous space at the tip. */
#include <cairo/cairo.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *id,*grove,*temple,*lake,*city,*welcome;
} Directions;
static const Directions directions[]={
    {"en","ACRE GAP","TEMPLE OF LIFE","LAKE WETTLAYKE","POLIGANIS","Welcome to"},
    {"de","ACKERDEEL","TEMPEL DES LEBENS","WETTLAYKE-SEE","POLIGANIS","Willkommen in"},
    {"fr","ACRE GAP","TEMPLE DE LA VIE","LAC WETTLAYKE","POLIGANIS","Bienvenue à"},
    {"it","ACRE GAP","TEMPIO DELLA VITA","LAGO WETTLAYKE","POLIGANIS","Benvenuti ad"},
    {"es","ARBOLEDA","TEMPLO DE LA VIDA","LAGO WETTLAYKE","POLIGANIS","Bienvenidos a"},
    {"pl","ACRE GAP","ŚWIĄTYNIA ŻYCIA","JEZIORO WETTLAYKE","POLIGANIS","Witamy w"},
    {"ru","ЭЙКР-ГЭП","ХРАМ ЖИЗНИ","ОЗЕРО ВЕТТЛЕЙК","ПОЛИГАНИС","Добро пожаловать в"}
};
static void inscription(cairo_t *cr,const char *label,int x,int y,int w,int h,int accent) {
    cairo_save(cr);
    cairo_select_font_face(cr,accent ? "DejaVu Serif":"DejaVu Sans",
                           accent ? CAIRO_FONT_SLANT_ITALIC:CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr,96);
    cairo_text_extents_t bounds;
    cairo_text_extents(cr,label,&bounds);
    if (!bounds.width || !bounds.height) exit(1);
    cairo_translate(cr,x-w*.5,y-h*.5);
    cairo_scale(cr,w/bounds.width,h/bounds.height);
    cairo_move_to(cr,-bounds.x_bearing,-bounds.y_bearing);
    cairo_text_path(cr,label);
    cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
    cairo_set_source_rgba(cr,1,.92,.62,.9);
    cairo_set_line_width(cr,7);
    cairo_stroke_preserve(cr);
    cairo_set_source_rgb(cr,accent?.45:.06,.025,.008);
    cairo_fill(cr);
    cairo_restore(cr);
}
/* The route is a puzzle clue. Keep both groups of angular glyphs on
   the original board, with no translation in any language. */
static void glyphs(cairo_t *cr) {
    /* Each path is a series of points on a 3 by 5 grid. */
    static const char *runes[]={"d174","c015e","d1708","d172","d4160",
                                "6a174","d76c1","d1b3","dc50","e20cd","c10d"};
    for (int i=0;i<11;i++) {
        const char *s=runes[i];
        for (int j=0;s[j];j++) {
            int k=s[j]<='9'?s[j]-'0':s[j]-'a'+10;
            double x=68+31*i+(i>=5?45:0)+(k%3)*10,y=81+(k/3)*22;
            if (j) cairo_line_to(cr,x,y);
            else cairo_move_to(cr,x,y);
        }
    }
    cairo_set_line_join(cr,CAIRO_LINE_JOIN_BEVEL);
    cairo_set_line_cap(cr,CAIRO_LINE_CAP_SQUARE);
    cairo_set_source_rgba(cr,1,.92,.62,.9);
    cairo_set_line_width(cr,10);
    cairo_stroke_preserve(cr);
    cairo_set_source_rgb(cr,.08,.037,.015);
    cairo_set_line_width(cr,7);
    cairo_stroke(cr);
}
static void writeMap(FILE *out,cairo_surface_t *im) {
    cairo_surface_flush(im);
    const unsigned char *p=cairo_image_surface_get_data(im);
    for (int y=0;y<256;y++) {
        const uint32_t *r=(const uint32_t*)(p+y*cairo_image_surface_get_stride(im));
        unsigned char rgb[512*3];
        for (int x=0;x<512;x++) {
            rgb[3*x]=r[x]>>16;rgb[3*x+1]=r[x]>>8;rgb[3*x+2]=r[x];
        }
        if (fwrite(rgb,1,sizeof rgb,out)!=sizeof rgb) exit(1);
    }
}
static void board(cairo_surface_t *wood,cairo_surface_t *im,const Directions *d,int n) {
    cairo_t *cr=cairo_create(im);
    cairo_save(cr);
    cairo_scale(cr,512./cairo_image_surface_get_width(wood),256./cairo_image_surface_get_height(wood));
    cairo_set_source_surface(cr,wood,0,0);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BEST);
    cairo_pattern_set_extend(cairo_get_source(cr),CAIRO_EXTEND_PAD);
    cairo_paint(cr);
    cairo_restore(cr);
    switch(n) {
        case 0: inscription(cr,d->grove,252,128,366,97,0);break;
        case 1: inscription(cr,d->temple,252,128,403,85,0);break;
        case 2: inscription(cr,d->lake,252,128,403,85,0);break;
        case 3: glyphs(cr);break;
        case 4: inscription(cr,d->city,252,128,382,95,0);break;
        case 5:
            cairo_set_source_rgba(cr,1,.98,.85,.67);
            cairo_paint(cr);
            inscription(cr,d->welcome,256,75,343,39,1);
            inscription(cr,d->grove,256,162,414,82,0);
            break;
    }
    if (cairo_status(cr)) exit(1);
    cairo_destroy(cr);
}
int main(void) {
    cairo_surface_t *wood=cairo_image_surface_create_from_png("Wayboard.png");
    cairo_surface_t *im=cairo_image_surface_create(CAIRO_FORMAT_RGB24,512,256);
    if (cairo_surface_status(wood) || cairo_surface_status(im)) return 1;
    for (size_t i=0;i<sizeof directions/sizeof directions[0];i++) {
        const Directions *d=directions+i;
        char path[64];
        snprintf(path,sizeof path,"Ways.%s.rgb",d->id);
        FILE *out=fopen(path,"wb");
        if (!out) return 1;
        for (int n=0;n<5;n++) {
            board(wood,im,d,n);
            writeMap(out,im);
        }
        if (fclose(out)) return 1;
        snprintf(path,sizeof path,"Welcome.%s.rgb",d->id);
        out=fopen(path,"wb");
        if (!out) return 1;
        board(wood,im,d,5);
        writeMap(out,im);
        if (fclose(out)) return 1;
    }
    FILE *out=fopen("Wayboard.rgb","wb");
    if (!out) return 1;
    board(wood,im,NULL,-1);
    writeMap(out,im);
    cairo_surface_destroy(im);
    cairo_surface_destroy(wood);
    return fclose(out)!=0;
}
