/* 114. The engine rebuilds the scene archive name on ChangeDataDirectory,
   including when loading a saved game. Only substitute this one read.
   The original archive name and procedure names stay in the save. */
typedef FILE *(__cdecl *ScriptOpen)(const char *,const char *);
static ScriptOpen originalScriptOpen;

static FILE *__cdecl openTempleScript(const char *path,const char *mode) {
    if (path && mode && !strcmp(mode,"rb") &&
        !stricmp(path,"Data\\Zone2Forest\\Zone2Forest.sim")) {
        FILE *archive=originalScriptOpen("Data\\Zone2Forest\\Welcome.sim",mode);
        if (archive) return archive;
    }
    return originalScriptOpen(path,mode);
}

static void selectTempleTiming(void) {
    ScriptOpen *entry=(ScriptOpen*)0x5ba2b0;
    DWORD old;
    if (!opcion("SIMON_TEMPLE_TIMING") || originalScriptOpen || !*entry ||
        memcmp((void*)0x437427,"\xff\x15\xb0\xa2\x5b\x00",6)) return;
    if (VirtualProtect(entry,sizeof *entry,PAGE_READWRITE,&old)) {
        originalScriptOpen=*entry;
        *entry=openTempleScript;
        VirtualProtect(entry,sizeof *entry,old,&old);
    }
}
