/* 094. Build only on the maintainer's machine. The installer reads raw
   top-down strips, in the same order as the material list in trader.py. */
#include <cairo/cairo-ft.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "labels.h"

#define COUNT(array) (sizeof(array)/sizeof((array)[0]))
#define QUARTER_TURN 1.5707963267948966

enum { SERIF, BOLD, MONO };
static const char *fontFiles[] = {
    "DejaVuSerif-Bold.ttf", "DejaVuSans-Bold.ttf", "DejaVuSansMono-Bold.ttf"
};
static cairo_font_face_t *fonts[COUNT(fontFiles)];
static const char *out;

enum { BOARD, COLA, POSTCARDS, COUNTER, DETAILS, ENTRANCE, FLAGS, KIOSK,
       MODELS, PACKS, POSTERS, SOUVENIRS, STONE, TILL, TREATS, TOMB, TRADER,
       VENDOR, SPEECH, ROBE, SLEEVES, TRIM, HANDS };
static const struct {
    const char *file;
    int cols, rows;
} sheets[] = {
    {"Board",1,1}, {"ChokerCola",1,1}, {"Postcards",4,3},
    {"TraderCounter",2,2}, {"TraderDetails",2,2}, {"TraderEntrance",1,1},
    {"TraderFlags",2,2}, {"TraderKiosk",2,2}, {"TraderModels",2,2},
    {"TraderPacks",1,4}, {"TraderPosters",2,2}, {"TraderSouvenirs",1,4},
    {"TraderStone",2,2}, {"TraderTill",2,2}, {"TraderTreats",2,2},
    {"TraderType",1,1}, {"TraderTypePanel",1,1},
    {"TraderVendor",1,1}, {"TraderSpeech",2,2}, {"TraderRobe",3,1},
    {"TraderSleeves",2,2}, {"TraderTrim",2,2}, {"TraderGloves",3,2}
};
static cairo_surface_t *art[COUNT(sheets)];

static void check(cairo_status_t status, const char *where) {
    if (status != CAIRO_STATUS_SUCCESS) {
        fprintf(stderr,"%s: %s\n",where,cairo_status_to_string(status));
        exit(1);
    }
}

static cairo_t *canvas(int width, int height) {
    cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,width,height);
    cairo_t *c=cairo_create(s);
    cairo_surface_destroy(s);
    cairo_font_options_t *opt=cairo_font_options_create();
    cairo_font_options_set_hint_style(opt,CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_hint_metrics(opt,CAIRO_HINT_METRICS_OFF);
    cairo_set_font_options(c,opt);
    cairo_font_options_destroy(opt);
    cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
    check(cairo_status(c),"canvas");
    return c;
}

static void paint(cairo_t *c, int sheet, double sx, double sy, double sw, double sh,
                  double x, double y, double w, double h) {
    cairo_save(c);
    cairo_rectangle(c,x,y,w,h);
    cairo_clip(c);
    cairo_translate(c,x,y);
    cairo_scale(c,w/sw,h/sh);
    cairo_set_source_surface(c,art[sheet],-sx,-sy);
    cairo_pattern_set_filter(cairo_get_source(c),CAIRO_FILTER_BEST);
    cairo_pattern_set_extend(cairo_get_source(c),CAIRO_EXTEND_PAD);
    cairo_paint(c);
    cairo_restore(c);
}

static void tile(cairo_t *c, int sheet, int index, int x, int y, int w, int h) {
    int cols=sheets[sheet].cols, rows=sheets[sheet].rows;
    double tw=(double)cairo_image_surface_get_width(art[sheet])/cols;
    double th=(double)cairo_image_surface_get_height(art[sheet])/rows;
    /* Inset atlas edges to keep the adjacent material out of the filter. */
    int pad=cols*rows==1 ? 0 : sheet==SOUVENIRS ? 8 : 4;
    paint(c,sheet,(index%cols)*tw+pad,(index/cols)*th+pad,tw-2*pad,th-2*pad,x,y,w,h);
}

static cairo_t *picture(int sheet, int index, int w, int h) {
    cairo_t *c=canvas(w,h);
    tile(c,sheet,index,0,0,w,h);
    return c;
}

static void color(cairo_t *c, unsigned rgb) {
    cairo_set_source_rgb(c,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.);
}

static void rect(cairo_t *c, double x, double y, double w, double h, unsigned rgb) {
    color(c,rgb);
    cairo_rectangle(c,x,y,w,h);
    cairo_fill(c);
}

