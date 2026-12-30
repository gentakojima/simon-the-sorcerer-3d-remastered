/* Input for the custom book. Nothing typed in the editor is forwarded
   to exploration, the menu script, or an answer underneath the book. */
enum { KEEP_READING, FINISH_BOOK, FINISH_GAME, FINISH_COMBINE, FINISH_LOAD };
static void journalFocus(void) {
    if (jb.page==DISK) {
        jb.focus=JSLOT+jb.slot%6;
        jb.slotAction=0;
    } else if (jb.page==INVENTORY) jb.focus=jb.items?JITEM+jb.item%9:0;
    else if (jb.page==SETTINGS) jb.focus=JOPTION+jb.option;
    else jb.focus=0;
}
static void switchJournal(int page) {
    if (!journalTabAllowed(page)) return;
    jb.page=page;jb.modal=jb.clicked=jb.notice=jb.hover=0;
    journalFocus();jb.dirty=1;
}
static void turnJournal(int delta) {
    if (jb.modal) return;
    if (jb.page==HISTORY) jb.historyPage=limitar(jb.historyPage+delta,0,max(0,(jb.pagination.columns-1)/2));
    else if (jb.page==DISK) {
        jb.slot=limitar(jb.slot/6+delta,0,6)*6+jb.slot%6;jb.notice=0;
    } else if (jb.page==INVENTORY && jb.items)
        jb.item=min(jb.items-1,limitar(jb.item/9+delta,0,(jb.items-1)/9)*9+jb.item%9);
    journalFocus();
}
static void saveResult(void) {
    jb.notice=saveJournal(jb.slot)?1:-1;
    jb.modal=0;journalFocus();
}
static int journalAction(int action,int click) {
    jb.dirty=1;
    if (action==CLOSE_BOOK) return FINISH_BOOK;
    if (!action) return KEEP_READING;
    if (action==INVENTORY || action==DISK || action==SETTINGS || action==HISTORY) {
        switchJournal(action);return KEEP_READING;
    }
    if (jb.modal && (action==JNO || action==JCANCEL)) {
        jb.modal=0;journalFocus();return KEEP_READING;
    }
    if (jb.modal==NAMING) {
        const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        if (action>=JLETTER && action<JLETTER+36) journalChar(letters[action-JLETTER]);
        else if (action==JSPACE) journalChar(' ');
        else if (action==JDEL) {
            if (jb.replace) {jb.editLen=0;jb.replace=0;}
            else if (jb.editLen) jb.editLen--;
            jb.edit[jb.editLen]=0;
        } else if (action==JENTER && jb.editLen) {
            if (jb.saves[jb.slot].used) {jb.modal=OVERWRITE;jb.focus=JNO;}
            else saveResult();
        }
        return KEEP_READING;
    }
    if (jb.modal) {
        if (action==JYES) {
            if (jb.modal==QUITTING) return FINISH_GAME;
            if (jb.modal==LOADING_SLOT && jb.saves[jb.slot].available) return FINISH_LOAD;
            if (jb.modal==OVERWRITE) saveResult();
        }
        return KEEP_READING;
    }
    int twice=click && jb.clicked==action && GetTickCount()-jb.lastClick<GetDoubleClickTime();
    jb.lastClick=GetTickCount();jb.clicked=click?action:0;
    if (action==JPREV || action==JNEXT) {turnJournal(action==JPREV?-1:1);return KEEP_READING;}
    if (jb.page==SETTINGS && action>=JOPTION && action<JOPTION+optionCount()) {
        jb.option=action-JOPTION;adjustSetting(jb.option,1);journalFocus();
    } else if (jb.page==INVENTORY && jb.items) {
        if (action>=JITEM && action<JITEM+9) {
            int target=jb.item/9*9+action-JITEM;
            if (target>=jb.items) return KEEP_READING;
            jb.item=target;journalFocus();
            if (twice && jb.canDouble && selectInventory(jb.item,1,1)) return FINISH_COMBINE;
            jb.canDouble=jb.hand && jb.hand!=jb.object[jb.item];
            selectInventory(jb.item,0,0);
        } else if (action==JHOLD) selectInventory(jb.item,0,0);
        else if (action==JCOMBINE && selectInventory(jb.item,1,0)) return FINISH_COMBINE;
    } else if (jb.page==DISK) {
        if (action>=JSLOT && action<JSLOT+6) {
            jb.slot=jb.slot/6*6+action-JSLOT;jb.notice=0;
            journalFocus();
            if (twice || !click) action=jb.saves[jb.slot].available?JLOAD:JSAVE;
        }
        if (action==JSAVE && jb.canSave && (!jb.saves[jb.slot].used || jb.saves[jb.slot].available))
            nameJournal();
        if (action==JLOAD && jb.saves[jb.slot].available) {
            if (!jb.inGame) return FINISH_LOAD;
            jb.modal=LOADING_SLOT;jb.focus=JNO;
        }
        if (action==JQUIT) {jb.modal=QUITTING;jb.focus=JNO;}
    }
    return KEEP_READING;
}
static void journalDirection(int dx,int dy) {
    jb.dirty=1;
    if (jb.modal==NAMING) {
        int pos=jb.letter;
        if (pos>=JLETTER) {
            int x=(pos-JLETTER)%9,y=(pos-JLETTER)/9;
            x=(x+dx+9)%9;y+=dy;
            pos=y<0?(x<4?JCANCEL:JENTER):y>=4?(x<4?JSPACE:JDEL):JLETTER+y*9+x;
        } else {
            int right=pos==JENTER || pos==JDEL,lower=pos==JENTER || pos==JCANCEL;
            if (dx) right=!right;
            if (dy && ((dy>0)==lower)) pos=JLETTER+(lower?0:27)+(right?6:2);
            else {
                if (dy) lower=!lower;
                pos=lower?(right?JENTER:JCANCEL):(right?JDEL:JSPACE);
            }
        }
        jb.letter=jb.focus=pos;
    } else if (jb.modal) jb.focus=jb.focus==JNO?JYES:JNO;
    else if (jb.page==HISTORY) turnJournal(dx?dx:dy);
    else if (jb.page==INVENTORY && jb.items) {
        jb.item=limitar(jb.item+dx+3*dy,0,jb.items-1);journalFocus();
    } else if (jb.page==DISK) {
        if (dx<0) journalFocus();
        else if (dx>0 || jb.slotAction) {
            int actions[3],n=0;
            if (jb.canSave && (!jb.saves[jb.slot].used || jb.saves[jb.slot].available)) actions[n++]=JSAVE;
            if (jb.saves[jb.slot].available) actions[n++]=JLOAD;
            actions[n++]=JQUIT;
            jb.slotAction=jb.slotAction?(jb.slotAction-1+dy+n)%n+1:1;
            jb.focus=actions[jb.slotAction-1];
        } else {
            jb.slot=limitar(jb.slot+dy,0,JB_SLOTS-1);
            jb.notice=0;journalFocus();
        }
    } else if (jb.page==SETTINGS) {
        jb.option=(jb.option+dy+optionCount())%optionCount();
        if (dx) adjustSetting(jb.option,dx);
        journalFocus();
    }
}
static void nextJournalTab(int backwards) {
    int pos=0;
    while (pos<4 && tabOrder[pos]!=jb.page) pos++;
    for (int i=0;i<4;i++) {
        pos=(pos+(backwards?3:1))%4;
        if (journalTabAllowed(tabOrder[pos])) {switchJournal(tabOrder[pos]);return;}
    }
}
static void moveJournalMouse(int force) {
    POINT pt;
    if (!raton || !GetCursorPos(&pt)) return;
    int x=limitar(pt.x,0,ancho-1),y=limitar(pt.y,0,alto-1);
    if (!force && x==px && y==py) return;
    px=x;py=y;
    int next=hitJournal();
    if (next!=jb.hover || !jb.mouse) {
        jb.dirty=1;jb.mouse=1;jb.hover=next;
        if (next>=JITEM && next<JITEM+9) {
            int item=jb.item/9*9+next-JITEM;
            if (item<jb.items) jb.item=item;
        } else if (next>=JOPTION && next<JOPTION+optionCount()) jb.option=next-JOPTION;
    }
}
