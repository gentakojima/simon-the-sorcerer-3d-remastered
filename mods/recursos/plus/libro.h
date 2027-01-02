/* Append fields to keep older settings files readable. */
enum { FPS_COUNTER=17, FPS_LIMIT=18, RUN_ON_CLICK=19, CAMERA_CONTROLS=20, HD_TEXTURES=21, NOPC=22 };
static int optionRows(int side) {return side?6:7+!!frameLimiter;}
static int optionCount(void) {return optionRows(1)+optionRows(0);}
static char valores[NOPC+1], originales[NOPC+1];
static int tocado[NOPC], listoLibro;
static const char *nombres[NOPC]={
    "Resolution", "Full screen", "Subtitles", "Control hints",
    NULL, NULL, "Button layout", "On launch", NULL, "Loading audio",
    NULL, NULL, NULL, NULL, "Text size", "Text background", NULL, "Show FPS", "FPS limit",
    "Run on single click", "Movement", "HD textures"
};
static int optionKey(int pos) {
    static const int order[]={0,1,2,14,15,FPS_COUNTER,FPS_LIMIT,HD_TEXTURES,
                              3,CAMERA_CONTROLS,RUN_ON_CLICK,6,7,9};
    return order[pos+(!frameLimiter && pos>=6)];
}
static void optionName(int k,char *text,size_t n) {
    int restart=k==0 || k==1 || k==7 || k==9 || k==HD_TEXTURES;
    snprintf(text,n,"%s%s",translated(nombres[k]),restart?" *":"");
}
static const char *res[]={"1280 × 720","1366 × 768","1600 × 900","1920 × 1080",
    "2560 × 1080","2560 × 1440","3440 × 1440","3840 × 1600","3840 × 2160","5120 × 2160",
    "1280 × 800","1440 × 900","1680 × 1050","1920 × 1200","2560 × 1600","3840 × 2400"};
static const char *perfiles[]={"Auto","Xbox","PlayStation","Nintendo","Generic"};
static const char *arranques[]={"Main menu","Saved games"};
static const char *sonidos[]={"Chapter start","Silent","Original","Glass only","Short"};
enum { RES_COUNT=sizeof res/sizeof res[0] };
static const char optionDigits[]="0123456789ABCDEF";
_Static_assert(RES_COUNT<=sizeof optionDigits-1,"Book settings use one hex digit per option");
static const int maximos[NOPC]={RES_COUNT,2,2,2,2,2,5,2,3,5,2,2,2,2,3,4,2,2,LIMIT_COUNT,2,2,2};
static int libroX,libroY,libroW,libroH;

static int optionValue(char code) {
    const char *digit=strchr(optionDigits,code);
    return digit?(int)(digit-optionDigits):-1;
}

