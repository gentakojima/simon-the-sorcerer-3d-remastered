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
    jb.drag=(ItemDrag){0};
    jb.previewPending=jb.result=jb.products.count=0;
    jb.page=page;jb.modal=jb.clicked=jb.notice=jb.hover=jb.guideTab=0;
    journalFocus();jb.dirty=1;
}
static void turnJournal(int delta) {
    if (jb.modal) return;
    if (jb.guideTab) {
        jb.guidePage=limitar(jb.guidePage+delta,0,guideSpreads()-1);
        jb.dirty=1;
        return;
    }
    if (jb.page==HISTORY) jb.historyPage=limitar(jb.historyPage+delta,0,max(0,(jb.pagination.columns-1)/2));
    else if (jb.page==DISK) {
        jb.slot=limitar(jb.slot/6+delta,0,6)*6+jb.slot%6;jb.notice=0;
    } else if (jb.page==INVENTORY && jb.items)
        jb.item=min(jb.items-1,limitar(jb.item/9+delta,0,(jb.items-1)/9)*9+jb.item%9);
    jb.previewPending=jb.result=jb.clicked=0;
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
    if (jb.guideTab && action>=JMOUSE && action<=JPAD) {
        selectGuideTab(action);return KEEP_READING;
    }
    if (jb.modal && (action==JNO || action==JCANCEL)) {
        jb.modal=0;journalFocus();return KEEP_READING;
    }
    if (jb.modal==NAMING) {
        if (action==JDEL) {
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
    if (jb.page==SETTINGS && action>=JOPTION && action<=JOPTION+optionCount()) {
        jb.option=action-JOPTION;
        if (jb.option==guidePosition()) openControlGuide(click);
        else {adjustSetting(jb.option,1);journalFocus();}
    } else if (jb.page==INVENTORY && jb.items) {
        jb.previewPending=jb.result=jb.products.count=0;
        if (action>=JITEM && action<JITEM+9) {
            int target=jb.item/9*9+action-JITEM;
            if (target>=jb.items) return KEEP_READING;
            jb.item=target;journalFocus();
            if (twice && jb.doubleSource && selectInventory(jb.item,1,1)) return FINISH_COMBINE;
            jb.doubleSource=jb.hand!=jb.object[jb.item]?carriedIndex(jb.hand)+1:0;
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
        jb.focus=jb.focus==JENTER?JCANCEL:JENTER;
    } else if (jb.modal) jb.focus=jb.focus==JNO?JYES:JNO;
    else if (jb.page==HISTORY) turnJournal(dx?dx:dy);
    else if (jb.page==INVENTORY && jb.items) {
        jb.previewPending=jb.result=0;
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
        int rows=optionCount()+1;
        jb.option=(jb.option+dy+rows)%rows;
        if (dx && jb.option==guidePosition()) {
            openControlGuide(0);return;
        }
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
    if (!raton || !gameCursor(&pt)) return;
    int x=limitar(pt.x,0,ancho-1),y=limitar(pt.y,0,alto-1);
    if (!force && x==px && y==py) return;
    px=x;py=y;
    int next=hitJournal();
    if (jb.previewPending) jb.hoverTime=GetTickCount();
    if (next!=jb.hover || !jb.mouse) {
        jb.dirty=1;jb.mouse=1;jb.hover=next;
        /* Don't replace the preview with every icon crossed on the way
           to the link. Clicks and drops always use the live hit test. */
        jb.previewPending=next>=JITEM && next<JITEM+9 && !jb.drag.source;
        jb.hoverTime=GetTickCount();
        if (next>=JOPTION && next<=JOPTION+optionCount()) jb.option=next-JOPTION;
    }
}
static int itemUnderPointer(void) {
    int action=hitJournal();
    if (action<JITEM || action>=JITEM+9) return -1;
    int index=jb.item/9*9+action-JITEM;
    return index<jb.items?index:-1;
}
static void cancelItemDrag(void) {
    jb.drag=(ItemDrag){0};jb.clicked=0;jb.dirty=1;
    jb.previewPending=jb.hover>=JITEM && jb.hover<JITEM+9;
    jb.hoverTime=GetTickCount();
}
static int inventoryMouse(int keys,int *press) {
    int index=itemUnderPointer();
    DWORD now=GetTickCount();
    if (jb.previewPending && now-jb.hoverTime>=145 && (!jb.result || now-jb.resultTime>=1800)) {
        jb.previewPending=0;
        if (index>=0) {
            jb.item=index;jb.result=0;jb.dirty=1;journalFocus();
        }
    }
    if (jb.drag.source && *press) {
        cancelItemDrag();
        *press&=~(64|1024); /* Back cancels the gesture without closing. */
        return KEEP_READING;
    }
    if ((*press&1024) && index>=0) {
        *press&=~1024;
        if (!jb.hand || jb.hand==jb.object[index]) return KEEP_READING;
        jb.item=index;journalFocus();
        return journalAction(JCOMBINE,0);
    }
    if ((*press&32) && index>=0) {
        *press&=~32;
        jb.result=jb.previewPending=jb.products.count=0;
        jb.drag=(ItemDrag){index+1,px,py,0};
        jb.dirty=1;
    }
    if (!jb.drag.source) return KEEP_READING;
    int moving=jb.drag.moved;
    trackItemDrag(&jb.drag,px,py,max(5,libroH/110));
    if (jb.drag.moved!=moving) {
        /* Read the sprite only once, not every frame the cursor moves. */
        if (!readItemIcon(*(char**)(jb.object[jb.drag.source-1]+4),&draggedIcon)) draggedIcon.w=0;
        jb.dirty=1;
    }
    if (keys&32) return KEEP_READING;
    ItemDrag drag=jb.drag;
    jb.drag=(ItemDrag){0};
    jb.dirty=1;
    int action=itemRelease(drag,index);
    if (action==ITEM_CLICK) return journalAction(JITEM+index%9,1);
    cancelItemDrag();
    if (action==ITEM_COMBINE) {
        int source=drag.source-1;
        selectInventory(source,0,0);
        if (jb.hand==jb.object[source]) {
            jb.item=index;journalFocus();
            return journalAction(JCOMBINE,0);
        }
    }
    return KEEP_READING;
}
