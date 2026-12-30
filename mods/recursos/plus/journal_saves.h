/* Keep all forty-two native slots, their script and engine-state files.
   The game serializes them. Only the name entry dialog is ours. */
static void slotPath(char *path,int n,int ext) {
    snprintf(path,80,"Data\\SimonSaveGame%d.%s",n+1,ext?"esd":"sim");
}
static int slotPart(int slot,int part,JournalSlot *details) {
    char path[80];slotPath(path,slot,part);
    WIN32_FILE_ATTRIBUTE_DATA file;
    if (!GetFileAttributesExA(path,GetFileExInfoStandard,&file) ||
        (file.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
        !(file.nFileSizeLow || file.nFileSizeHigh)) return 0;
    if (details) {
        FILETIME local;
        details->modified=file.ftLastWriteTime;
        if (FileTimeToLocalFileTime(&file.ftLastWriteTime,&local))
            FileTimeToSystemTime(&local,&details->time);
    }
    return 1;
}
static int indexJournal(int first) {
    FILE *f=fopen("Data\\SaveGames.txt","rb");
    if (!f) return 0;
    int ok=1;
    for (int i=0;i<JB_SLOTS;i++) {
        char buf[86];
        if (!fgets(buf,sizeof buf,f)) {ok=0;break;}
        buf[strcspn(buf,"\r\n")]=0;
        char *end=NULL;
        int n=strtol(buf,&end,10);
        if (n!=i+1 || *end!='.') {ok=0;break;}
        end++;
        while (*end==' ') end++;
        JournalSlot *slot=jb.saves+i;
        if (strlen(end)>=sizeof slot->name || (!first && strcmp(slot->name,end))) {ok=0;break;}
        if (first) {
            strcpy(slot->name,end);
            int a=slotPart(i,0,slot),b=slotPart(i,1,NULL);
            slot->used=(*end && stricmp(end,"Empty slot")) || a || b;
            slot->available=a && b && *end && stricmp(end,"Empty slot");
        }
    }
    if (ok) {
        int c;
        while ((c=fgetc(f))!=EOF) if (c!='\n' && c!='\r') {ok=0;break;}
    }
    fclose(f);return ok;
}
static void slotName(int number,WCHAR *out,int size) {
    JournalSlot *slot=jb.saves+number;
    out[0]=0;
    if (!slot->used) localized(out,size,"Empty slot");
    else if (!slot->available) localized(out,size,"Unavailable");
    else MultiByteToWideChar(scriptEncoding(),0,slot->name,-1,out,size);
}
static int vacantFile(const char *path) {
    return GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND;
}
static int saveJournal(int slot) {
    if (!jb.canSave || slot<0 || slot>=JB_SLOTS || !CAMPO(BYTE,0x82) || !indexJournal(0)) return 0;
    char name[JB_NAME+1];
    BOOL defaulted=FALSE;
    if (!WideCharToMultiByte(scriptEncoding(),WC_NO_BEST_FIT_CHARS,jb.edit,-1,name,sizeof name,NULL,&defaulted)
        || defaulted) return 0;
    size_t len=strlen(name);
    while (len && name[len-1]==' ') name[--len]=0;
    while (*name==' ') memmove(name,name+1,strlen(name));
    if (!*name || !stricmp(name,"Empty slot") || strpbrk(name,"\r\n")) return 0;
    const char *temp="Data\\JournalSave.tmp";
    HANDLE f=CreateFileA(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if (f==INVALID_HANDLE_VALUE) return 0;
    int ok=1;
    for (int i=0;ok && i<JB_SLOTS;i++) {
        char line[100];DWORD wrote;
        int n=snprintf(line,sizeof line,"%d. %s\r\n",i+1,i==slot?name:jb.saves[i].name);
        ok=n>0 && n<=80 && WriteFile(f,line,n,&wrote,NULL) && wrote==(unsigned)n;
    }
    ok=ok && FlushFileBuffers(f);
    CloseHandle(f);
    /* The native loader holds the last .sim open without FILE_SHARE_DELETE.
       Serialize to slot 0 (filenames only, never shown to the player), verify
       both files, then replace the selected 1-based pair and finally its index.
       A failed write must never make a stale file look like a new save. */
    char paths[2][80],copies[2][110],fresh[2][80];
    int backed=0,existing=jb.saves[slot].used;
    const char *scratch="Data\\SimonSaveGame0.txt";
    ok=ok && vacantFile(scratch);
    for (int i=0;ok && i<2;i++) {
        slotPath(paths[i],slot,i);
        slotPath(fresh[i],-1,i);
        snprintf(copies[i],sizeof copies[i],"%.79s.journal-backup",paths[i]);
        ok=vacantFile(fresh[i]) && vacantFile(copies[i]);
        if (existing) {
            ok=ok && jb.saves[slot].available && slotPart(slot,i,NULL) &&
               CopyFileA(paths[i],copies[i],TRUE);
            if (ok) backed++;
        } else ok=ok && vacantFile(paths[i]);
    }
    int writing=ok,touched=0;
    if (ok) {
        typedef void (__attribute__((thiscall)) *SaveMethod)(BYTE*,int);
        ((SaveMethod)0x451510)(juego,0);
        ok=slotPart(-1,0,NULL) && slotPart(-1,1,NULL);
        for (int i=0;ok && i<2;i++) {
            ok=MoveFileExA(fresh[i],paths[i],MOVEFILE_WRITE_THROUGH |
                           (existing?MOVEFILE_REPLACE_EXISTING:0));
            if (ok) touched++;
            else if (existing && (GetLastError()==ERROR_SHARING_VIOLATION || GetLastError()==ERROR_ACCESS_DENIED)) {
                touched++;
                ok=CopyFileA(fresh[i],paths[i],FALSE);
            }
        }
        ok=ok && MoveFileExA(temp,"Data\\SaveGames.txt",
                             MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
    if (!ok) {
        DeleteFileA(temp);
        if (!existing) for (int i=0;i<touched;i++) DeleteFileA(paths[i]);
    }
    for (int i=0;i<backed;i++) {
        if (!ok && i<touched) {
            /* Preserve a backup for manual recovery if the OS won't restore it. */
            if (MoveFileExA(copies[i],paths[i],MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
                continue;
            if (!CopyFileA(copies[i],paths[i],FALSE)) {jb.canSave=0;continue;}
        }
        DeleteFileA(copies[i]);
    }
    if (writing) {
        for (int i=0;i<2;i++) DeleteFileA(fresh[i]);
        DeleteFileA(scratch);
    }
    if (ok && !indexJournal(1)) jb.canSave=0;
    return ok;
}
static void nameJournal(void) {
    if (!jb.canSave) return;
    if (jb.saves[jb.slot].used) {
        WCHAR title[90];
        slotName(jb.slot,title,90);
        lstrcpynW(jb.edit,title,JB_NAME+1);
    } else {
        char s[120];snprintf(s,sizeof s,"%s %02d",translated("Slot"),jb.slot+1);
        localized(jb.edit,JB_NAME+1,s);
    }
    jb.letter=JENTER;jb.focus=JENTER;
    jb.editLen=lstrlenW(jb.edit);
    jb.replace=1;jb.modal=NAMING;
}
static void journalChar(WCHAR ch) {
    if (ch<32 || ch==127) return;
    BOOL sub=FALSE;
    char c;
    if (WideCharToMultiByte(scriptEncoding(),WC_NO_BEST_FIT_CHARS,&ch,1,&c,1,NULL,&sub)!=1 || sub) return;
    if (jb.replace) {jb.editLen=0;jb.replace=0;}
    if (jb.editLen<JB_NAME && (ch!=' ' || jb.editLen)) {
        jb.edit[jb.editLen++]=ch;
        jb.edit[jb.editLen]=0;
    }
}
static void journalEditor(HDC dc) {
    journalHeading(dc,1,"Save name");
    inscription(dc,cajaLibro(548,252,297,66),jb.edit,39,inkRed,1,DT_CENTER);
    if (jb.replace) ornament(dc,557,328,280,5,inkRed);
    else journalLine(dc,557,328,280,inkGold);
    const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for (int i=0;i<36;i++) {
        char s[2]={letters[i],0};
        int x=542+i%9*35,y=355+i/9*65;
        int hi=highlighted(JLETTER+i);
        jot(cajaLibro(x,y,35,65),JLETTER+i);
        if (hi) ornament(dc,x+5,y+57,25,5,inkRed);
        ink(dc,x,y,35,58,s,32,hi?inkRed:inkBrown,1);
    }
    journalLink(dc,538,623,152,64,"Space",JSPACE,1);
    journalLink(dc,702,623,152,64,"Delete",JDEL,1);
    ornament(dc,568,701,259,5,inkGold);
    journalLink(dc,538,732,152,68,"Cancel",JCANCEL,1);
    journalLink(dc,702,732,152,68,"Save",JENTER,jb.editLen>0);
}
static void journalSaves(HDC dc) {
    journalHeading(dc,0,"Saved games");
    int first=jb.slot/6*6;
    for (int i=0;i<JB_ROWS;i++) {
        int k=first+i,y=251+i*83,sel=k==jb.slot,hi=highlighted(JSLOT+i);
        JournalSlot *slot=&jb.saves[k];
        if (!jb.modal) jot(cajaLibro(135,y,333,80),JSLOT+i);
        if (sel) ornament(dc,132,y+39,15,8,inkRed);
        WCHAR title[96];slotName(k,title,96);
        char id[12];snprintf(id,sizeof id,"%02d",k+1);
        /* Names like "05 - Temple" already carry the matching slot
           number. Keep the full label in the details and edit fields. */
        int numbered=slot->available && title[0]==id[0] && title[1]==id[1] &&
                     title[2]==' ' && title[3]=='-' && title[4]==' ' && title[5];
        if (!numbered) ink(dc,148,y,38,78,id,31,sel?inkRed:inkGold,1);
        inscription(dc,numbered?cajaLibro(148,y,311,78):cajaLibro(199,y,260,78),title,
                    33,sel||hi?inkRed:slot->used?inkBrown:inkFaint,0,DT_LEFT);
        if (sel || hi) journalLine(dc,180,y+74,264,inkGold);
    }
    if (!jb.modal) journalPager(dc,0,jb.slot/6,7,"Previous","Next");
    if (jb.modal==NAMING) {journalEditor(dc);return;}
    if (jb.modal) {
        journalHeading(dc,1,jb.modal==OVERWRITE?"Overwrite this save?":jb.modal==QUITTING?"Quit the game?":"Load this save?");
        if (jb.modal!=QUITTING) {
            WCHAR title[96];slotName(jb.slot,title,96);
            inscription(dc,cajaLibro(553,337,291,80),title,38,inkBrown,1,DT_CENTER);
        }
        if (jb.modal!=OVERWRITE && jb.inGame) {
            WCHAR text[128];localized(text,128,"Unsaved progress will be lost.");
            inscription(dc,cajaLibro(557,431,281,113),text,32,inkBrown,0,DT_WORDBREAK|DT_CENTER);
        }
        journalLink(dc,556,608,132,88,"No",JNO,1);
        journalLink(dc,711,608,132,88,"Yes",JYES,1);
        return;
    }
    char s[128];snprintf(s,sizeof s,"%s %02d",translated("Slot"),jb.slot+1);
    journalHeading(dc,1,s);
    JournalSlot *slot=jb.saves+jb.slot;
    WCHAR title[96];slotName(jb.slot,title,96);
    inscription(dc,cajaLibro(544,293,308,70),title,36,inkBrown,1,DT_CENTER);
    if (jb.notice) ink(dc,542,373,311,60,jb.notice>0?"Saved":"Save failed",31,jb.notice>0?RGB(42,94,52):inkRed,1);
    else if (slot->available && slot->time.wYear) {
        SYSTEMTIME t=slot->time;
        snprintf(s,sizeof s,"%02u / %02u / %04u    ·    %02u:%02u",
                 t.wDay,t.wMonth,t.wYear,t.wHour,t.wMinute);
        ink(dc,548,371,300,58,s,30,inkFaint,0);
    }
    ornament(dc,587,468,222,6,inkGold);
    if (jb.inGame) journalLink(dc,561,500,274,71,"Save Game",JSAVE,jb.canSave && (!slot->used || slot->available));
    journalLink(dc,561,jb.inGame?585:539,274,72,"Load Game",JLOAD,slot->available);
    journalLink(dc,561,704,274,73,"Quit",JQUIT,1);
}
