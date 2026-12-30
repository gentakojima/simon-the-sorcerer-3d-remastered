/* 071 and 086. Set the wood signs and the competition notice from the
   same place names. All rasterization happens at build time. */
#include <cairo/cairo-ft.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *id,*grove,*temple,*lake,*city,*welcome;
    const char *edition,*annual,*title[3],*at,*today,*prizes;
} Directions;
static const Directions directions[]={
    {"en","Acre Gap","Temple of Life","Lake Wettlayke","Poliganis","Welcome to",
     "5th","annual",{"Gnome","Firing","Contest"},"at","Today only!","BIG PRIZES!!!"},
    {"de","Ackerdeel","Tempel des Lebens","Wettlayke-See","Poliganis","Willkommen in",
     "5.","jährlicher",{"Wettbewerb","im","Gnomenschießen"},"in","Nur heute!","Tolle Preise!"},
    {"fr","Acre Gap","Temple de la Vie","Lac Wettlayke","Poliganis","Bienvenue à",
     "5e","édition",{"Concours annuel","de lancer","de gnomes"},"à","Aujourd’hui seulement !","Gros lots !"},
    {"it","Acre Gap","Tempio della Vita","Lago Wettlayke","Poliganis","Benvenuti ad",
     "5ª","edizione",{"Gara annuale","di lancio","degli gnomi"},"ad","Solo oggi!","Grandi premi!"},
    {"es","Arboleda","Templo de la Vida","Lago Wettlayke","Poliganis","Bienvenidos a",
     "5.ª","edición",{"Concurso anual","de lanzamiento","de gnomos"},"en","¡Solo hoy!","¡Grandes premios!"},
    {"pl","Acre Gap","Świątynia Życia","Jezioro Wettlayke","Poliganis","Witamy w",
     "V","doroczny",{"Konkurs","strzelania","gnomami"},"w","Tylko dziś!","Wielkie nagrody!"},
    {"ru","Эйкр-Гэп","Храм жизни","Озеро Веттлейк","Полиганис","Добро пожаловать в",
     "5-й","ежегодный",{"Турнир","по стрельбе","гномами"},"Место","Только сегодня!","Ценные призы!"}
};

