/* 088. The wall is shared by every language. Only a narrow band changes.
   Each line is fitted to the frame on the restored painting. */
#include <cairo/cairo.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { WIDTH=1024, ROWS=128 };
typedef struct {
    const char *language, *faith, *wisdom, *death, *rebirth;
} Titles;

static const Titles names[]={
    /* The complete English and Spanish Rebirth walls ship with 054 and 072. */
    {"en","CHAMBER OF FAITH","CHAMBER OF WISDOM","CHAMBER OF DEATH",NULL},
    {"es","CÁMARA DE LA FE","CÁMARA DE LA SABIDURÍA","CÁMARA DE LA MUERTE",NULL},
    {"de","KAMMER DES GLAUBENS","KAMMER DER WEISHEIT","KAMMER DES TODES","KAMMER DER WIEDERGEBURT"},
    {"fr","CHAMBRE DE LA FOI","CHAMBRE DE LA SAGESSE","CHAMBRE DE LA MORT","CHAMBRE DE LA RENAISSANCE"},
    {"it","SALA DELLA FEDE","SALA DELLA SAGGEZZA","SALA DELLA MORTE","SALA DELLA RINASCITA"},
    {"pl","KOMNATA WIARY","KOMNATA MĄDROŚCI","KOMNATA ŚMIERCI","KOMNATA ODRODZENIA"},
    {"ru","ЗАЛ ВЕРЫ","ЗАЛ МУДРОСТИ","ЗАЛ СМЕРТИ","ЗАЛ ВОЗРОЖДЕНИЯ"}
};

static void inset(cairo_t *cr,int x,int y,int w,int h) {
    cairo_pattern_t *base=cairo_pattern_create_linear(0,y,0,y+h);
    cairo_pattern_add_color_stop_rgb(base,0,.065,.016,.004);
    cairo_pattern_add_color_stop_rgb(base,.52,.205,.064,.012);
    cairo_pattern_add_color_stop_rgb(base,1,.085,.023,.004);
    cairo_rectangle(cr,x,y,w,h);
    cairo_set_source(cr,base);
    cairo_fill(cr);
    cairo_pattern_destroy(base);
}

static void letter(cairo_t *cr,const char *s,double y,double width,double height) {
    cairo_select_font_face(cr,"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr,96);
    cairo_text_extents_t e;
    cairo_text_extents(cr,s,&e);
    /* Allow a shorter title to leave more room on each side. */
    if (width>e.width*.92) width=e.width*.92;
    cairo_save(cr);
    cairo_translate(cr,(WIDTH-width)*.5,y-height*.5);
    cairo_scale(cr,width/e.width,height/e.height);
    cairo_move_to(cr,-e.x_bearing,-e.y_bearing);
    cairo_text_path(cr,s);
    cairo_restore(cr);
    cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
    cairo_set_source_rgb(cr,.13,.035,.005);
    cairo_set_line_width(cr,4.0);
    cairo_stroke_preserve(cr);
    cairo_pattern_t *gold=cairo_pattern_create_linear(0,y-height*.5,0,y+height*.5);
    cairo_pattern_add_color_stop_rgb(gold,0,1,.93,.60);
    cairo_pattern_add_color_stop_rgb(gold,.28,1,.74,.28);
    cairo_pattern_add_color_stop_rgb(gold,.76,.92,.58,.20);
    cairo_pattern_add_color_stop_rgb(gold,1,.68,.34,.054);
    cairo_set_source(cr,gold);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(gold);
    cairo_set_source_rgb(cr,1,.87,.49);
    cairo_set_line_width(cr,1.05);
    cairo_stroke(cr);
}

static void paint(const char *wall,const char *lang,const char *title,int row,
                  int cy,int w,int h,int plate) {
    if (!title) return;
    char path[96];
    snprintf(path,sizeof path,"%s.rgb",wall);
    FILE *f=fopen(path,"rb");
    unsigned char rgb[WIDTH*3];
    cairo_surface_t *im=cairo_image_surface_create(CAIRO_FORMAT_RGB24,WIDTH,ROWS);
    if (!f || fseek(f,row*WIDTH*3,SEEK_SET) || cairo_surface_status(im)) exit(1);
    unsigned char *pixels=cairo_image_surface_get_data(im);
    int stride=cairo_image_surface_get_stride(im);
    for (int y=0;y<ROWS;y++) {
        if (fread(rgb,1,sizeof rgb,f)!=sizeof rgb) exit(1);
        uint32_t *p=(uint32_t*)(pixels+y*stride);
        for (int i=0;i<WIDTH;i++) p[i]=(rgb[i*3]<<16)|(rgb[i*3+1]<<8)|rgb[i*3+2];
    }
    fclose(f);
    cairo_surface_mark_dirty(im);
    cairo_t *cr=cairo_create(im);
    if (plate==1) inset(cr,130,27,764,73);
    if (plate==2) {
        cairo_rectangle(cr,318,33,388,68);
        cairo_set_source_rgb(cr,.74,.36,.065);
        cairo_set_line_width(cr,3);
        cairo_stroke(cr);
        inset(cr,319,34,386,66);
    }
    letter(cr,title,cy,w,h);
    if (cairo_status(cr)) exit(1);
    cairo_destroy(cr);
    cairo_surface_flush(im);
    snprintf(path,sizeof path,"%s.%s.band.rgb",wall,lang);
    f=fopen(path,"wb");
    if (!f) exit(1);
    for (int y=0;y<ROWS;y++) {
        uint32_t *p=(uint32_t*)(pixels+y*stride);
        for (int i=0;i<WIDTH;i++) {
            rgb[i*3]=p[i]>>16;
            rgb[i*3+1]=p[i]>>8;
            rgb[i*3+2]=p[i];
        }
        if (fwrite(rgb,1,sizeof rgb,f)!=sizeof rgb) exit(1);
    }
    if (fclose(f)) exit(1);
    cairo_surface_destroy(im);
}

int main(void) {
    for (size_t i=0;i<sizeof names/sizeof *names;i++) {
        const Titles *t=names+i;
        paint("TempleFaith",t->language,t->faith,640,57,712,60,0);
        paint("TempleWisdom",t->language,t->wisdom,456,63,558,58,0);
        paint("TempleDeath",t->language,t->death,240,67,362,43,2);
        paint("Sanctum",t->language,t->rebirth,646,64,726,57,1);
    }
    return 0;
}