/* Set actual ink bounds, including accents and Cyrillic. Long words can
   condense, while short words keep the same weight as their neighbours. */
static void lettering(cairo_t *c, int font, const char *str, double x, double y,
                      double w, double h, unsigned ink, unsigned border, double edge) {
    cairo_save(c);
    cairo_set_font_face(c,fonts[font]);
    cairo_set_font_size(c,100);
    cairo_text_extents_t ext, cap;
    cairo_text_extents(c,str,&ext);
    cairo_text_extents(c,"H",&cap);
    check(cairo_status(c),str);
    double sy=h/fmax(cap.height,ext.height/1.18), sx=fmin(w/ext.width,1.08*sy);
    cairo_translate(c,x-(ext.x_bearing+ext.width*.5)*sx,
                      y-(ext.y_bearing+ext.height*.5)*sy);
    cairo_scale(c,sx,sy);
    cairo_move_to(c,0,0);
    cairo_text_path(c,str);
    cairo_restore(c);
    if (edge>0) {
        color(c,border);
        cairo_set_line_width(c,edge);
        cairo_stroke_preserve(c);
    }
    color(c,ink);
    cairo_fill(c);
}

static void line(cairo_t *c, int font, const char *str, int x, int y, int w, int h, unsigned ink) {
    lettering(c,font,str,x,y,w,h,ink,0,0);
}

static void pair(cairo_t *c, int font, const char *const *str,
                 int x, int y, int w, int h, unsigned ink) {
    if (!str[1][0]) {
        line(c,font,str[0],x,y,w,h*2/3,ink);
    } else {
        line(c,font,str[0],x,y-h*2/7,w,h*3/7,ink);
        line(c,font,str[1],x,y+h*2/7,w,h*3/7,ink);
    }
}

static void write_pixels(cairo_t *c, const char *name, const char *lang, int alpha,
                         int append, int first, int rows) {
    cairo_surface_t *s=cairo_get_target(c);
    check(cairo_status(c),name);
    cairo_surface_flush(s);
    int w=cairo_image_surface_get_width(s), h=cairo_image_surface_get_height(s);
    char file[4096];
    int n=snprintf(file,sizeof file,"%s/%s%s%s%s.%s",out,name,lang?".":"",lang?lang:"",
                   rows?".band":"",alpha?"rgba":"rgb");
    if (n<0 || (size_t)n>=sizeof file || first+rows>h) exit(1);
    FILE *f=fopen(file,append?"ab":"wb");
    if (!f) { perror(file); exit(1); }
    if (!rows) rows=h;
    for (int y=first; y<first+rows; ++y) {
        uint32_t *p=(uint32_t *)(cairo_image_surface_get_data(s)+y*cairo_image_surface_get_stride(s));
        for (int x=0; x<w; ++x) {
            unsigned a=p[x]>>24, rgb=p[x]&0xffffff;
            if (a<255 && !alpha) {
                fprintf(stderr,"Unexpected transparency at %d,%d in %s\n",x,y,name);
                exit(1);
            }
            for (int shift=16; shift>=0; shift-=8) {
                unsigned v=(rgb>>shift)&255;
                fputc(a ? (255*v+a/2)/a : 0,f);
            }
            if (alpha) fputc(a,f);
        }
    }
    if (ferror(f) || fclose(f)) { perror(file); exit(1); }
    cairo_destroy(c);
}

static void save(cairo_t *c, const char *name, const char *lang, int index) {
    write_pixels(c,name,lang,0,index,0,0);
}

static void band(cairo_t *c, const char *name, const char *lang, int index, int y, int h) {
    write_pixels(c,name,lang,0,index,y,h);
}

/* The shop's two logos are separate surfaces in the model. The same
   letterforms go on both faces of the sign outside, always left to right. */
static void title(cairo_t *c, int x, int y, int w, int h) {
    paint(c,TOMB,116,90,1952,560,x,y,w,h);
}

static cairo_t *board(int back) {
    cairo_t *c=canvas(512,1024);
    tile(c,BOARD,0,0,0,512,1024);
    if (back) {
        cairo_save(c);
        cairo_rectangle(c,0,704,512,320);
        cairo_clip(c);
        cairo_translate(c,512,0);
        cairo_scale(c,-1,1);
        tile(c,BOARD,0,0,0,512,1024);
        cairo_restore(c);
    }
    title(c,79,123,354,129);
    tile(c,TRADER,0,25,258,462,123);
    return c;
}

