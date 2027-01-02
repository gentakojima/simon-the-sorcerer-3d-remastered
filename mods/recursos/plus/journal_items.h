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
static InventoryPair inventoryPair;
static int carriedIndex(BYTE *object) {
    for (int i=0;i<jb.items;i++) if (jb.object[i]==object) return i;
    return -1;
}
static void rememberPair(int source,int target) {
    inventoryPair.pending=0;
    if (source<0 || source>=jb.items || source==target) return;
    for (int i=0;i<jb.items;i++)
        if (!inventoryId(&inventoryPair,i,*(char**)(jb.object[i]+4))) return;
    inventoryPair.source=source;
    inventoryPair.target=target;
    inventoryPair.pending=jb.items;
}
/* Consume a single attempt when UseItem returns to the book. Only an
   actual addition to inventory can earn a successful combination. */
static void readPairResult(void) {
    if (!inventoryPair.pending) return;
    unsigned char matched[JB_LIMIT]={0};
    for (int i=0;i<jb.items;i++) {
        const char *id=*(char**)(jb.object[i]+4);
        if (id && newInventoryItem(&inventoryPair,matched,id))
            jb.products.indices[jb.products.count++]=i;
    }
    inventoryPair.pending=0;
    jb.result=jb.products.count?1:-1;
    if (jb.products.count) jb.item=jb.products.indices[0];
    jb.resultTime=GetTickCount();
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
        rememberPair(twice?jb.doubleSource-1:carriedIndex(jb.hand),index);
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
static ItemIcon draggedIcon;
static int drawBadge(HDC dc,const ItemIcon *item,int cx,int cy,int w) {
    if (!item->w) return 0;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=item->w;b.bmiHeader.biHeight=item->h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    DWORD *data=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&data,NULL,0);
    if (!image) return 0;
    memcpy(data,item->pixels,item->w*item->h*sizeof *data);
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
    int drawn=AlphaBlend(dc,cx-w/2,cy-w/2,w,w,src,0,0,item->w,item->h,
               (BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
    SelectObject(src,old);DeleteDC(src);DeleteObject(image);
    return drawn;
}
static int namedBadge(HDC dc,const char *name,int cx,int cy,int w) {
    ItemIcon item;
    return readItemIcon(name,&item) && drawBadge(dc,&item,cx,cy,w);
}
static void itemBadge(HDC dc,BYTE *obj,int cx,int cy,int w) {
    if (obj) namedBadge(dc,*(char**)(obj+4),cx,cy,w);
}
static void itemIcon(HDC dc,BYTE *obj,int x,int y,int size) {
    itemBadge(dc,obj,x*libroW/1000,y*libroH/1000,size*libroH/1000);
}
/* The large preview follows the selection. This smaller badge stays
   with the held object, even when it is on another inventory page. */
static void combineLink(HDC dc,BYTE *source) {
    if (!source) return;
    COLORREF color=jb.drag.moved?inkBrown:journalLinkStyle(dc,560,730,276,98,JCOMBINE,1);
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
    if (namedBadge(dc,*(char**)(source+4),text.right+gap+icon/2,(row.top+row.bottom)/2,icon))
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
static const COLORREF inkEmerald=RGB(26,94,58);
/* Mark every product in the grid, including a second item such as an
   empty can. Use a check mark so the meaning is not color-dependent. */
static void inventoryCheck(HDC dc,int x,int y) {
    int cx=x*libroW/1000,cy=y*libroH/1000,r=max(6,libroH/48);
    HGDIOBJ pen=SelectObject(dc,GetStockObject(DC_PEN)),brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,inkGold);SetDCBrushColor(dc,inkEmerald);
    Ellipse(dc,cx-r,cy-r,cx+r+1,cy+r+1);
    HPEN tick=CreatePen(PS_SOLID,max(2,r/5),inkLight);
    if (tick) {
        SelectObject(dc,tick);
        MoveToEx(dc,cx-r/2,cy,NULL);LineTo(dc,cx-r/8,cy+r/3);LineTo(dc,cx+r/2,cy-r/3);
    }
    SelectObject(dc,brush);SelectObject(dc,pen);
    if (tick) DeleteObject(tick);
}
static void pairResult(HDC dc) {
    int waiting=inventoryPair.pending,ok=jb.result>0,y=ok || waiting?345:432;
    if (waiting) journalHeading(dc,1,"Combining...");
    else if (ok) {
        ink(dc,550,157,296,67,"It worked!",42,inkEmerald,1);
        ornament(dc,549,231,298,6,inkGold);
    } else journalHeading(dc,1,"No change");
    int ingredients[]={inventoryPair.source,inventoryPair.target};
    for (int i=0;i<2;i++)
        namedBadge(dc,inventoryPair.ids[ingredients[i]],(636+124*i)*libroW/1000,
                   y*libroH/1000,libroH*(ok || waiting?126:153)/1000);
    inscription(dc,cajaLibro(671,y-46,54,92),L"+",64,inkBrown,1,DT_CENTER);
    if (waiting) {
        ornament(dc,584,449,228,7,inkGold);
        inscription(dc,cajaLibro(543,468,310,266),jb.pairLine,28+sizeIndex*4,inkBrown,0,
                    DT_WORDBREAK|DT_CENTER);
        if (jb.pairSpeaking && canSkip) ink(dc,548,755,300,65,"Skip line",30,inkRed,1);
        return;
    }
    if (!ok) {
        ornament(dc,584,566,228,7,inkGold);
        ink(dc,541,590,314,84,"Try another pair.",32,inkBrown,1);
        return;
    }
    ornament(dc,572,483,87,7,inkGold);
    ornament(dc,737,483,87,7,inkGold);
    /* A downward arrow connects the actual ingredients to the new items. */
    POINT arrow[]={{692,441},{704,441},{704,482},{719,482},{698,523},{677,482},{692,482}};
    for (int i=0;i<7;i++) {arrow[i].x=arrow[i].x*libroW/1000;arrow[i].y=arrow[i].y*libroH/1000;}
    HGDIOBJ pen=SelectObject(dc,GetStockObject(DC_PEN)),brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,inkGold);SetDCBrushColor(dc,inkEmerald);Polygon(dc,arrow,7);
    SelectObject(dc,brush);SelectObject(dc,pen);
    int count=min(3,jb.products.count),size=count==1?192:count==2?164:126;
    for (int i=0;i<count;i++) {
        int x=698+(2*i-count+1)*(count==2?62:46);
        itemIcon(dc,jb.object[jb.products.indices[i]],x,646,size);
        inventoryCheck(dc,x+size/5,646+size/3);
    }
    ornament(dc,588,796,220,8,inkGold);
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
    int dragging=jb.drag.moved,source=jb.drag.source-1;
    int target=dragging && jb.hover>=JITEM && jb.hover<JITEM+9?first+jb.hover-JITEM:-1;
    int pair=target>=0 && target<jb.items && target!=source;
    for (int i=0;i<9;i++) {
        int n=first+i,x=155+(i%3)*106,y=254+(i/3)*169;
        /* UseItem may have freed either object before its dialogue ends.
           Only use the copied inventory IDs during that time. */
        if (inventoryPair.pending) {
            itemFrame(dc,x,y,145,n==inventoryPair.target,n==inventoryPair.source);
            if (n<inventoryPair.pending)
                namedBadge(dc,inventoryPair.ids[n],(x+41)*libroW/1000,(y+72)*libroH/1000,115*libroH/1000);
            continue;
        }
        int available=n<jb.items;
        BYTE *obj=available?jb.object[n]:NULL;
        int select=dragging?target==n:jb.item==n;
        itemFrame(dc,x,y,145,available && select,available && (dragging?n==source:obj==jb.hand));
        if (available) {
            jot(cajaLibro(x-3,y-5,88,157),JITEM+i);
            itemIcon(dc,obj,x+41,y+72,115);
            for (int j=0;j<jb.products.count;j++)
                if (jb.products.indices[j]==n) inventoryCheck(dc,x+75,y+13);
        }
    }
    if (inventoryPair.pending) {pairResult(dc);return;}
    int pages=(jb.items+8)/9;
    if (pages>1) journalPager(dc,0,page,pages,"Previous","Next");
    else {
        ornament(dc,160,762,283,5,inkGold);
        if (jb.mouse && jb.items>1)
            ink(dc,146,773,312,63,"Drag one item onto another.",26,inkBrown,0);
        else ink(dc,151,773,302,63,"Choose an item to hold it.",25,inkBrown,0);
    }
    if (jb.result) {pairResult(dc);return;}
    BYTE *obj=jb.object[dragging?(pair?target:source):jb.item];
    journalHeading(dc,1,!dragging && obj==jb.hand?"In hand":"Selected item");
    itemIcon(dc,obj,698,367,211);
    const char *description=*(char**)(obj+0x14);
    WCHAR text[512]={0};
    if (!description || !*description) description=*(char**)(obj+4);
    if (description) MultiByteToWideChar(scriptEncoding(),0,description,-1,text,512);
    inscription(dc,cajaLibro(543,486,310,147),text,33,inkBrown,0,DT_WORDBREAK|DT_CENTER);
    ornament(dc,557,650,282,5,inkGold);
    if (dragging) {
        if (pair) {
            ink(dc,539,659,318,66,"Release to combine.",31,inkEmerald,1);
            combineLink(dc,jb.object[source]);
        } else ink(dc,539,706,318,64,"Drag one item onto another.",28,inkBrown,0);
    } else if (jb.hand!=obj) {
        journalLink(dc,560,659,276,66,"Hold item",JHOLD,1);
        combineLink(dc,jb.hand);
    } else if (jb.items>1) {
        if (jb.mouse) {
            WCHAR help[128];
            localized(help,128,"Right-click another item to combine.");
            inscription(dc,cajaLibro(548,683,300,116),help,28,inkBrown,0,DT_WORDBREAK|DT_CENTER);
        } else ink(dc,539,706,318,64,"Choose another item to combine.",28,inkBrown,0);
    }
}
