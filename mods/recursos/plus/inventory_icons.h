/* 108, 112. A view into immutable, top-down premultiplied pixels. Atlas cells
   keep the stride of their sheet. Dragging only copies this small view. */
enum { ICON_SIDE=256, ICON_CACHE=1024 };
typedef struct { int w,h,stride; const DWORD *pixels; } ItemIcon;
static struct { char id[86]; ItemIcon icon; } itemIcons[ICON_CACHE];
static int inventoryHD,hdIcons,cachedIcons;

static int validIconName(const char *id) {
    return id && *id && !strpbrk(id,"/\\:") && strlen(id)<sizeof itemIcons[0].id;
}
static const char *iconId(const char *id) {
    /* Scene focus and inventory sometimes use distinct names for the
       same artwork. Keep the aliases exact, including the gem colours. */
    static const char *const aliases[][2]={
        {"stockskeys","stocks_keys"},{"seeds","bird_seed"},
        {"la_hedgehog","FatHHBoy"},{"feeblefiles","FeebleCD"},{"groat","GoldPiece"},
        {"la_GemBlue","GemBlue"},{"la_GemGreen","GemGreen"},
        {"la_GemYellow","GemYellow"},{"la_GemRed","GemRed"}
    };
    for (unsigned i=0;i<sizeof aliases/sizeof *aliases;i++)
        if (!stricmp(id,aliases[i][0])) return aliases[i][1];
    return id;
}
static void readIconSheet(const char *index,const WCHAR *png,int cols,int rows) {
    FILE *f=fopen(index,"rb");
    if (!f) return;
    char line[88];
    int count=0;
    while (fgets(line,sizeof line,f)) {
        line[strcspn(line,"\r\n")]=0;
        if (count>=cols*rows || cachedIcons+count>=ICON_CACHE || !validIconName(line)) {
            count=0;
            break;
        }
        strcpy(itemIcons[cachedIcons+count++].id,iconId(line));
    }
    if (ferror(f)) count=0;
    fclose(f);
    if (!count) return;
    Picture pic=loadPicture(png,cols*ICON_SIDE,rows*ICON_SIDE);
    if (!pic.pixels) return;
    for (int i=0;i<count;i++) {
        const DWORD *p=pic.pixels+ICON_SIDE*((i/cols)*pic.w+i%cols);
        itemIcons[cachedIcons++].icon=(ItemIcon){ICON_SIDE,ICON_SIDE,pic.w,p};
    }
}
static void loadInventoryIcons(void) {
    /* Earlier entries win. A missing or malformed sheet is independent
       of the other sheet and of the original Icons directory. */
    readIconSheet("InventoryText.txt",L"InventoryText.png",5,4);
    readIconSheet("InventoryHD.txt",L"InventoryHD.png",12,14);
    hdIcons=cachedIcons;
}
static inline void loadWorldIcons(void) {
    /* CTRLNode names drive the native focus slots and the mouse preview.
       Keep the same lookup for the items Simon can also pick up. */
    readIconSheet("WorldText.txt",L"WorldText.png",6,4);
    readIconSheet("WorldHD.txt",L"WorldHD.png",16,15);
    hdIcons=cachedIcons;
}

/* Original SGI images are bottom-up. Convert once on first use. */
static ItemIcon originalIcon(const char *name) {
    char path[112];snprintf(path,sizeof path,"Icons\\%s.rgba",name);
    FILE *f=fopen(path,"rb");
    if (!f) return (ItemIcon){0};
    BYTE header[512];
    static BYTE planes[4][4096];
    int ok=fread(header,1,512,f)==512 && header[0]==1 && header[1]==218 && !header[2] &&
        header[3]==1 && header[6]==0 && header[8]==0 && header[11]==4;
    int w=ok?header[7]:0,h=ok?header[9]:0;
    if (!w || !h || w>64 || h>64 || header[10]) ok=0;
    for (int i=0;ok && i<4;i++) ok=fread(planes[i],1,w*h,f)==(unsigned)(w*h);
    fclose(f);
    DWORD *pixels=ok?malloc(w*h*sizeof *pixels):NULL;
    if (!pixels) return (ItemIcon){0};
    for (int y=0;y<h;y++) for (int x=0;x<w;x++) {
        int k=(h-1-y)*w+x;
        DWORD a=planes[3][k];
        pixels[y*w+x]=(a<<24)|((planes[0][k]*a/255)<<16)|((planes[1][k]*a/255)<<8)|(planes[2][k]*a/255);
    }
    return (ItemIcon){w,h,w,pixels};
}
static const ItemIcon *lookupIcon(const char *name,int hdOnly) {
    if (!validIconName(name)) return NULL;
    const char *id=iconId(name);
    for (int i=0;i<(hdOnly?hdIcons:cachedIcons);i++)
        if (!stricmp(itemIcons[i].id,id))
            return itemIcons[i].icon.pixels?&itemIcons[i].icon:NULL;
    /* Cache misses too. A missing image must not reopen a file each frame. */
    if (hdOnly || cachedIcons>=ICON_CACHE) return NULL;
    int i=cachedIcons++;
    strcpy(itemIcons[i].id,id);
    itemIcons[i].icon=originalIcon(id);
    if (name!=id && !itemIcons[i].icon.pixels) itemIcons[i].icon=originalIcon(name);
    return itemIcons[i].icon.pixels?&itemIcons[i].icon:NULL;
}
static int readItemIcon(const char *name,ItemIcon *image) {
    const ItemIcon *icon=lookupIcon(name,0);
    *image=icon?*icon:(ItemIcon){0};
    return icon!=NULL;
}

static DWORD iconMix(DWORD a,DWORD b,unsigned weight) {
    DWORD rb=((a&0xff00ff)*(256-weight)+(b&0xff00ff)*weight)>>8;
    DWORD ag=(((a>>8)&0xff00ff)*(256-weight)+((b>>8)&0xff00ff)*weight);
    return (rb&0xff00ff)|(ag&0xff00ff00);
}
static DWORD iconSample(const ItemIcon *icon,int x,int y,int w,int h) {
    int u=limitar((2*x+1)*128*icon->w/w-128,0,(icon->w-1)*256);
    int v=limitar((2*y+1)*128*icon->h/h-128,0,(icon->h-1)*256);
    int x0=u>>8,x1=min(x0+1,icon->w-1),y0=v>>8,y1=min(y0+1,icon->h-1);
    const DWORD *a=icon->pixels+y0*icon->stride;
    const DWORD *b=icon->pixels+y1*icon->stride;
    return iconMix(iconMix(a[x0],a[x1],u&255),iconMix(b[x0],b[x1],u&255),v&255);
}
