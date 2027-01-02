/* 042. Build the unselected tabs from the page stock. Use the coloured
   leather in the painting only for the current page. All dimensions use
   the same 16:9 spread rectangle as the journal's mouse hit test. */
static RECT paperTabBounds(int i,int selected,int manual) {
    static const int tabs[][2]={{122,307},{307,493},{507,693},{693,878}};
    static const int wide[][2]={{110,302},{302,491},{506,694},{694,884}};
    static const int controls[][2]={{110,368},{370,628},{630,888}};
    const int *ends=manual?controls[i]:cover.w==1942?wide[i]:tabs[i];
    int top=selected?6:17;
    return cajaLibro(ends[0],top,ends[1]-ends[0],115-top);
}
static void tabPaper(HDC dc,int i,int selected,int manual) {
    static Picture active[2][4];
    Picture blank={0},*tile=selected?&active[manual][i]:&blank;
    RECT r=paperTabBounds(i,selected,manual);
    int w=r.right-r.left,h=r.bottom-r.top;
    if (tile->pixels && (tile->w!=w || tile->h!=h)) {
        free(tile->pixels);*tile=(Picture){0};
    }
    if (!tile->pixels) {
        tile->pixels=malloc(w*h*sizeof(DWORD));
        if (!tile->pixels) return;
        tile->w=w;tile->h=h;
        /* Reuse the leather of the journal's three device colours, sampled
           at the original tab centres even on the wider guide tabs. */
        RECT sample=paperTabBounds(i,selected,0);
        int span=cover.h*16/9,center=cover.w/2+((sample.left+sample.right-libroW)*span)/(2*libroW);
        int radius=max(4,libroH/59),unit=max(1,libroH/580);
        for (int y=0;y<h;y++) for (int x=0;x<w;x++) {
            int side=min(x,w-1-x),edge=min(side,y);
            if (side<radius && y<radius) {
                int dx=radius-side,dy=radius-y;
                edge=radius-(int)(sqrtf(dx*dx+dy*dy)+.5f);
            }
            int sx=center+(x-w/2)*span/(manual?libroW*2:libroW*3/2);
            int sy=cover.h*(39+59*y/h)/1000;
            if (!selected) {
                sx=cover.w/2-span/4+(x-w/2)*span/libroW;
                sy=cover.h*(320+70*i+96*y/h)/1000;
            }
            DWORD c=cover.pixels[sy*cover.w+sx];
            if (edge<0) {
                const Picture *base=manual && guideCover.pixels?&guideCover:&cover;
                sx=base->w/2+(r.left+x-libroW/2)*(base->h*16/9)/libroW;
                sy=(r.top+y)*base->h/libroH;
                c=base->pixels[sy*base->w+sx];
            } else if (edge<2*unit) c=0x392012;
            else if (edge<4*unit) c=selected?0xf0c367:0xd9a864;
            else if (edge<5*unit) c=selected?0x603009:0x976438;
            else {
                int shade=selected?0:34;
                shade+=max(0,68-edge*5/unit)+max(0,82-(h-y)*380/h);
                c=over(tint(0x301400,shade),c);
                if (edge==8*unit) c=over(tint(0xc89046,selected?170:85),c);
            }
            tile->pixels[y*w+x]=c;
        }
    }
    BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-h;
    b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
    StretchDIBits(dc,r.left,r.top,w,h,0,0,w,h,tile->pixels,&b,DIB_RGB_COLORS,SRCCOPY);
    free(blank.pixels);
}
