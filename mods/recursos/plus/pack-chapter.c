/* Mod 058. Pack the two painted layers and the individual language sprites
   at build time. The 1448x1086 page is the fixed 4:3 view at x=580.
   The game samples one already typeset PNG at the selected resolution. */
#include <cairo/cairo.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {const char *id,*loading;} Locale;
static const Locale cards[]={
    {"en","LOADING"},{"de","LADE"},{"fr","CHARGEMENT"},{"it","CARICAMENTO"},
    {"es","CARGANDO"},{"pl","WCZYTYWANIE"},{"ru","ЗАГРУЗКА"}
};
static cairo_surface_t *asset(const char *file,int w,int h) {
    cairo_surface_t *im=cairo_image_surface_create_from_png(file);
    if (cairo_surface_status(im) || (w && w!=cairo_image_surface_get_width(im)) ||
        (h && h!=cairo_image_surface_get_height(im))) {
        fprintf(stderr,"Cannot load %s at the expected size\n",file);
        exit(1);
    }
    return im;
}
static void region(cairo_t *cr,cairo_surface_t *im,double x,double y,double w,double h,
                   double u,double v,double sw,double sh) {
    cairo_save(cr);
    cairo_translate(cr,x,y);
    cairo_rectangle(cr,0,0,w,h);
    cairo_clip(cr);
    cairo_scale(cr,w/sw,h/sh);
    cairo_set_source_surface(cr,im,-u,-v);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BEST);
    cairo_pattern_set_extend(cairo_get_source(cr),CAIRO_EXTEND_PAD);
    cairo_paint(cr);
    cairo_restore(cr);
}
static void background(cairo_t *cr,const char *file) {
    cairo_surface_t *wide=asset("ChapterWide.png",1942,809);
    cairo_surface_t *page=asset(file,1448,1086);
    /* Registration along the edges of the wooden rack on the left,
       and the cream book page and embossed leather on the right. */
    region(cr,wide,0,0,582,1086,0,0,366,801);
    region(cr,wide,580,0,1448,1086,365,0,1063,801);
    region(cr,wide,2028,0,580,1086,1428,0,428,801);
    cairo_pattern_t *mask=cairo_pattern_create_linear(580,0,2028,0);
    cairo_pattern_add_color_stop_rgba(mask,0,1,1,1,0);
    cairo_pattern_add_color_stop_rgba(mask,.017,1,1,1,1);
    cairo_pattern_add_color_stop_rgba(mask,.977,1,1,1,1);
    cairo_pattern_add_color_stop_rgba(mask,1,1,1,1,0);
    cairo_set_source_surface(cr,page,580,0);
    cairo_mask(cr,mask);
    cairo_pattern_destroy(mask);
    cairo_surface_destroy(page);
    cairo_surface_destroy(wide);
}
static void heading(cairo_t *cr,cairo_surface_t *art) {
    /* Find the ink bounds without including transparent antialias noise. */
    int w=cairo_image_surface_get_width(art),h=cairo_image_surface_get_height(art);
    int left=w,top=h,right=0,bottom=0;
    for (int y=0;y<h;y++) {
        const uint32_t *row=(const uint32_t*)(cairo_image_surface_get_data(art)+
                                             y*cairo_image_surface_get_stride(art));
        for (int x=0;x<w;x++) {
            if ((row[x]>>24)<100) continue;
            if (x<left) left=x;
            if (x>=right) right=x+1;
            if (y<top) top=y;
            if (y>=bottom) bottom=y+1;
        }
    }
    if (left>=right || top>=bottom) exit(1);
    cairo_save(cr);
    cairo_translate(cr,669,144);
    cairo_rotate(cr,.240);
    region(cr,art,0,0,449,147,left-4,top-4,right-left+8,bottom-top+8);
    cairo_restore(cr);
}
static void labels(cairo_t *cr,const char *loading) {
    cairo_text_extents_t bounds;
    cairo_save(cr);
    cairo_translate(cr,1060,847);
    cairo_rotate(cr,.324);
    cairo_select_font_face(cr,"DejaVu Serif",CAIRO_FONT_SLANT_ITALIC,CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr,31);
    cairo_text_extents(cr,loading,&bounds);
    if (bounds.width>218) cairo_scale(cr,218/bounds.width,1);
    cairo_set_source_rgba(cr,.18,.085,.025,.91);
    cairo_move_to(cr,0,0);
    cairo_show_text(cr,loading);
    cairo_set_font_size(cr,20);
    cairo_show_text(cr," ........");
    cairo_restore(cr);
    const char *credit="© 2002 Adventure Soft Publishing. All rights reserved.";
    cairo_save(cr);
    cairo_select_font_face(cr,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr,15);
    cairo_text_extents(cr,credit,&bounds);
    cairo_translate(cr,1403,1050);
    cairo_scale(cr,.89,1);
    cairo_move_to(cr,-bounds.x_advance,0);
    cairo_text_path(cr,credit);
    cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
    cairo_set_source_rgba(cr,.12,.045,.02,.95);
    cairo_set_line_width(cr,3.8);
    cairo_stroke_preserve(cr);
    cairo_set_source_rgb(cr,1,.914,.70);
    cairo_fill(cr);
    cairo_restore(cr);
}
/* 070. Headings share the page's transform. Keep the line breaks and
   colours of each illustration while fitting translated text to the ink box. */
