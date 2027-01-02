/* Small generated fixtures only. The PNG loader supplies the same top-down
   premultiplied pixel layout as Windows Imaging Component. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wchar.h>
typedef uint8_t BYTE;
typedef uint32_t DWORD;
typedef wchar_t WCHAR;
typedef struct { int w,h; DWORD *pixels; } Picture;
#define min(a,b) ((a)<(b)?(a):(b))
#define stricmp strcasecmp
static int limitar(int i,int low,int high) {return i<low?low:min(high,i);}
static int reads,decodes,missingTranslation;
static Picture loadPicture(const WCHAR *name,int w,int h) {
    int world=!wcsncmp(name,L"World",5);
    int text=!wcscmp(name,world?L"WorldText.png":L"InventoryText.png");
    assert(text || !wcscmp(name,world?L"WorldHD.png":L"InventoryHD.png"));
    if (world) assert(w==(text?1536:4096) && h==(text?1024:3840));
    else assert(w==(text?1280:3072) && h==(text?1024:3584));
    if (world && text && missingTranslation) return (Picture){0};
    DWORD *p=calloc(w*h,sizeof *p);
    assert(p);
    /* Different colours at the same ID in the two sheets. */
    p[0]=text?0xff00ff00:0xffff0000;
    p[256*w+256]=0xff333300;
    p[511*w+511]=0xff444400;
    decodes++;
    return (Picture){w,h,p};
}
static FILE *fixture(const char *name,const char *mode) {
    assert(!strcmp(mode,"rb"));
    FILE *f=tmpfile();
    assert(f);
    reads++;
    if (!strcmp(name,"InventoryText.txt")) fputs("YoYo\r\n",f);
    else if (!strcmp(name,"InventoryHD.txt"))
        fputs("yoyo\nbird_seed\nstocks_keys\nFatHHBoy\nFeebleCD\nGoldPiece\n"
              "GemBlue\nGemGreen\nGemRed\nGemYellow\nk\nl\nm\nn",f);
    else if (!strcmp(name,"WorldText.txt")) fputs("la_wantedposter\n",f);
    else if (!strcmp(name,"WorldHD.txt"))
        fputs("la_wantedposter\naltar\nfairy\nla_telephone\nbarman\nfire\nsky\n"
              "rebirthdoor\nla_druid\nla_warehouseDoor\npostbox\nla_gong\nchimney\n"
              "golemroomdoor\ngemhead\nla_peachtree\ncalypso\ngolem\n",f);
    else if (!strcmp(name,"invalid.txt")) fputs("a\n\nb\n",f);
    else if (!strcmp(name,"overflow.txt")) fputs("one\ntwo\n",f);
    else if (!strcmp(name,"Icons\\Old.rgba")) {
        /* 1x2 bottom-up image, red below a half transparent green. */
        BYTE pixels[520]={1,218,0,1,0,3,0,1,0,2,0,4,
                          [512]=255,0,0,255,0,0,255,128};
        assert(fwrite(pixels,1,sizeof pixels,f)==sizeof pixels);
    } else {fclose(f);return NULL;}
    rewind(f);
    return f;
}
#define fopen fixture
#include "recursos/plus/inventory_icons.h"
#undef fopen

int main(void) {
    ItemIcon item;
    assert(!inventoryHD && !lookupIcon("yoyo",1) && !reads);
    readIconSheet("invalid.txt",L"invalid.png",12,14);
    readIconSheet("overflow.txt",L"invalid.png",1,1);
    assert(!decodes && !cachedIcons);
    loadInventoryIcons();
    assert(decodes==2 && hdIcons==15);
    assert(readItemIcon("YOYO",&item) && item.stride==1280);
    assert(iconSample(&item,0,0,256,256)==0xff00ff00);
    assert(lookupIcon("seeds",1)==lookupIcon("Bird_Seed",1) && lookupIcon("seeds",1));
    assert(lookupIcon("StocksKeys",1)==lookupIcon("stocks_keys",1) && lookupIcon("stockskeys",1));
    const char *names[]={"LA_HEDGEHOG","feeblefiles","groat","la_GemBlue","la_GemGreen","la_GemRed","la_GemYellow"};
    for (int i=0;i<7;i++) assert(lookupIcon(names[i],1)==&itemIcons[4+i].icon);
    assert(!lookupIcon("groatsbox",1) && !lookupIcon("la_GemUnknown",1));
    assert(readItemIcon("N",&item) && item.stride==3072);
    assert(iconSample(&item,0,0,256,256)==0xff333300);
    assert(iconSample(&item,255,255,256,256)==0xff444400);
    const ItemIcon *gem=lookupIcon("la_GemGreen",1);
    assert(!lookupIcon("golem",1));
    loadWorldIcons();
    assert(decodes==4 && hdIcons==34 && lookupIcon("la_warehousedoor",1));
    assert(readItemIcon("LA_WANTEDPOSTER",&item) && item.stride==1536);
    assert(iconSample(&item,0,0,256,256)==0xff00ff00);
    assert(readItemIcon("Golem",&item) && item.stride==4096);
    assert(iconSample(&item,0,0,256,256)==0xff333300);
    assert(iconSample(&item,255,255,256,256)==0xff444400);
    assert(lookupIcon("la_GemGreen",1)==gem);
    int before=reads;
    assert(!lookupIcon("Old",1) && !lookupIcon("../Old",0) && reads==before);
    assert(readItemIcon("Old",&item) && item.w==1 && item.h==2);
    assert(iconSample(&item,0,0,1,2)==0x80008000);
    assert(iconSample(&item,0,1,1,2)==0xffff0000);
    assert(readItemIcon("old",&item) && reads==before+1);
    assert(!readItemIcon("Missing",&item) && !item.w);
    assert(!readItemIcon("MISSING",&item) && reads==before+2);
    assert(!lookupIcon("Old",1) && decodes==4);
    free((void*)itemIcons[0].icon.pixels);
    free((void*)itemIcons[1].icon.pixels);
    free((void*)itemIcons[15].icon.pixels);
    free((void*)itemIcons[16].icon.pixels);
    free((void*)lookupIcon("Old",0)->pixels);
    /* World icons alone still load if the language-specific PNG is missing. */
    cachedIcons=hdIcons=0;
    missingTranslation=1;
    loadWorldIcons();
    assert(hdIcons==18 && !lookupIcon("YoYo",1));
    assert(readItemIcon("la_wantedposter",&item) && item.stride==4096);
    assert(iconSample(&item,0,0,256,256)==0xffff0000);
    free((void*)itemIcons[0].icon.pixels);
    return 0;
}
