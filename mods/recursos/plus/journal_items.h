/* The live carried-object list has a permanent head followed by nodes
   with the same layout. Never infer possession from files on disk. */
static void readInventory(void) {
    jb.items=0;jb.hand=NULL;
    BYTE *held=CAMPO(BYTE*,0x28c8);
    BYTE **entry=(BYTE**)(juego+0x26ac);
    while (entry && *entry && jb.items<JB_LIMIT) {
        if (*entry==held) {jb.hand=held;jb.item=jb.items;}
        jb.object[jb.items++]=*entry;
        entry=(BYTE**)entry[1];
    }
    jb.item=limitar(jb.item,0,max(0,jb.items-1));
}
static int selectInventory(int index,int combine,int twice) {
    if (!jb.backend || !jb.inGame || index<0 || index>=jb.items) return 0;
    if (combine && (!jb.hand || (!twice && jb.hand==jb.object[index]))) return 0;
    /* A load can leave the suspended book on Options or Disk. Only switch
       an idle page, never a native save dialog or a pending confirmation. */
    if ((FLAG(114)==1 || FLAG(114)==2) && !FLAG(143)) FLAG(114)=0;
    if (FLAG(114)!=0) return 0;
    int offset=index/9*9,n=index%9;
    /* The first page may still have empty slots even at offset zero. */
    if (CAMPO(int,0x28f0)!=offset || CAMPO(BYTE*,0x2904+n*4)!=jb.object[index]) {
        CAMPO(int,0x28f0)=offset;
        ((BookMethod)0x41fae0)(juego);
    }
    if (CAMPO(BYTE*,0x2904+n*4)!=jb.object[index]) return 0;
    CAMPO(int,0x28fc)=0;CAMPO(int,0x28f8)=n;
    if (combine) {
        /* The native double-click path restores the object held before
           the first tap. UseItem runs the game's own combination scripts. */
        *(BYTE*)0x66c094=twice;
        ((BookMethod)0x427af0)(juego);
        return 1;
    }
    if (jb.hand!=jb.object[index]) ((BookMethod)0x426970)(juego);
    jb.hand=CAMPO(BYTE*,0x28c8);
    return 0;
}
/* Original SGI images are bottom-up. Share the premultiplied pixels,
   keeping the decorative backing exclusive to the book and its menus. */
