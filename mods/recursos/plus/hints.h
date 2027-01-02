/* Mod 028. Cache a small translucent guide. Only blend the rectangle under
   the guide, preserving the scene in the rest of the DirectDraw buffer. */
typedef struct { const char *key,*action; int face; } Hint;
static const Hint keysHelp[]={
    {"Arrows","Move",0},{"Enter","Action",0},{"X","Examine",0},{"Alt","Use",0},
    {"C","Item",0},{"Tab","Look",0},{"Shift","Walk",0},{"Z","Crouch",0},
    {"Space","Inventory",0},{"Esc","Save/Load",0},{"Caps Lock","Sprint",0}
};
static const Hint padHelp[]={
    {"A","Action",1},{"X","Examine",2},{"B","Use",3},{"Y","Inventory",4},
    {"LB/RB","Items",0},{"LT","Look",0},{"RT","Walk",0},{"R3","Crouch",0},{"Menu","Save/Load",0},
    {"L3","Sprint",0}
};
static const Hint eyeHelp[]={{"Click","Examine",0},{"Wheel","Switch target",0}};
static const Hint handHelp[]={{"Click","Inventory",0}};
static const Hint itemHelp[]={{"Click","Inventory",0},{"Wheel","Items",0},{"Right click","Use",0}};
static const Hint aimKeys[]={{"Arrows","Aim",0},{"Enter","Throw",0},{"Alt","Back",0}};
static const Hint aimPad[]={{"A","Throw",1},{"B","Back",3}};
typedef struct { int code,w,h;DWORD *pixels; } HintCache;
static HintCache guide;

static void shape(HDC dc,RECT r,int radius,COLORREF fill,COLORREF edge) {
    HBRUSH b=CreateSolidBrush(fill);
    HPEN pen=CreatePen(PS_SOLID,1,edge);
    HGDIOBJ ob=SelectObject(dc,b),op=SelectObject(dc,pen);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
    SelectObject(dc,ob);SelectObject(dc,op);
    DeleteObject(b);DeleteObject(pen);
}
static void faceKey(HDC dc,RECT r,int index,int device) {
    /* The face order is south, west, east, north, following the physical
       buttons used by SimonPadPlus even on Nintendo controllers. */
    const COLORREF xbox[]={RGB(25,150,52),RGB(19,111,205),RGB(210,46,36),RGB(221,161,10)};
    const COLORREF nintendo[]={RGB(195,147,32),RGB(19,141,81),RGB(206,46,37),RGB(37,102,192)};
    const COLORREF ps[]={RGB(111,180,255),RGB(255,155,201),RGB(255,115,112),RGB(90,237,192)};
    int d=r.bottom-r.top,mid=(r.left+r.right)/2,cy=r.top+d/2,sz=d*22/100;
    if (device==SONY) {
        shape(dc,r,d,RGB(34,34,48),RGB(164,166,183));
        HPEN pen=CreatePen(PS_SOLID,max(2,d/10),ps[index]);
        HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
        if (!index) {
            MoveToEx(dc,mid-sz,cy-sz,NULL);LineTo(dc,mid+sz,cy+sz);
            MoveToEx(dc,mid+sz,cy-sz,NULL);LineTo(dc,mid-sz,cy+sz);
        } else if (index==1) Rectangle(dc,mid-sz,cy-sz,mid+sz+1,cy+sz+1);
        else if (index==2) Ellipse(dc,mid-sz-1,cy-sz-1,mid+sz+1,cy+sz+1);
        else {
            POINT tri[]={{mid,cy-sz-1},{mid+sz+1,cy+sz},{mid-sz-1,cy+sz}};
            Polygon(dc,tri,3);
        }
        SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(pen);
    } else {
        COLORREF face=device==NINTENDO?nintendo[index]:xbox[index];
        shape(dc,r,d,face,RGB(202,203,202));
        const char *letters=device==NINTENDO?"BYAX":"AXBY";
        char letter=letters[index];
        SIZE m;GetTextExtentPoint32A(dc,&letter,1,&m);
        int x=mid-m.cx/2,y=cy-m.cy/2;
        SetTextColor(dc,RGB(43,32,25));TextOutA(dc,x+1,y+1,&letter,1);
        SetTextColor(dc,RGB(255,255,255));TextOutA(dc,x,y,&letter,1);
    }
}
static const char *hintKey(const Hint *hint,int device) {
    if (device==XBOX) {
        if (hint==padHelp+7) return "RS";
        if (hint==padHelp+9) return "LS";
    }
    if (device==SONY) {
        if (hint==padHelp+4) return "L1/R1";
        if (hint==padHelp+5) return "L2";
        if (hint==padHelp+6) return "R2";
        if (hint==padHelp+8) return "Options";
    }
    if (device==NINTENDO) {
        if (hint==padHelp+4) return "L/R";
        if (hint==padHelp+5) return "ZL";
        if (hint==padHelp+6) return "ZR";
        if (hint==padHelp+8) return "+";
    }
    return hint->key;
}
static const char *summonBinding(int device) {
    return device==TECLADO?"G":device==XBOX?"RT+View":device==SONY?"R2+Create":
           device==NINTENDO?"ZR+−":"RT+Back";
}
/* The labels printed on these buttons also occur as translated menu
   commands. "Options" on a PlayStation pad should still read "Options". */