static int readSettings(void) {
    if (listoLibro) return 1;
    DWORD count=GetEnvironmentVariableA("SIMON_PAGINAS",originales,sizeof originales);
    if (count<FPS_LIMIT || count>NOPC) return 0;
    if (count==FPS_LIMIT) originales[FPS_LIMIT]='0'+frameIndex;
    if (count<=RUN_ON_CLICK) originales[RUN_ON_CLICK]='0'+runOnClick;
    if (count<=CAMERA_CONTROLS) originales[CAMERA_CONTROLS]='0'+cameraControls;
    if (count<=HD_TEXTURES) originales[HD_TEXTURES]='1';
    for (int i=0;i<NOPC;i++) {
        int value=optionValue(originales[i]);
        if (value<0 || value>=maximos[i]) return 0;
    }
    memcpy(valores,originales,sizeof valores);
    listoLibro=1;
    return 1;
}
static void changeOption(int pos,int delta) {
    if (pos<0 || pos>=optionCount()) return;
    int k=optionKey(pos),n=maximos[k];
    valores[k]=optionDigits[(optionValue(valores[k])+delta+n)%n];
    /* A temporary window can have a saved full-screen preference. Choosing
       a specific size in the book must also persist windowed mode. */
    if (k==0) {valores[1]='0';tocado[1]=1;}
    if (k==FPS_COUNTER) showFPS=valores[k]=='1';
    if (k==FPS_LIMIT) setFrameIndex(valores[k]-'0');
    if (k==RUN_ON_CLICK) runOnClick=valores[k]=='1';
    if (k==CAMERA_CONTROLS) cameraControls=valores[k]=='1';
    tocado[k]=1;
}
static const char *etiquetaOpcion(int i) {
    const char *sizes[]={"Medium","Large","Extra large"};
    const char *shades[]={"Off","Light","Dark","Solid"};
    int v=optionValue(valores[i]);
    switch(i) {
        case 0: return valores[1]=='1'?"Native":res[v];
        case 6: return perfiles[v];
        case 7: return arranques[v];
        case 9: return sonidos[v];
        case 14: return sizes[v];
        case 15: return shades[v];
        case CAMERA_CONTROLS: return v?"Camera relative":"Tank";
        case FPS_LIMIT: {
            static char label[16];
            if (!frameRates[v]) return "Unlimited";
            snprintf(label,sizeof label,"%d FPS",frameRates[v]);
            return label;
        }
        default: return v?"On":"Off";
    }
}
static void guardarLibro(void) {
    char ajustes[NOPC+1]={0};
    for (int i=0;i<NOPC;i++) ajustes[i]=tocado[i]?valores[i]:'-';
    FILE *f=fopen("LibroRemastered.tmp","wb");
    if (f) {
        int ok=fputs(ajustes,f)>=0;
        if (!fclose(f) && ok)
            MoveFileExA("LibroRemastered.tmp","LibroRemastered.ini",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
    sizeIndex=valores[14]-'0';
    shadeIndex=valores[15]-'0';
    textos=valores[2]-'0';
    ayuda=valores[3]-'0';
    perfil=valores[6]-'0';
    CAMPO(BYTE,0x644)=(BYTE)textos;
}

static RECT cajaLibro(int x,int y,int w,int h) {
    return (RECT){x*libroW/1000,y*libroH/1000,(x+w)*libroW/1000,(y+h)*libroH/1000};
}
static int bajoPuntero(int x,int y) {
    x=(x-libroX)*1000/libroW; y=(y-libroY)*1000/libroH;

    if (y<249 || y>=771) return -1;
    if (x>=156 && x<=467) return (y-249)*optionRows(0)/522;
    if (x>=533 && x<=844) return optionRows(0)+(y-249)*optionRows(1)/522;
    return -1;
}
static void pagina(Surf *hojas,HBITMAP fondoHD,int elegido) {
    HDC dc;
    if (FAILED(IDirectDrawSurface4_GetDC(hojas,&dc))) return;
    HDC origen=CreateCompatibleDC(dc);
    HGDIOBJ viejo=SelectObject(origen,fondoHD);
    BITMAP bm;
    GetObject(fondoHD,sizeof bm,&bm);
    SetStretchBltMode(dc,HALFTONE);
    SetBrushOrgEx(dc,0,0,NULL);
    StretchBlt(dc,0,0,libroW,libroH,origen,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
    SelectObject(origen,viejo);DeleteDC(origen);
    COLORREF tinta=RGB(64,35,19), vino=RGB(115,34,24), oro=RGB(175,117,43);
    for (int i=0;i<2;i++) {
        int x=i?533:156;
        rotulo(dc,cajaLibro(x,108,311,40),i?"II    ·    REMASTERED":"I    ·    REMASTERED",libroH/44,vino);
        rotulo(dc,cajaLibro(x,150,311,64),i?"Controls & game":"Display & text",libroH/22,tinta);
        fondo(dc,cajaLibro(x+30,226,251,2),oro);
        int rows=optionRows(i),height=522/rows-10;
        for (int j=0;j<rows;j++) {
            int pos=optionRows(0)*i+j,k=optionKey(pos),y=249+j*522/rows,sel=pos==elegido;
            RECT fila=cajaLibro(x,y,311,height);
            if (sel) shape(dc,fila,libroH/51,vino,oro);
            RECT nombre=cajaLibro(x+3,y,172,height),texto=cajaLibro(x+176,y,134,height);
            char label[256];optionName(k,label,sizeof label);
            rotulo(dc,nombre,label,libroH/31,sel?RGB(255,235,184):tinta);
            rotulo(dc,texto,etiquetaOpcion(k),libroH/31,sel?RGB(255,246,211):vino);
        }
        fondo(dc,cajaLibro(x+30,786,251,2),oro);
    }
    rotulo(dc,cajaLibro(154,801,315,54),"Click or use the arrow keys",libroH/39,tinta);
    rotulo(dc,cajaLibro(530,801,321,54),"* Restart required",libroH/41,vino);
    IDirectDrawSurface4_ReleaseDC(hojas,dc);
}
static int entradaLibro(void) {
    const BYTE teclas[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_LBUTTON,
                         VK_ESCAPE,VK_SPACE,VK_F2,'X',VK_RBUTTON,VK_TAB,VK_LCONTROL};
    int r=0;
    for (unsigned i=0;i<sizeof teclas;i++)
        if (GetAsyncKeyState(teclas[i])&0x8000) r|=1<<i;
    if ((r&(32|1024)) && !cursorOverGame()) r&=~(32|1024);
    return r;
}
static void verLibro(void) {
    benchmarkPaused=1;
    if (!readSettings()) return;
    HBITMAP fondoHD=(HBITMAP)LoadImageW(NULL,L"LibroHD.bmp",IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
    if (!fondoHD) return;
    libroW=min(ancho,alto*16/9);libroH=min(alto,ancho*9/16);
    libroX=(ancho-libroW)/2;libroY=(alto-libroH)/2;
    Surf *hojas=lienzo(libroW,libroH);
    if (!hojas) {DeleteObject(fondoHD);return;}
    alPulsar=andando=mantener=apuntando=0;
    memset(hasta,0,sizeof hasta);
    emitir();
    RECT r={libroX,libroY,libroX+libroW,libroY+libroH};
    DDBLTFX fx={0};fx.dwSize=sizeof fx;
    int sel=0,anteriorLibro=entradaLibro(),sucio=1,terminar=0,cambios=0;
    int x0=px,y0=py,cursorActivo=dispositivo==RATON;
    DWORD ultimo=0;
    int next=CLOSE_BOOK,historyKey=historyDown();
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg,NULL,0,0,PM_REMOVE)) {
            if (msg.message==WM_QUIT || msg.message==WM_CLOSE) {
                PostMessageW(*(HWND*)0x68f1c8,WM_CLOSE,0,0);
                goto fin;
            }
            if (msg.message<WM_KEYFIRST || msg.message>WM_KEYLAST) DispatchMessageW(&msg);
        }
        DWORD pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        if (pid!=GetCurrentProcessId()) {Sleep(40);anteriorLibro=entradaLibro();continue;}
        int teclas=entradaLibro(), disparo=teclas & ~anteriorLibro;
        anteriorLibro=teclas;
        if (terminar) {
            if (!teclas || GetTickCount()-ultimo>1200) break;
            Sleep(10);continue;
        }
        POINT pt;
        if (gameCursor(&pt)) {
            px=limitar(pt.x,0,ancho-1);py=limitar(pt.y,0,alto-1);
        }
        int tab=overTab(1);
        int hist=historyDown();
        if (historyEnabled && ((hist && !historyKey) || ((disparo&32) && tab==HISTORY))) {
            showHistory();anteriorLibro=entradaLibro();sucio=1;
            historyKey=historyDown();
            continue;
        }
        historyKey=hist;
        int hit=tab==CLOSE_BOOK?optionCount():tab?-1:bajoPuntero(px,py);
        if (px!=x0 || py!=y0 || disparo&32) {
            x0=px;y0=py;cursorActivo=1;
            if (hit>=0 && hit!=sel) {sel=hit;sucio=1;}
        }
        if (disparo&~32) cursorActivo=0;
        if (disparo&1) {sel=(sel+optionCount())%(optionCount()+1);sucio=1;}
        if (disparo&2) {sel=(sel+1)%(optionCount()+1);sucio=1;}
        if (disparo&2048) {
            sel=sel>=optionRows(0)?min(sel-optionRows(0),optionRows(0)-1):optionRows(0)+min(sel,optionRows(1)-1);
            sucio=1;
        }
        int elegir=(disparo&(16|4096)) || ((disparo&32) && hit>=0);
        if ((disparo&32) && (tab==DISK || tab==INVENTORY)) {
            next=tab;terminar=1;ultimo=GetTickCount();continue;
        }
        if ((disparo&(64|128|256|512)) || (elegir && sel==optionCount())) {
            terminar=1;ultimo=GetTickCount();
            continue;
        }
        if (sel<optionCount() && (elegir || (disparo&(4|8)))) {
            changeOption(sel,(disparo&4)?-1:1);
            cambios=sucio=1;
        }
        if (sucio) {pagina(hojas,fondoHD,sel);sucio=0;}
        ss.Blt(back,NULL,NULL,NULL,DDBLT_COLORFILL|DDBLT_WAIT,&fx);
        ss.Blt(back,&r,hojas,NULL,DDBLT_WAIT,NULL);
        drawTabs(1,cursorActivo?tab:sel==optionCount()?CLOSE_BOOK:0);
        if (cursorActivo) puntero();
        if (FAILED(flipFrame(primaria,NULL,DDFLIP_WAIT))) break;
        Sleep(10);
    }
    if (cambios) guardarLibro();
    if (bookTabs && gameBook()) {
        ahora=GetTickCount();
        if (abierto) openPage(next);
        else if (next!=CLOSE_BOOK) {openPage(next);pulsar(VK_SPACE);}
    }
fin:
    DeleteObject(fondoHD);
    IDirectDrawSurface4_Release(hojas);
    *(BYTE*)0x67c4ed=1;
    pulsado=anterior=dere=derAnterior=0;
}

static RECT zonaOpciones(void) {
    int w=unidad*7,h=unidad*4/3;
    int x=abierto? (ancho-w)/2:ancho*45/100-w/2;
    int y=abierto?alto*80/100:alto*88/100;
    return (RECT){x,y,x+w,y+h};
}
static int sobreOpciones(void) {
    RECT r=zonaOpciones();
    return px>=r.left && px<r.right && py>=r.top && py<r.bottom;
}
static int enlaceVisible(void) {
    return ampliado && !panel && ((!bookTabs && abierto) || (!menuHD && menu && CAMPO(BYTE,0x6ed) && !CAMPO(BYTE,0x719)));
}
static void accesoLibro(void) {
    static Surf *tag;
    static int anteriorEstado=-1;
    RECT r=zonaOpciones();
    int w=r.right-r.left,h=r.bottom-r.top;
    if (!tag) tag=lienzo(w,h);
    if (!tag) return;
    int activo=(dispositivo==RATON && sobreOpciones());
    int estado=activo+2*dispositivo;
    if (estado!=anteriorEstado) {
        HDC dc;
        if (FAILED(IDirectDrawSurface4_GetDC(tag,&dc))) return;
        fondo(dc,(RECT){0,0,w,h},RGB(199,148,65));
        fondo(dc,(RECT){2,2,w-2,h-2},activo?RGB(123,44,26):RGB(50,27,42));
        const char *etiquetas[]={"Options    F2","Options    X","Options    Square",
                                "Options    Y","Options    X","Options"};
        rotulo(dc,(RECT){5,0,w-5,h},etiquetas[dispositivo],unidad*65/100,RGB(255,233,171));
        IDirectDrawSurface4_ReleaseDC(tag,dc);
        anteriorEstado=estado;
    }
    ss.Blt(back,&r,tag,NULL,DDBLT_WAIT,NULL);
}
