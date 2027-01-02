/* 081. A short list of verbs beside the pointer. The held icon is read
   from the same inventory record as the journal. Build only on changes. */
#include "action_art.h"
static int paintActions(HintCache *cache,int hot) {
    static const char *names[]={"Action","Examine","Use","Look","Crouch","Call the Fairy Godmother"};
    int w=popup.w,h=popup.h,u=popup.row,p=popup.pad;
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof b.bmiHeader;
    b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    HDC dc=CreateCompatibleDC(NULL);
    if (!dc) return 0;
    DWORD *pixels=NULL;
    HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
    if (!image) {DeleteDC(dc);return 0;}
    HGDIOBJ old=SelectObject(dc,image);
    const ActionArt *art=actionArt(u,p);
    for (int i=0;i<popup.count;i++) {
        int id=actionAt(&popup,i),y=p+i*u;
        actionLeather(art,pixels+y*w,w,p,id==hot);
        actionCameo(art,pixels,w,id,p+u/2,y+u/2,id==hot);
    }
    actionFrame(art,pixels,w,h,p);
    SetBkMode(dc,TRANSPARENT);
    WCHAR label[ACT_COUNT][64];
    for (int i=0;i<popup.count;i++) {
        int id=actionAt(&popup,i);
        localized(label[i],64,id==ACT_CROUCH && CAMPO(BYTE,0x2fc)?"Stand up":names[id]);
    }
    /* Pick one type size for every row, including the highlighted one. */
    int size=u*46/100,left=u+p+u/10,right=w-p-u;
    HFONT font;
    HGDIOBJ oldFont;
    for (;;) {
        font=CreateFontW(-size,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_ROMAN,L"Georgia");
        oldFont=SelectObject(dc,font);
        int width=0;
        for (int i=0;i<popup.count;i++) {
            SIZE extent={0};
            GetTextExtentPoint32W(dc,label[i],lstrlenW(label[i]),&extent);
            width=max(width,extent.cx);
        }
        if (width<=right-left || size<=9) break;
        SelectObject(dc,oldFont);DeleteObject(font);size--;
    }
    for (int i=0;i<popup.count;i++) {
        int id=actionAt(&popup,i),y=p+i*u;
        RECT text={left,y,right,y+u};
        UINT flags=DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX;
        RECT shade=text;
        OffsetRect(&shade,1,max(1,u/28));
        SetTextColor(dc,RGB(14,5,3));
        DrawTextW(dc,label[i],-1,&shade,flags);
        SetTextColor(dc,id==hot?RGB(255,230,145):RGB(255,239,198));
        DrawTextW(dc,label[i],-1,&text,flags);
    }
    GdiFlush();
    DWORD *data=malloc(w*h*4);
    if (data) {
        for (int i=0;i<w*h;i++) data[i]=pixels[i]&0xffffff;
        free(cache->pixels);*cache=(HintCache){hot,w,h,data};
    }
    SelectObject(dc,oldFont);DeleteObject(font);
    SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);
    return data!=NULL;
}
static void drawActions(void) {
    static HintCache cache;
    int hot=casilla();
    if ((!cache.pixels || actionDirty || cache.code!=hot) && !paintActions(&cache,hot)) {
        dismissActions();
        return;
    }
    actionDirty=0;
    blendHint(&cache,popup.left,popup.top);
}