typedef struct { int w,h;DWORD pixels[64*64]; } ItemIcon;
static int readItemIcon(const char *name,ItemIcon *image) {
    if (!name || !*name || strpbrk(name,"/\\:") || strlen(name)>85) return 0;
    char path[112];snprintf(path,sizeof path,"Icons\\%s.rgba",name);
    FILE *f=fopen(path,"rb");
    if (!f) return 0;
    BYTE header[512],planes[4][4096];
    int ok=fread(header,1,512,f)==512 && header[0]==1 && header[1]==218 && !header[2] &&
        header[3]==1 && header[6]==0 && header[8]==0 && header[11]==4;
    int w=ok?header[7]:0,h=ok?header[9]:0;
    if (!w || !h || w>64 || h>64 || header[10]) ok=0;
    for (int i=0;ok && i<4;i++) ok=fread(planes[i],1,w*h,f)==(unsigned)(w*h);
    fclose(f);
    if (!ok) return 0;
    image->w=w;image->h=h;
    for (int k=0;k<w*h;k++) {
        DWORD a=planes[3][k];
        image->pixels[k]=(a<<24)|((planes[0][k]*a/255)<<16)|((planes[1][k]*a/255)<<8)|(planes[2][k]*a/255);
    }
    return 1;
}
static int namedBadge(HDC dc,const char *name,int cx,int cy,int w) {
    ItemIcon item;
    if (!readItemIcon(name,&item)) return 0;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=item.w;b.bmiHeader.biHeight=item.h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    DWORD *data=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&data,NULL,0);
    if (!image) return 0;
    memcpy(data,item.pixels,item.w*item.h*sizeof *data);
    /* Dark enamel beneath the icon keeps a gold key or pale jewel
       legible against the cream paper. */
    int r=w*53/100;
    HGDIOBJ border=SelectObject(dc,GetStockObject(NULL_PEN)),fill=SelectObject(dc,GetStockObject(DC_BRUSH));
    const COLORREF medal[]={RGB(133,72,26),RGB(239,193,101),RGB(78,39,26),RGB(50,36,57)};
    for (int i=0;i<4;i++) {
        int a=r-i*max(1,r/29);
        SetDCBrushColor(dc,medal[i]);
        Ellipse(dc,cx-a,cy-a,cx+a,cy+a);
    }
    SelectObject(dc,border);SelectObject(dc,fill);
    HDC src=CreateCompatibleDC(dc);
    if (!src) {DeleteObject(image);return 0;}
    HGDIOBJ old=SelectObject(src,image);
    int drawn=AlphaBlend(dc,cx-w/2,cy-w/2,w,w,src,0,0,item.w,item.h,
               (BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
    SelectObject(src,old);DeleteDC(src);DeleteObject(image);
    return drawn;
}
static void itemBadge(HDC dc,BYTE *obj,int cx,int cy,int w) {
    if (obj) namedBadge(dc,*(char**)(obj+4),cx,cy,w);
}
static void itemIcon(HDC dc,BYTE *obj,int x,int y,int size) {
    itemBadge(dc,obj,x*libroW/1000,y*libroH/1000,size*libroH/1000);
}
/* The large preview follows the selection. This smaller badge stays
   with the held object, even when it is on another inventory page. */
static void combineLink(HDC dc) {
    if (!jb.hand) return;
    COLORREF color=journalLinkStyle(dc,560,730,276,98,JCOMBINE,1);
    RECT row=cajaLibro(584,732,228,86);
    WCHAR label[64];
    localized(label,64,"Combine with");
    int icon=libroH*70/1000,gap=max(4,libroH/60);
    /* Centre the translated label and badge together. Reserve the full
       badge before fitting longer labels in the space left for text. */
    HFONT font=journalFont(33,1);
    SIZE ext={0};
    if (font) {
        HGDIOBJ old=SelectObject(dc,font);
        GetTextExtentPoint32W(dc,label,lstrlenW(label),&ext);
        SelectObject(dc,old);
        DeleteObject(font);
    }
    int width=row.right-row.left;
    int group=ext.cx?min(width,ext.cx+gap+icon):width;
    RECT text=row;
    text.left+=(width-group)/2;
    text.right=text.left+group-icon-gap;
    if (namedBadge(dc,*(char**)(jb.hand+4),text.right+gap+icon/2,(row.top+row.bottom)/2,icon))
        inscription(dc,text,label,33,color,1,DT_CENTER);
    else
        ink(dc,584,732,228,86,"Combine with held item",33,color,1);
}
static void itemFrame(HDC dc,int x,int y,int size,int selected,int held) {
    RECT r=cajaLibro(x,y,size*9/16,size);
    HPEN pen=CreatePen(PS_SOLID,max(1,libroH*(selected?4:2)/1000),
        selected?inkRed:held?RGB(56,102,64):RGB(178,124,62));
    HGDIOBJ old=SelectObject(dc,pen),brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    int edge=libroH/45,inset=max(2,libroH/170);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,edge,edge);
    if (selected || held) {
        InflateRect(&r,-inset,-inset);
        SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,inkGold);
        RoundRect(dc,r.left,r.top,r.right,r.bottom,edge/2,edge/2);
    }
    SelectObject(dc,brush);SelectObject(dc,old);DeleteObject(pen);
    if (held) ornament(dc,x+size*9/32-23,y+size,46,9,RGB(34,97,66));
}
static void journalItems(HDC dc) {
    int page=jb.item/9,first=page*9;
    journalHeading(dc,0,"Inventory");
    if (!jb.items) {
        ink(dc,142,398,320,70,"Your inventory is empty.",35,inkBrown,1);
        ink(dc,142,469,320,70,"Pick up an item to see it here.",30,inkBrown,0);
        journalHeading(dc,1,"In hand");
        ornament(dc,648,374,100,12,inkGold);
        ink(dc,538,459,320,62,"Choose an item to hold it.",30,inkBrown,0);
        ornament(dc,648,606,100,12,inkGold);
        return;
    }
    for (int i=0;i<9;i++) {
        int n=first+i,x=155+(i%3)*106,y=254+(i/3)*169;
        int available=n<jb.items;
        BYTE *obj=available?jb.object[n]:NULL;
        itemFrame(dc,x,y,145,available && jb.item==n,available && obj==jb.hand);
        if (available) {
            jot(cajaLibro(x-3,y-5,88,157),JITEM+i);
            itemIcon(dc,obj,x+41,y+72,115);
        }
    }
    int pages=(jb.items+8)/9;
    if (pages>1) journalPager(dc,0,page,pages,"Previous","Next");
    else {
        ornament(dc,160,762,283,5,inkGold);
        ink(dc,151,773,302,63,"Choose an item to hold it.",25,inkBrown,0);
    }
    BYTE *obj=jb.object[jb.item];
    journalHeading(dc,1,obj==jb.hand?"In hand":"Selected item");
    itemIcon(dc,obj,698,367,211);
    const char *description=*(char**)(obj+0x14);
    WCHAR text[512]={0};
    if (!description || !*description) description=*(char**)(obj+4);
    if (description) MultiByteToWideChar(scriptEncoding(),0,description,-1,text,512);
    inscription(dc,cajaLibro(543,486,310,147),text,33,inkBrown,0,DT_WORDBREAK|DT_CENTER);
    ornament(dc,557,650,282,5,inkGold);
    if (jb.hand!=obj) {
        journalLink(dc,560,659,276,66,"Hold item",JHOLD,1);
        combineLink(dc);
    } else if (jb.items>1) {
        ink(dc,539,706,318,64,"Choose another item to combine.",28,inkBrown,0);
    }
}
