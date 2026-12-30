/* Counter for the Steam edition. A tiny cached surface keeps it usable
   with Proton's own DirectDraw as well as with the optional D7VK DLL. */
static int showFPS,benchmarkPaused;
static void drawCounter(void) {
    static DWORD since;
    static unsigned frames;
    static Surf *counter;
    static int last=-1;
    if (!showFPS || !back || !alto || !ancho) return;
    DWORD now=GetTickCount();
    if (!since || now-since>1600) {since=now;frames=0;last=-1;return;}
    frames++;
    int h=max(21,alto/38),w=4*h,pad=max(5,h/3);
    if (!counter) counter=lienzo(w,h);
    if (!counter) return;
    DWORD elapsed=now-since;
    if (elapsed>=650) {
        int fps=(int)((frames*1000+elapsed/2)/elapsed);
        since=now;frames=0;
        if (fps!=last) {
            HDC dc;
            if (SUCCEEDED(IDirectDrawSurface4_GetDC(counter,&dc))) {
                RECT box={0,0,w,h};
                fondo(dc,box,RGB(34,24,32));
                char label[32];snprintf(label,sizeof label,"%d FPS",fps);
                rotulo(dc,box,label,h*66/100,RGB(255,230,167));
                IDirectDrawSurface4_ReleaseDC(counter,dc);
                last=fps;
            }
        }
    }
    if (last>=0) {
        RECT dst={pad,pad,pad+w,pad+h};
        ss.Blt(back,&dst,counter,NULL,DDBLT_WAIT,NULL);
    }
}
