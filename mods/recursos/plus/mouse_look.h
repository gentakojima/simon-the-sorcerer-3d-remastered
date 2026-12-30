/* 092. Relative input is only captured while the game owns a live
   first-person view. Never center the desktop cursor on focus loss. */
static void endSight(int restore) {
    if (restore && sight.active && warpGamePointer(sight.originX,sight.originY)) {
        px=sight.originX;py=sight.originY;
    }
    sight.active=sight.primed=sight.exitPending=0;
}
static void sightMotion(POINT pt,int moving) {
    int dx=0,dy=0;
    if (!sight.active) {
        sight.originX=sight.primed?sight.x:px;
        sight.originY=sight.primed?sight.y:py;
        dx=pt.x-sight.originX;dy=pt.y-sight.originY;
        sight.primed=0;
        sight.active=1;
    } else {
        dx=pt.x-sight.x;dy=pt.y-sight.y;
        if (!dx && !dy) return;
    }
    sight.x=pt.x;sight.y=pt.y;
    if (warpGamePointer(ancho/2,alto/2)) {
        px=sight.x=ancho/2;py=sight.y=alto/2;
    }
    /* These are the game's own look limits and angles. The native
       head update rebuilds the same camera used for projectile aim. */
    BYTE *node=CAMPO(BYTE*,0x5ac);
    if (moving && node && *(BYTE**)(node+0x10) && !CAMPO(BYTE,0x6d4) && !CAMPO(BYTE,0x6e1) &&
        headTurn((float*)(juego+0x510),dx,dy,alto))
        ((BookMethod)0x409fe0)(juego);
}
static int viewMouse(POINT pt) {
    int weapon=inChakaraMode(juego);
    BYTE *cam=CAMPO(BYTE*,0x294);
    int head=cam && cam==CAMPO(BYTE*,0x50c);
    int tab=head && (GetAsyncKeyState(VK_TAB)&0x8000);
    if (!mundo || choosing || !playableScene() || (!weapon && !apuntando && !tab)) {
        endSight(!libro && !menu);
        return 0;
    }
    endDrag(0);
    clearObjects();
    int inside=pt.x>=0 && pt.y>=0 && pt.x<ancho && pt.y<alto;
    if (sight.active && tab && dispositivo==TECLADO) dispositivo=RATON;
    if ((!sight.active && !inside) || dispositivo!=RATON) {
        endSight(0);
        /* Tab or Alt can enter the view before the first mouse event.
           Remember its starting point without moving a keyboard user's cursor. */
        if (head && inside && dispositivo==TECLADO) {
            sight.primed=1;
            sight.x=pt.x;sight.y=pt.y;
        }
        if (apuntando) necesarias[VK_TAB]=1;
        return 1;
    }
    int throwing=weapon && CAMPO(BYTE,0x6cc);
    if (head) sightMotion(pt,!throwing);
    int left=pulsado && !anterior,back=dere && !derAnterior;
    if (weapon) {
        apuntando=0;
        if (back) sight.exitPending=1;
        if (throwing) return 1;
        if (sight.exitPending && !enviadas[VK_RETURN] && !enviadas[VK_LMENU]) {
            sight.exitPending=0;
            pulsar(VK_LMENU);
        } else if (left && !dere && !sight.exitPending && head && !(GetAsyncKeyState(VK_LMENU)&0x8000))
            pulsar(VK_RETURN);
    } else if (apuntando) {
        if (left || back) apuntando=0;
        else necesarias[VK_TAB]=1;
    }
    return 1;
}