/* Punch out the gaps in the folding stand and between the cloth flags. */
static void cutout(cairo_t *c, int stand) {
    cairo_surface_t *s=cairo_get_target(c);
    cairo_surface_flush(s);
    for (int y=0; y<cairo_image_surface_get_height(s); y++) {
        uint32_t *p=(uint32_t *)(cairo_image_surface_get_data(s)+y*cairo_image_surface_get_stride(s));
        for (int x=0; x<cairo_image_surface_get_width(s); x++) {
            int r=(p[x]>>16)&255, g=(p[x]>>8)&255;
            if (stand ? (r<61 && x>11 && x<117 && y>54 && (y<179 || y>200))
                      : (r+g<24 || y<12 || y>=252))
                p[x]=0;
        }
    }
    cairo_surface_mark_dirty(s);
}

/* Keep the hinges, latch and wood grain aligned when seen from inside.
   The rear half of the atlas only reverses the type on the brass plate. */
static cairo_t *door(const Labels *t) {
    cairo_t *c=canvas(1024,512);
    for (int face=0; face<2; ++face) {
        tile(c,KIOSK,3,face*512,0,512,512);
        if (t) {
            cairo_save(c);
            cairo_translate(c,face*512+193,205);
            if (face) cairo_scale(c,-1,1);
            pair(c,BOLD,t->door,0,0,97,51,0x331600);
            cairo_restore(c);
        }
    }
    return c;
}

static void shop(void) {
    static const struct {
        const char *name;
        int sheet, cell, w, h, index;
    } materials[] = {
        {"Entry", ENTRANCE,0,1024,512,0}, {"Wall", STONE,0,512,512,0},
        {"Jamb", STONE,2,512,1024,0}, {"Relief", POSTERS,3,512,256,0},
        {"Timber", KIOSK,0,512,512,0},
        {"Timber", KIOSK,1,512,512,1}, {"Timber", COUNTER,1,512,512,2},
        {"Brace", KIOSK,2,256,512,0}, {"Gable", COUNTER,0,512,256,0},
        {"Furniture", COUNTER,2,256,256,0},
        {"Furniture", COUNTER,3,256,256,1}, {"Furniture", DETAILS,3,256,256,2},
        {"Furniture", DETAILS,2,256,256,3}, {"Furniture", TILL,1,256,256,4},
        {"Furniture", TILL,2,256,256,5}, {"Freezer", TILL,3,512,256,0},
        {"Register", TILL,0,256,256,0}, {"Bins", FLAGS,3,512,256,0},
        {"Bins", DETAILS,0,512,256,1}, {"Pyramids", MODELS,1,256,256,0},
        {"Pyramids", MODELS,2,256,256,1}, {"Pyramids", MODELS,3,256,256,2},
        {"Tab", MODELS,0,256,256,0}, {"Bars", PACKS,0,512,128,0},
        {"Bars", PACKS,1,512,128,1}, {"Chocolates", TREATS,0,256,256,0},
        {"Chocolates", TREATS,1,256,256,1}
    };
    for (size_t i=0; i<COUNT(materials); i++) {
        cairo_t *c=picture(materials[i].sheet,materials[i].cell,materials[i].w,materials[i].h);
        save(c,materials[i].name,NULL,materials[i].index);
    }

    cairo_t *c=picture(POSTERS,0,128,256);
    cutout(c,1);
    write_pixels(c,"Easel",NULL,1,0,0,0);
    save(board(0),"Board",NULL,0);
    save(board(1),"Board",NULL,1);
    save(door(NULL),"Door",NULL,0);
    c=canvas(512,128);
    /* The angled TOMB mesh overlaps the first T of TRADER. Expand the
       unpainted strip above the letters without stretching the frame. */
    title(c,101,0,411,83);
    write_pixels(c,"Name",NULL,1,0,0,0);
    c=canvas(1024,256);
    paint(c,TRADER,0,0,2172,65,0,0,1024,23);
    paint(c,TRADER,0,65,2172,20,0,23,1024,43);
    paint(c,TRADER,0,85,2172,574,0,66,1024,167);
    paint(c,TRADER,0,659,2172,65,0,233,1024,23);
    save(c,"Plaque",NULL,0);

    /* The last string of flags wraps past V=1. Leave a transparent gutter. */
    c=canvas(512,256);
    paint(c,FLAGS,638,47,610,538,0,12,512,240);
    cutout(c,0);
    write_pixels(c,"Pennants",NULL,1,0,0,0);
    c=canvas(128,256);
    paint(c,FLAGS,25,664,200,101,0,0,128,256);
    save(c,"Metal",NULL,0);
    c=canvas(128,128);
    paint(c,TILL,790,253,216,216,0,0,128,128);
    save(c,"Enamel",NULL,0);
    c=canvas(64,256);
    paint(c,TILL,729,242,192,278,0,0,64,256);
    for (int i=0; i<14; ++i) {
        rect(c,7,17*i+12,50,5,0xa69862);
        rect(c,7,17*i+17,50,3,0xffface);
    }
    save(c,"Grille",NULL,0);

    c=picture(FLAGS,0,256,512);
    lettering(c,SERIF,"99",194,226,73,43,0xc41c1b,0xfff6d5,4);
    lettering(c,BOLD,"MR.",53,408,66,34,0xbc1712,0xfff6d5,4);
    lettering(c,BOLD,"CREAMY",128,461,214,44,0xbc1712,0xfff6d5,5);
    save(c,"IceCream",NULL,0);

    /* A can's circumference follows V in the existing cylinder UVs. */
    c=canvas(512,512);
    cairo_translate(c,0,512);
    cairo_rotate(c,-QUARTER_TURN);
    tile(c,COLA,0,0,0,512,512);
    save(c,"Drink",NULL,0);
}

