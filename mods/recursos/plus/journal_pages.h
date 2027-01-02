/* Insert a link at the top of the right page without allocating a setting
   or changing the indices used by the standalone settings book. */
static int guidePosition(void) {return optionRows(0);}
static int settingPosition(int row) {return row-(row>guidePosition());}
static void journalSettings(HDC dc) {
    for (int i=0;i<2;i++) {
        int x=i?535:139;
        journalHeading(dc,i,i?"Controls & game":"Display & text");
        int rows=optionRows(i)+i,height=510/rows;
        for (int row=0;row<rows;row++) {
            int index=optionRows(0)*i+row,y=246+row*510/rows;
            if (index==guidePosition()) {
                journalLink(dc,x,y,326,height-5,"Control guide",JOPTION+index,1);
                ornament(dc,x+8,y+height-2,310,4,inkGold);
                continue;
            }
            int k=optionKey(settingPosition(index)),hot=highlighted(JOPTION+index);
            jot(cajaLibro(x,y,326,height),JOPTION+index);
            if (hot) {
                ornament(dc,x-10,y+height/2,13,7,inkRed);
                journalLine(dc,x+8,y+height-6,310,inkGold);
            }
            char name[256];optionName(k,name,sizeof name);
            WCHAR label[256];
            localized(label,256,name);
            inscription(dc,cajaLibro(x+5,y,171,height-2),label,32,hot?inkRed:inkBrown,0,DT_LEFT);
            ink(dc,x+179,y,147,height-2,etiquetaOpcion(k),31,inkRed,1);
        }
        ornament(dc,x+15,767,296,5,inkGold);
        ink(dc,x+14,776,298,58,i?"* Restart required":"Click or use the arrow keys",25,i?inkRed:inkBrown,i);
    }
}
static void adjustSetting(int pos,int delta) {
    changeOption(settingPosition(pos),delta);
    jb.changed=1;
}
static void journalHistory(HDC dc) {
    /* Fill spreads from the newest message backwards. A new line should
       never push all of its context off the last, initially visible spread. */
    Pagination *layout=&jb.pagination;
    RECT bounds=cajaLibro(140,253,324,495);
    UINT style=DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_EDITCONTROL;
    int titleHeight=libroH*32/1000,gap=libroH*16/1000;
    HGDIOBJ old=SelectObject(dc,layout->font);
    if (!layout->columns) {
        int breaks[KEEP_LINES+2],h=0,n=0;
        breaks[n++]=history.count;
        for (int k=history.count-1;k>=0;k--) {
            RECT t=bounds;
            int height=titleHeight+gap+DrawTextW(dc,historyAt(k)->text,-1,&t,style|DT_CALCRECT);
            if (h && h+height>bounds.bottom-bounds.top) {breaks[n++]=k+1;h=0;}
            h+=height;layout->height[k]=height;
        }
        layout->column[0]=0;
        int split=(n>1 && n%2 && breaks[n-1]>1);
        if (split) layout->column[1]=(breaks[n-1]+1)/2;
        for (int c=1;c<=n;c++) layout->column[c+split]=breaks[n-c];
        layout->columns=n+split;
        layout->column[layout->columns+1]=history.count;
        /* When only one line remains at the very beginning of an odd
           spread, keep the unused page there instead of on the newest. */
        if (n>1 && n%2 && !split) {
            memmove(&layout->column[2],&layout->column[1],n*sizeof(int));
            layout->columns++;
        }
        jb.historyPage=(layout->columns-1)/2;
    }
    int page=jb.historyPage,spreads=(layout->columns+1)/2;
    for (int side=0;side<2;side++) {
        int x=side?536:140,column=2*page+side;
        char count[32];snprintf(count,sizeof count,"%d   /   %d",page+1,spreads);
        journalHeading(dc,side,side?count:"Dialogue history");
        if (!history.count && !side) ink(dc,x,439,324,90,"No dialogue yet",35,inkBrown,0);
        int y=bounds.top,left=libroW*x/1000,right=left+(bounds.right-bounds.left);
        for (int i=layout->column[column];i<layout->column[column+1];i++) {
            HistoryLine *line=historyAt(i);
            WCHAR label[160];
            char id[192];snprintf(id,sizeof id,"%03u   %s",line->sequence,translated(line->speaker));
            localized(label,160,id);
            int room=line->skipped?(right-left)*51/100:right-left;
            inscription(dc,(RECT){left,y,left+room,y+titleHeight},label,26,inkRed,1,DT_LEFT);
            if (line->skipped) {
                localized(label,160,"Skipped");
                inscription(dc,(RECT){left+room,y,right,y+titleHeight},label,25,RGB(132,67,28),0,DT_RIGHT);
            }
            RECT box={left,y+titleHeight,right,min(bounds.bottom,y+layout->height[i]-gap+2)};
            SetTextColor(dc,inkBrown);
            DrawTextW(dc,line->text,-1,&box,style);
            y+=layout->height[i];
        }
        ornament(dc,x+13,762,298,5,inkGold);
        journalLink(dc,x+64,771,196,66,side?"Newer":"Older",side?JNEXT:JPREV,
                    side?page+1<spreads:page>0);
    }
    SelectObject(dc,old);
}