enum { UNCIAL, BLACKLETTER, CYRILLIC, FONTS };
static const char *paths[FONTS]={
    "lettering/uncialantiqua/UncialAntiqua-Regular.ttf",
    "lettering/unifrakturcook/UnifrakturCook-Bold.ttf",
    "lettering/triodion/Triodion-Regular.ttf"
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

enum { WOOD, WELCOME_RED, VILLAGE, UMBER, INK };
static void inscription(cairo_t *cr,const Directions *d,const char *label,
                        int x,int y,int w,int h,int style) {
    int face=!strcmp(d->id,"ru")?CYRILLIC:style==VILLAGE?BLACKLETTER:UNCIAL;
    cairo_save(cr);
    cairo_set_font_face(cr,fonts[face]);
    cairo_set_font_size(cr,100);
    cairo_font_options_t *opts=cairo_font_options_create();
    cairo_font_options_set_hint_metrics(opts,CAIRO_HINT_METRICS_OFF);
    cairo_font_options_set_hint_style(opts,CAIRO_HINT_STYLE_NONE);
    cairo_set_font_options(cr,opts);
    cairo_font_options_destroy(opts);
    cairo_glyph_t *glyphs=NULL;
    int count=0;
    if (cairo_scaled_font_text_to_glyphs(cairo_get_scaled_font(cr),0,0,label,-1,
            &glyphs,&count,NULL,NULL,NULL)!=CAIRO_STATUS_SUCCESS || !count) exit(1);
    for (int i=0;i<count;i++) if (!glyphs[i].index) {
        fprintf(stderr,"Missing character for %s in %s\n",label,paths[face]);
        exit(1);
    }
    cairo_text_extents_t bounds;
    cairo_glyph_extents(cr,glyphs,count,&bounds);
    if (!bounds.width || !bounds.height) exit(1);
    /* Fit each line within its own area. The mesh widens the letters
       horizontally. Short words such as “im” keep their proportions. */
    double sy=h/bounds.height,sx=w/bounds.width;
    /* Triodion has deep descenders. Keep the Cyrillic captions wide
       enough for the smaller lines to survive texture filtering. */
    double spread=face==CYRILLIC && style!=WOOD?1.50:1.03;
    if (sx>sy*spread) sx=sy*spread;
    cairo_translate(cr,x,y);
    cairo_scale(cr,sx,sy);
    if (style==WELCOME_RED || style==UMBER) {
        cairo_matrix_t italic={1,0,-.12,1,0,0};
        cairo_transform(cr,&italic);
    }
    cairo_translate(cr,-bounds.x_bearing-bounds.width*.5,-bounds.y_bearing-bounds.height*.5);
    lettering(cr,face,glyphs,count);
    cairo_glyph_free(glyphs);
    cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
    if (style==WOOD) {
        cairo_set_source_rgba(cr,1,.83,.50,.32);
        cairo_set_line_width(cr,6);
        cairo_stroke_preserve(cr);
        cairo_set_source_rgb(cr,.135,.055,.018);
    } else if (style==WELCOME_RED) cairo_set_source_rgb(cr,.65,.105,.032);
    else if (style==VILLAGE) cairo_set_source_rgb(cr,.08,.063,.042);
    else if (style==UMBER) cairo_set_source_rgb(cr,.415,.185,.054);
    else cairo_set_source_rgb(cr,.118,.074,.025);
    cairo_set_line_width(cr,face==CYRILLIC?2.6:style==VILLAGE?.4:1.55);
    cairo_stroke_preserve(cr);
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
    for (int y=0;y<cairo_image_surface_get_height(im);y++) {
        const uint32_t *r=(const uint32_t*)(p+y*cairo_image_surface_get_stride(im));
        unsigned char rgb[512*3];
        for (int x=0;x<512;x++) {
            rgb[3*x]=r[x]>>16;rgb[3*x+1]=r[x]>>8;rgb[3*x+2]=r[x];
        }
        if (fwrite(rgb,1,sizeof rgb,out)!=sizeof rgb) exit(1);
    }
}
static cairo_t *background(cairo_surface_t *source,cairo_surface_t *im) {
    cairo_t *cr=cairo_create(im);
    cairo_save(cr);
    cairo_scale(cr,512./cairo_image_surface_get_width(source),
                (double)cairo_image_surface_get_height(im)/cairo_image_surface_get_height(source));
    cairo_set_source_surface(cr,source,0,0);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BEST);
    cairo_pattern_set_extend(cairo_get_source(cr),CAIRO_EXTEND_PAD);
    cairo_paint(cr);
    cairo_restore(cr);
    return cr;
}
static void board(cairo_surface_t *wood,cairo_surface_t *im,const Directions *d,int n) {
    cairo_t *cr=background(wood,im);
    switch(n) {
        case 0: inscription(cr,d,d->grove,252,128,337,84,WOOD);break;
        case 1: inscription(cr,d,d->temple,252,128,406,85,WOOD);break;
        case 2: inscription(cr,d,d->lake,252,128,408,85,WOOD);break;
        case 3: glyphs(cr);break;
        case 4: inscription(cr,d,d->city,252,128,368,86,WOOD);break;
        case 5:
            cairo_set_source_rgba(cr,.97,.98,.90,.8);
            cairo_paint(cr);
            inscription(cr,d,d->welcome,256,86,358,44,WELCOME_RED);
            inscription(cr,d,d->grove,256,175,407,93,VILLAGE);
            break;
    }
    if (cairo_status(cr)) exit(1);
    cairo_destroy(cr);
}
static void contest(cairo_surface_t *paper,cairo_surface_t *im,const Directions *d) {
    cairo_t *cr=background(paper,im);
    inscription(cr,d,d->edition,256,124,224,91,UMBER);
    inscription(cr,d,d->annual,256,234,417,81,UMBER);
    const int widths[]={448,415,443};
    for (int i=0;i<3;i++)
        inscription(cr,d,d->title[i],256,405+95*i,widths[i],78,INK);
    cairo_set_source_rgba(cr,.42,.21,.08,.76);
    cairo_rectangle(cr,43,654,426,5);
    cairo_rectangle(cr,43,927,426,5);
    cairo_fill(cr);
    inscription(cr,d,d->at,256,695,185,43,UMBER);
    inscription(cr,d,d->grove,256,771,410,75,INK);
    inscription(cr,d,d->today,256,868,441,66,UMBER);
    inscription(cr,d,d->prizes,256,974,453,57,INK);
    if (cairo_status(cr)) exit(1);
    cairo_destroy(cr);
}
static FILE *openFile(const char *stem,const char *lang) {
    char path[64];
    snprintf(path,sizeof path,"%s.%s.rgb",stem,lang);
    FILE *f=fopen(path,"wb");
    if (!f) {perror(path);exit(1);}
    return f;
}
int main(void) {
    FT_Library library;
    FT_Face faces[FONTS];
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
    cairo_surface_t *wood=cairo_image_surface_create_from_png("Wayboard.png");
    cairo_surface_t *paper=cairo_image_surface_create_from_png("Contest.png");
    cairo_surface_t *im=cairo_image_surface_create(CAIRO_FORMAT_RGB24,512,256);
    cairo_surface_t *poster=cairo_image_surface_create(CAIRO_FORMAT_RGB24,512,1024);
    if (cairo_surface_status(wood) || cairo_surface_status(im) ||
        cairo_surface_status(paper) || cairo_surface_status(poster)) return 1;
    for (size_t i=0;i<sizeof directions/sizeof directions[0];i++) {
        const Directions *d=directions+i;
        FILE *out=openFile("Ways",d->id);
        for (int n=0;n<5;n++) {
            board(wood,im,d,n);
            writeMap(out,im);
        }
        if (fclose(out)) return 1;
        out=openFile("Welcome",d->id);
        board(wood,im,d,5);
        writeMap(out,im);
        if (fclose(out)) return 1;
        out=openFile("Contest",d->id);
        contest(paper,poster,d);
        writeMap(out,poster);
        if (fclose(out)) return 1;
    }
    FILE *out=fopen("Wayboard.rgb","wb");
    if (!out) return 1;
    board(wood,im,NULL,-1);
    writeMap(out,im);
    cairo_surface_destroy(im);
    cairo_surface_destroy(wood);
    cairo_surface_destroy(paper);
    cairo_surface_destroy(poster);
    for (int i=0;i<FONTS;i++) cairo_font_face_destroy(fonts[i]);
    cairo_debug_reset_static_data();
    for (int i=0;i<FONTS;i++) FT_Done_Face(faces[i]);
    FT_Done_FreeType(library);
    return fclose(out)!=0;
}