static void shopkeeper(void) {
    /* Only the moving features of the speech sheet are sampled. Keeping
       the rest of the face fixed prevents a shimmer when he blinks. */
    static const int frames[]={0,-1,1,2,3,0};
    for (size_t i=0; i<COUNT(frames); ++i) {
        int frame=frames[i];
        cairo_t *c=picture(VENDOR,0,512,256);
        if (frame>=0) {
            cairo_t *expression=picture(SPEECH,frame,512,256);
            int eyes=frame<2;
            cairo_set_source_surface(c,cairo_get_target(expression),0,0);
            cairo_translate(c,256,eyes?113:182);
            cairo_scale(c,eyes?126:82,eyes?56:33);
            cairo_pattern_t *mask=cairo_pattern_create_radial(0,0,.68,0,0,1);
            cairo_pattern_add_color_stop_rgba(mask,0,1,1,1,1);
            cairo_pattern_add_color_stop_rgba(mask,1,1,1,1,0);
            cairo_mask(c,mask);
            cairo_pattern_destroy(mask);
            cairo_destroy(expression);
        }
        save(c,"Vendor",NULL,i);
    }
    for (int i=0; i<3; ++i)
        save(picture(ROBE,i,256,512),"Robe",NULL,i);
    for (int i=0; i<6; ++i) {
        save(picture(i<4?SLEEVES:TRIM,i%4,256,256),"Fabric",NULL,i);
        save(picture(HANDS,i,128,128),"Hands",NULL,i);
    }
    for (int i=0; i<3; ++i) {
        cairo_t *c=canvas(256,128);
        paint(c,TRIM,i==1?632:4,i==2?945:631,618,308,0,0,256,128);
        save(c,"Profile",NULL,i);
    }
}

static void signs(const Labels *t) {
    cairo_t *c=board(0);
    for (int row=0; row<3; ++row) {
        int y=447+94*row;
        line(c,SERIF,t->sign[row],257,y+2,450,65,0xe6a16c);
        line(c,SERIF,t->sign[row],256,y,450,65,0xb71810);
    }
    band(c,"Board",t->id,0,400,304);

    band(door(t),"Door",t->id,0,164,88);
    c=picture(FLAGS,2,128,256);
    pair(c,BOLD,t->bin,64,137,86,52,0xc9cd80);
    pair(c,BOLD,t->bin,64,135,86,52,0x1b2603);
    save(c,"BinFront",t->id,0);
    c=picture(DETAILS,1,256,256);
    pair(c,BOLD,t->bin,128,152,146,86,0xb6bf74);
    pair(c,BOLD,t->bin,128,149,146,86,0x121f01);
    save(c,"BinTop",t->id,0);

    c=picture(POSTERS,2,512,512);
    for (int i=0; i<2; ++i)
        line(c,SERIF,t->poster[i],256,i?456:54,460,72,0x442108);
    save(c,"Posters",t->id,0);
    c=canvas(128,512);
    cairo_translate(c,128,0);
    cairo_rotate(c,QUARTER_TURN);
    tile(c,POSTERS,1,0,0,512,128);
    line(c,SERIF,t->spine,256,64,464,80,0x47200b);
    save(c,"Spine",t->id,0);
}