static void bindingLabel(WCHAR *out,int n,const char *label,int device) {
    if (device>=XBOX && device<=GENERICO &&
        (!strcmp(label,"Options") || !strcmp(label,"Menu") || !strcmp(label,"Back"))) {
        MultiByteToWideChar(CP_UTF8,0,label,-1,out,n);
    } else localized(out,n,label);
}
static int buildGuide(int code,int limit,int fairy,unsigned learned) {
    int mouse=dispositivo==RATON,keyboard=dispositivo==TECLADO;
    int sprintHint=sprintEnabled && (learned&CONTROL_SPRINT);
    const char *eyeKey=mouseCamera?"Hold left":"Right click";
    Hint viewHelp[]={{"Click","Examine",0},{eyeKey,"Look / crouch",0},{"Wheel","Switch target",0}};
    Hint crawlHelp[]={{"Click","Move",0},{"Middle click","Stand up",0},{"Right drag","Camera",0}};
    Hint mouseHelp[6]={{"Click",runOnClick?"Run":"Walk",0},{"Double click",runOnClick?"Walk":"Run",0},
                       {mouseCamera?"Hold left":"Hold or right click","Actions",0}};
    int rows=canOfferActions(objectActions,pointerVerb,focusCount)?3:2;
    int crawl=mouse && CAMPO(BYTE,0x2fc);
    if (sprintHint) mouseHelp[rows++]=(Hint){"Middle click","Sprint",0};
    if (focusCount==2) mouseHelp[rows++]=(Hint){"Wheel","Switch target",0};
    if (mouseViewAvailable) mouseHelp[rows++]=(Hint){"Right drag","Camera",0};
    if (pointerVerb) {
        mouseHelp[0].action=pointerVerb==VERB_ACTION?"Action":"Examine";
        mouseHelp[1]=mouseHelp[2];rows=2;
        if (mouseViewAvailable) mouseHelp[rows++]=(Hint){"Right drag","Camera",0};
    }
    Hint aimMouse[]={{mouseLook?"Mouse":"Edges","Aim",0},{"Click","Throw",0},{"Right click","Back",0}};
    Hint look[]={{"Click","Stop looking",0},{"Mouse","Look",0}};
    const Hint *items=keyboard?keysHelp:mouse?(apuntando?look:mouseHelp):padHelp;
    int count=keyboard?10+sprintHint:mouse?(apuntando?1+mouseLook:rows):9+sprintHint;
    if (mouse && hudHover==HUD_HAND) {items=handHelp;count=1;}
    else if (mouse && hudHover) {items=eyeHelp;count=focusCount;}
    if (compactActions && mouse && hudHover==HUD_HAND) {
        items=itemHelp;count=2+usableItem();
    } else if (compactActions && mouse && hudHover==HUD_EYE) {
        if (learned&(CONTROL_LOOK|CONTROL_CROUCH)) {
            if (!(learned&CONTROL_CROUCH)) viewHelp[1].action="Look";
            else if (!(learned&CONTROL_LOOK)) viewHelp[1].action="Crouch";
            items=focusCount?viewHelp:viewHelp+1;count=focusCount+1;
        }
    }
    if (crawl && !apuntando) {
        if (hudHover) {items=crawlHelp+1;count=1+mouseViewAvailable;}
        else if (pointerVerb) mouseHelp[count++]=crawlHelp[1];
        else {items=crawlHelp;count=2+mouseViewAvailable;}
    }
    if (mouse && sight.active && !apuntando) {items=look+1;count=1;}
    if (inChakaraMode(juego)) {
        items=keyboard?aimKeys:mouse?aimMouse:aimPad;
        count=items==aimPad?2:3;
    }
    int h=max(22,alto*38/1000),d=h*78/100,space=max(3,h/5);
    Hint summon={summonBinding(dispositivo),"Fairy",0};
    enum { MAX_HINTS=sizeof keysHelp/sizeof *keysHelp+1 };
    const Hint *tips[MAX_HINTS];
    int visible=0;
    for (int i=0;i<count;i++) {
        const Hint *tip=items+i;
        if ((tip==keysHelp+5 || tip==padHelp+5) && !(learned&CONTROL_LOOK)) continue;
        if ((tip==keysHelp+7 || tip==padHelp+7) && !(learned&CONTROL_CROUCH)) continue;
        tips[visible++]=tip;
    }
    count=visible;
    if (fairy && (items==padHelp || items==keysHelp)) tips[count++]=&summon;
    int w=0,keyWidth[MAX_HINTS],wordWidth[MAX_HINTS];
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return 0;
    HFONT font=NULL;
    HGDIOBJ oldFont=NULL;
    WCHAR keys[MAX_HINTS][64],words[MAX_HINTS][64];
    for (int i=0;i<count;i++) {
        bindingLabel(keys[i],64,hintKey(tips[i],dispositivo),dispositivo);
        localized(words[i],64,tips[i]->action);
    }
    int fs=h*54/100;
    for (;;) {
        font=CreateFontW(-fs,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Arial");
        if (!font) {DeleteDC(dc);return 0;}
        oldFont=SelectObject(dc,font);
        w=space;
        for (int i=0;i<count;i++) {
            SIZE m;
            const WCHAR *key=keys[i],*action=words[i];
            GetTextExtentPoint32W(dc,key,lstrlenW(key),&m);
            keyWidth[i]=tips[i]->face?d:max(d,m.cx+space*2);
            GetTextExtentPoint32W(dc,action,lstrlenW(action),&m);
            wordWidth[i]=m.cx;
            w+=keyWidth[i]+space+wordWidth[i]+space*2;
        }
        if (w<=limit || fs<=8) break;
        SelectObject(dc,oldFont);DeleteObject(font);
        if (space>2 && fs<h*46/100) space--;
        fs--;
    }
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    DWORD *pixels=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    int ok=0;
    if (image && w<=limit) {
        HGDIOBJ old=SelectObject(dc,image);
        memset(pixels,0,w*h*4);
        shape(dc,(RECT){0,0,w,h},h/2,RGB(21,17,30),RGB(141,109,66));
        SetBkMode(dc,TRANSPARENT);
        for (int i=0,x=space;i<count;i++) {
            int k=keyWidth[i],y=(h-d)/2;
            RECT r={x,y,x+k,y+d};
            if (tips[i]->face) faceKey(dc,r,tips[i]->face-1,dispositivo);
            else {
                int running=(tips[i]==padHelp+9 && sprint.pad) ||
                    (tips[i]==mouseHelp+3 && sprintEnabled && andando && corriendo==2) ||
                    (tips[i]==keysHelp+10 && (GetKeyState(VK_CAPITAL)&1));
                shape(dc,r,max(3,d/3),running?RGB(18,107,61):RGB(61,50,62),RGB(183,153,100));
                SetTextColor(dc,RGB(255,232,175));
                DrawTextW(dc,keys[i],-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
            }
            x+=k+space;
            RECT text={x,0,x+wordWidth[i]+1,h};
            SetTextColor(dc,RGB(255,249,228));
            DrawTextW(dc,words[i],-1,&text,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
            x+=wordWidth[i]+2*space;
        }
        GdiFlush();
        DWORD *data=malloc(w*h*4);
        if (data) {
            for (int i=0;i<w*h;i++) {
                DWORD pix=pixels[i]&0xffffff;
                data[i]=tint(pix,!pix?0:pix==0x15111e?191:256);
            }
            free(guide.pixels);guide=(HintCache){code,w,h,data};ok=1;
        }
        SelectObject(dc,old);
    }
    if (image) DeleteObject(image);
    SelectObject(dc,oldFont);DeleteObject(font);DeleteDC(dc);
    return ok;
}
static void blendHint(const HintCache *hint,int left,int top) {
    RECT rect={left,top,left+hint->w,top+hint->h};
    DDSURFACEDESC2 ds={0};ds.dwSize=sizeof ds;
    if (!lockOverlay(&hintBuffer,&rect,&ds)) return;
    if (ds.ddpfPixelFormat.dwRGBBitCount==32) for (int y=0;y<hint->h;y++) {
        DWORD *row=(DWORD*)((BYTE*)ds.lpSurface+y*ds.lPitch);
        for (int x=0;x<hint->w;x++) row[x]=over(hint->pixels[y*hint->w+x],row[x]);
    }
    unlockOverlay(&hintBuffer,&rect);
}
static void drawGuide(void) {
    unsigned learned=tutorialControls();
    if (hudHover==HUD_EYE && !focusCount && !CAMPO(BYTE,0x2fc) &&
        (!compactActions || !(learned&(CONTROL_LOOK|CONTROL_CROUCH)))) return;
    int margin=max(5,alto/80),code=dispositivo+8*apuntando+16*hudHover+128*focusCount+512*runOnClick;
    if (inChakaraMode(juego)) code+=2048;
    if (mouseViewAvailable) code+=16384;
    if (sight.active) code+=262144;
    code+=32768*pointerVerb;
    if (compactActions && hudHover) code+=4096*usableItem();
    if (dispositivo==RATON && CAMPO(BYTE,0x2fc)) code+=8192;
    if (sprintEnabled) code+=1024*(dispositivo==TECLADO?(GetKeyState(VK_CAPITAL)&1):
                                  dispositivo==RATON?(andando && corriendo==2):sprint.pad);
    int fairy=dispositivo!=RATON && canCallFairy();
    if (fairy) code|=524288;
    code|=(int)(learned<<21);
    if ((!guide.pixels || code!=guide.code) && !buildGuide(code,ancho-2*margin,fairy,learned)) return;
    blendHint(&guide,ancho-margin-guide.w,alto-margin-guide.h);
}
