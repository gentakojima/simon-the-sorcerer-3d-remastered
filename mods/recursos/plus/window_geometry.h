/* 009. Keep the chosen render size when a decorated window needs to fit
   a smaller work area. Each pixel at the edge maps to the same edge in
   both directions, including after a right-drag cursor warp. */
typedef struct { int width,height; } WindowSize;

static WindowSize fitWindow(WindowSize game,WindowSize available) {
    if (game.width<=available.width && game.height<=available.height) return game;
    if (available.width*game.height < available.height*game.width) {
        return (WindowSize){available.width,
            (available.width*game.height+game.width/2)/game.width};
    }
    return (WindowSize){(available.height*game.width+game.height/2)/game.height,
                        available.height};
}

static int windowPixel(int pixel,int from,int to) {
    if (from==to) return pixel;
    if (pixel<0) return -1;
    if (pixel>=from) return to;
    if (from<=1 || to<=1) return 0;
    return (pixel*(to-1)+(from-1)/2)/(from-1);
}