static void rail(cairo_t *c, int x, int y, int w, int h) {
    cairo_pattern_t *p=cairo_pattern_create_linear(x,y,x+(w<h?w:0),y+(w<h?0:h));
    cairo_pattern_add_color_stop_rgb(p,0,.24,.21,.17);
    cairo_pattern_add_color_stop_rgb(p,.32,1,.97,.86);
    cairo_pattern_add_color_stop_rgb(p,.57,.62,.62,.61);
    cairo_pattern_add_color_stop_rgb(p,1,.13,.11,.08);
    cairo_set_source(c,p);
    cairo_rectangle(c,x,y,w,h);
    cairo_fill(c);
    cairo_pattern_destroy(p);
}

/* The rotating rack has three faces sharing a single cutout. Leave the
   fourth pocket on the fourth shelf empty, including the wire clip. */
static void postcards(const Labels *t) {
    static const int scene[6][4] = {
        {0,1,2,3}, {4,5,6,7}, {8,9,1,10}, {10,7,4,-1}, {6,0,2,8}, {5,9,3,11}
    };
    static const int height[6][4] = {
        {131,103,140,130}, {128,131,117,99}, {133,105,107,132},
        {102,119,90,0}, {135,140,89,133}, {134,130,103,134}
    };
    cairo_t *c=canvas(1024,t?80:1024);
    for (int face=0; face<2; ++face) {
        cairo_save(c);
        if (face) {
            cairo_translate(c,1024,0);
            cairo_scale(c,-1,1);
        }
        rail(c,0,56,512,22);
        rect(c,80,0,352,76,0x552f10);
        rect(c,83,3,346,68,0xb48345);
        rect(c,88,7,336,59,0xffe6af);
        if (t) line(c,BOLD,t->cards,256,37,316,42,0x182c90);
        cairo_restore(c);
    }
    if (t) {
        write_pixels(c,"Cards",t->id,1,0,0,80);
        return;
    }
    cairo_t *rack=canvas(512,1024);
    for (int row=0; row<6; ++row) {
        int base=252+143*row;
        for (int col=0; col<4; ++col) {
            int x=64+128*col, cell=scene[row][col], h=height[row][col], w=h>118?108:124;
            if (cell>=0) {
                int left=x-w/2;
                rect(rack,left+4,base-h+2,w,h,0x695742);
                rect(rack,left,base-h,w,h,0xfff0cc);
                tile(rack,POSTCARDS,cell,left+3,base-h+3,w-6,h-6);
            }
            rail(rack,x-27,base-47,9,53);
            rail(rack,x+18,base-47,9,53);
            rail(rack,x-27,base-50,54,9);
        }
        rail(rack,0,base,512,15);
    }
    check(cairo_status(rack),"postcards");
    cairo_set_source_surface(c,cairo_get_target(rack),0,0);
    cairo_pattern_set_extend(cairo_get_source(c),CAIRO_EXTEND_REPEAT);
    cairo_paint(c);
    cairo_destroy(rack);
    write_pixels(c,"Cards",NULL,1,0,0,0);
}

static void products(const Labels *t) {
    for (int i=0; i<3; ++i) {
        int key=i==2;
        cairo_t *c=picture(SOUVENIRS,key,256,128);
        if (key) {
            pair(c,BOLD,t->keyring,203,44,92,55,0xffdf50);
        } else {
            pair(c,BOLD,t->sharpener,191,42,120,54,0x2d0b14);
            if (!i) {
                paint(c,SOUVENIRS,470,364,118,66,0,105,34,23);
                for (int step=0; step<3; ++step)
                    rect(c,13-step*4,107+step*4,8+step*8,3,0xffe5b6);
            }
        }
        line(c,BOLD,"TEMPLE CORP",key?201:193,112,key?96:113,13,0xfff5e3);
        save(c,"Gifts",t->id,i);
    }
    cairo_t *c=picture(SOUVENIRS,2,512,256);
    line(c,SERIF,"Mr. Creamy",137,47,218,35,0x1d4087);
    pair(c,BOLD,t->ice,137,156,214,124,0xb81918);
    save(c,"Cone",t->id,0);
    c=picture(SOUVENIRS,3,256,256);
    rect(c,27,64,202,3,0x771403);
    rect(c,27,135,202,3,0x771403);
    line(c,BOLD,t->toys[0],128,99,194,41,0x731605);
    line(c,BOLD,t->toys[1],128,183,211,61,0x731605);
    save(c,"Toys",t->id,0);
}

