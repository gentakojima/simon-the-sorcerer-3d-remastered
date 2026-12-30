/* Client coordinates exclude the border and the title bar. The game,
   book and camera all work in the original render target's pixels. */
#include <assert.h>
#include "recursos/plus/window_geometry.h"

static void checkAxis(int client,int render) {
    assert(windowPixel(-1,client,render)<0);
    assert(windowPixel(client,client,render)>=render);
    assert(windowPixel(0,client,render)==0);
    assert(windowPixel(client-1,client,render)==render-1);
    for (int p=0;p<client;p++) {
        int game=windowPixel(p,client,render);
        assert(game>=0 && game<render);
        assert(windowPixel(game,render,client)==p);
    }
}

int main(void) {
    const WindowSize modes[]={{640,480},{1280,720},{1366,768},{1920,1080},
                              {2560,1080},{3440,1440},{3840,2160},{5120,2160}};
    const WindowSize areas[]={{1274,659},{1914,1015},{2524,1388},{3434,1376},{5120,2160}};
    for (unsigned i=0;i<sizeof modes/sizeof *modes;i++) {
        for (unsigned j=0;j<sizeof areas/sizeof *areas;j++) {
            WindowSize game=modes[i],space=areas[j],client=fitWindow(game,space);
            assert(client.width<=space.width && client.height<=space.height);
            assert(client.width<=game.width && client.height<=game.height);
            if (game.width<=space.width && game.height<=space.height) {
                assert(client.width==game.width && client.height==game.height);
            } else {
                assert(client.width==space.width || client.height==space.height);
                int error=client.width*game.height-client.height*game.width;
                assert(error*2>=-game.width && error*2<=game.width);
            }
            checkAxis(client.width,game.width);
            checkAxis(client.height,game.height);
        }
    }
    return 0;
}