typedef struct {
    const char *heading,*capitals,*word[5],*upper[5];
} Words;
static const Words titles[]={
    {"Chapter","CHAPTER",{"Two","Three","Four","Five","Six"},{"TWO","THREE","FOUR","FIVE","SIX"}},
    {"Kapitel","KAPITEL",{"Zwei","Drei","Vier","Fünf","Sechs"},{"ZWEI","DREI","VIER","FÜNF","SECHS"}},
    {"Chapitre","CHAPITRE",{"Deux","Trois","Quatre","Cinq","Six"},{"DEUX","TROIS","QUATRE","CINQ","SIX"}},
    {"Capitolo","CAPITOLO",{"Due","Tre","Quattro","Cinque","Sei"},{"DUE","TRE","QUATTRO","CINQUE","SEI"}},
    {"Capítulo","CAPÍTULO",{"Dos","Tres","Cuatro","Cinco","Seis"},{"DOS","TRES","CUATRO","CINCO","SEIS"}},
    {"Rozdział","ROZDZIAŁ",{"drugi","trzeci","czwarty","piąty","szósty"},
     {"DRUGI","TRZECI","CZWARTY","PIĄTY","SZÓSTY"}},
    {"Глава","ГЛАВА",{"вторая","третья","четвёртая","пятая","шестая"},
     {"ВТОРАЯ","ТРЕТЬЯ","ЧЕТВЁРТАЯ","ПЯТАЯ","ШЕСТАЯ"}}
};
_Static_assert(sizeof titles/sizeof *titles==sizeof cards/sizeof *cards,"Missing locale");