/* The middle display box holds green packets. Only recolour the foil,
   preserving the star, white paper, gold stripes and visible potato chips. */
static void green_foil(cairo_t *c) {
    cairo_surface_t *s=cairo_get_target(c);
    cairo_surface_flush(s);
    for (int y=0; y<185; ++y) {
        uint32_t *p=(uint32_t *)(cairo_image_surface_get_data(s)+y*cairo_image_surface_get_stride(s));
        for (int x=56; x<211; ++x) {
            int r=(p[x]>>16)&255, g=(p[x]>>8)&255, b=p[x]&255;
            if (b>r && b>g) p[x]=(p[x]&0xffff0000)|(b<<8)|g;
        }
    }
    cairo_surface_mark_dirty(s);
}

static void crisp_boxes(const Labels *t) {
    static const unsigned inks[]={0x9e1308,0x165616,0x0d2075};
    for (int i=0; i<3; ++i) {
        cairo_t *c=picture(TREATS,i?3:2,256,256);
        if (i==1) green_foil(c);
        /* Replace the printed word with unprinted paper from this box. */
        paint(c,TREATS,i?698:71,1211,487,28,24,190,209,52);
        if (t) {
            line(c,SERIF,t->crisps,128,215,205,43,inks[i]);
            band(c,"Packets",t->id,i,190,66);
        } else {
            save(c,"Packets",NULL,i);
        }

        int panel=i==1 ? 3 : 2;
        c=picture(PACKS,panel,256,128);
        paint(c,PACKS,11,panel*384+208,197,135,62,68,132,44);
        if (t) {
            line(c,SERIF,t->crisps,128,91,157,31,inks[i]);
            band(c,"Snacks",t->id,i,68,46);
        } else {
            save(c,"Snacks",NULL,i);
        }
    }
}

/* The cash register has 22 texture keys. Scroll a complete line across the
   original 14-character display without adding keys or altering playback. */
static void register_display(const Labels *t) {
    for (int i=0; i<22; ++i) {
        cairo_t *c=picture(TILL,0,256,256);
        cairo_rectangle(c,39,48,180,24);
        cairo_clip(c);
        cairo_set_font_face(c,fonts[MONO]);
        cairo_set_font_size(c,21);
        cairo_text_extents_t ext;
        cairo_text_extents(c,t->greeting,&ext);
        cairo_move_to(c,40-(ext.x_advance-4)*i/21.,68);
        color(c,0x8fed18);
        cairo_show_text(c,t->greeting);
        cairo_reset_clip(c);
        band(c,"Register",t->id,i,44,32);
    }
}

int main(int argc, char **argv) {
    if (argc!=2) return 1;
    out=argv[1];
    FT_Library ft;
    if (FT_Init_FreeType(&ft)) return 1;
    FT_Face faces[COUNT(fontFiles)];
    const char *dir=getenv("DEJAVU_DIR");
    if (!dir) dir="/usr/share/fonts/truetype/dejavu";
    char path[4096];
    for (size_t i=0; i<COUNT(fontFiles); ++i) {
        snprintf(path,sizeof path,"%s/%s",dir,fontFiles[i]);
        if (FT_New_Face(ft,path,0,&faces[i])) {
            fprintf(stderr,"Cannot open %s. Set DEJAVU_DIR to your DejaVu font directory.\n",path);
            return 1;
        }
        fonts[i]=cairo_ft_font_face_create_for_ft_face(faces[i],FT_LOAD_NO_HINTING);
        check(cairo_font_face_status(fonts[i]),path);
    }
    for (size_t i=0; i<COUNT(sheets); ++i) {
        snprintf(path,sizeof path,"art/%s.png",sheets[i].file);
        art[i]=cairo_image_surface_create_from_png(path);
        check(cairo_surface_status(art[i]),path);
    }
    shop();
    shopkeeper();
    postcards(NULL);
    crisp_boxes(NULL);
    for (size_t i=0; i<COUNT(labels); i++) {
        const Labels *t=&labels[i];
        signs(t);
        postcards(t);
        products(t);
        crisp_boxes(t);
        register_display(t);
    }
    for (size_t i=0; i<COUNT(art); i++) cairo_surface_destroy(art[i]);
    for (size_t i=0; i<COUNT(fonts); i++) cairo_font_face_destroy(fonts[i]);
    cairo_debug_reset_static_data();
    for (size_t i=0; i<COUNT(faces); i++) FT_Done_Face(faces[i]);
    FT_Done_FreeType(ft);
    return 0;
}