static void color(cairo_t *cr,unsigned rgb) {
    cairo_set_source_rgb(cr,((rgb>>16)&255)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
}
static void caption(cairo_t *cr,const char *label,const char *face,int italic,int bold,
                    double x,double y,double w,double h,unsigned ink,int shadow) {
    cairo_save(cr);
    cairo_select_font_face(cr,face,italic?CAIRO_FONT_SLANT_ITALIC:CAIRO_FONT_SLANT_NORMAL,
                           bold?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr,128);
    cairo_text_extents_t ext;
    cairo_text_extents(cr,label,&ext);
    if (!ext.width || !ext.height) exit(1);
    cairo_translate(cr,x,y);
    cairo_scale(cr,w/ext.width,h/ext.height);
    if (shadow>=0) {
        color(cr,(unsigned)shadow);
        cairo_move_to(cr,6-ext.x_bearing-ext.width/2,7-ext.y_bearing-ext.height/2);
        cairo_show_text(cr,label);
    }
    color(cr,ink);
    cairo_move_to(cr,-ext.x_bearing-ext.width/2,-ext.y_bearing-ext.height/2);
    cairo_show_text(cr,label);
    cairo_restore(cr);
}
static void title(cairo_t *cr,int n,const Words *t) {
    const char *word=t->word[n-2],*upper=t->upper[n-2];
    switch(n) {
        case 2:
            caption(cr,t->heading,"DejaVu Serif",0,0,292,139,433,150,0x151856,0xc0ad9b);
            caption(cr,word,"DejaVu Serif",0,0,326,309,t==titles+6?364:291,126,0x151856,0xc0ad9b);
            break;
        case 3:
            caption(cr,t->capitals,"DejaVu Serif",0,0,690,183,419,72,0x170e0a,-1);
            caption(cr,upper,"DejaVu Serif",0,0,690,277,339,72,0x170e0a,-1);
            break;
        case 4:
            caption(cr,t->heading,"DejaVu Sans",0,1,279,178,401,106,0xfffaeb,0xb2131c);
            caption(cr,word,"DejaVu Sans",0,1,253,303,307,100,0xfffaeb,0xb2131c);
            break;
        case 5:
            caption(cr,t->heading,"DejaVu Serif",1,0,290,142,412,97,0x1e4559,-1);
            cairo_save(cr);
            cairo_translate(cr,703,129);
            cairo_rotate(cr,-.066);
            caption(cr,word,"DejaVu Sans",1,0,0,0,292,119,0xa91618,-1);
            cairo_restore(cr);
            break;
        case 6:
            caption(cr,t->capitals,"DejaVu Sans",0,0,526,116,806,89,0xb1102c,-1);
            caption(cr,upper,"DejaVu Sans",0,0,543,231,395,93,0xad102d,-1);
            break;
    }
}
static void edge(cairo_t *cr,double x,double y) {
    cairo_pattern_t *mask=cairo_pattern_create_linear(0,0,x,y);
    cairo_pattern_add_color_stop_rgba(mask,0,1,1,1,0);
    cairo_pattern_add_color_stop_rgba(mask,.028,1,1,1,.26);
    cairo_pattern_add_color_stop_rgba(mask,.085,1,1,1,.94);
    cairo_pattern_add_color_stop_rgba(mask,.16,1,1,1,1);
    cairo_pattern_add_color_stop_rgba(mask,.86,1,1,1,1);
    cairo_pattern_add_color_stop_rgba(mask,.937,1,1,1,.85);
    cairo_pattern_add_color_stop_rgba(mask,.99,1,1,1,.08);
    cairo_pattern_add_color_stop_rgba(mask,1,1,1,1,0);
    cairo_set_source(cr,mask);
    cairo_set_operator(cr,CAIRO_OPERATOR_DEST_IN);
    cairo_paint(cr);
    cairo_pattern_destroy(mask);
}
static void page(cairo_t *cr,cairo_surface_t *im,int n,const Words *t) {
    cairo_save(cr);
    /* Leave the folded corner and the wooden rack in the foreground. */
    cairo_move_to(cr,617,115);
    cairo_line_to(cr,645,189);
    cairo_line_to(cr,972,116);
    cairo_line_to(cr,1205,179);
    cairo_line_to(cr,982,835);
    cairo_line_to(cr,566,689);
    cairo_line_to(cr,561,550);
    cairo_line_to(cr,513,525);
    cairo_line_to(cr,481,528);
    cairo_close_path(cr);
    cairo_clip(cr);
    cairo_matrix_t m={.516,.134,-.177,.507,660,137};
    cairo_transform(cr,&m);
    cairo_rectangle(cr,0,0,1000,1000);
    cairo_clip(cr);
    cairo_push_group(cr);
    region(cr,im,0,0,1000,1000,0,0,1254,1254);
    title(cr,n,t);
    edge(cr,1000,0);
    edge(cr,0,1000);
    cairo_pop_group_to_source(cr);
    cairo_set_operator(cr,CAIRO_OPERATOR_OVER);
    cairo_paint_with_alpha(cr,n==6?.93:.975);
    cairo_restore(cr);
}
static void save(cairo_surface_t *im,const char *file) {
    if (cairo_surface_write_to_png(im,file)!=CAIRO_STATUS_SUCCESS) exit(1);
    printf("%s\n",file);
}
static cairo_surface_t *spread(const char *file) {
    cairo_surface_t *base=cairo_image_surface_create(CAIRO_FORMAT_RGB24,2608,1086);
    cairo_t *cr=cairo_create(base);
    background(cr,file);
    cairo_surface_t *mark=asset("Remastered.png",2172,724);
    region(cr,mark,580+35,240,290,33,54,242,2071,234);
    cairo_surface_destroy(mark);
    if (cairo_status(cr)) exit(1);
    cairo_destroy(cr);
    return base;
}
static void otherChapters(int argc,char **argv) {
    cairo_surface_t *base=spread("ChapterPaper.png");
    save(base,"ChapterSpread.png");
    for (int n=2;n<=6;n++) {
        char file[80];
        snprintf(file,sizeof file,"Page%d.png",n);
        cairo_surface_t *im=asset(file,1254,1254);
        for (size_t i=0;i<sizeof cards/sizeof *cards;i++) {
            if (argc>1 && strcmp(cards[i].id,argv[1])) continue;
            cairo_surface_t *layer=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,1024,1024);
            cairo_t *cr=cairo_create(layer);
            cairo_translate(cr,-400,-56);
            page(cr,im,n,titles+i);
            labels(cr,cards[i].loading);
            if (cairo_status(cr)) exit(1);
            cairo_destroy(cr);
            snprintf(file,sizeof file,"Chapter%d%s%s.png",n,i?".":"",i?cards[i].id:"");
            save(layer,file);
            cairo_surface_destroy(layer);
        }
        cairo_surface_destroy(im);
    }
    cairo_surface_destroy(base);
}
int main(int argc,char **argv) {
    int made=0;
    cairo_surface_t *base=spread("ChapterMaster.png");
    cairo_t *cr;
    for (size_t i=0;i<sizeof cards/sizeof(*cards);i++) {
        const char *lang=cards[i].id;
        if (argc>1 && strcmp(argv[1],lang)) continue;
        char name[64],out[64];
        snprintf(name,sizeof name,"Title.%s.png",lang);
        snprintf(out,sizeof out,"Chapter1%s%s.png",i?".":"",i?lang:"");
        cairo_surface_t *art=asset(name,0,0);
        cairo_surface_t *card=cairo_image_surface_create(CAIRO_FORMAT_RGB24,2608,1086);
        cr=cairo_create(card);
        cairo_set_source_surface(cr,base,0,0);
        cairo_paint(cr);
        cairo_translate(cr,580,0);
        heading(cr,art);
        labels(cr,cards[i].loading);
        if (cairo_status(cr) || cairo_surface_write_to_png(card,out)!=CAIRO_STATUS_SUCCESS) return 1;
        printf("%s\n",out);
        cairo_surface_destroy(art);
        cairo_destroy(cr);
        cairo_surface_destroy(card);
        made++;
    }
    cairo_surface_destroy(base);
    if (made) otherChapters(argc,argv);
    return made==0;
}
