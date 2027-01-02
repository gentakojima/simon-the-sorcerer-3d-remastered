/* 049. A save contains a copy of the scene script, including the original
   LoadNif command. Select the alternate model when NetImmerse reads it.
   The game still sees its normal scene name and serializes that same name. */
typedef void *(__attribute__((thiscall)) *SceneReader)(void *,const char *,int);
static SceneReader readModel;
static int useTomb,useGrounds,useSimon,useLowerForest,useRavine,useTrader,useSummit,useFlames;
static int useFairy,useThrone;
/* 100, 104. Both the script reader and StreamNif use the same immutable
   list. Each of the two indexes can supply up to 256 models. Compare
   the whole relative path, including the zone. */
static struct { char source[96],copy[32]; } sceneFiles[512];
static unsigned sceneFileCount;

static void readSceneFiles(const char *folder) {
    char file[48];
    snprintf(file,sizeof file,"Data\\%s\\index.txt",folder);
    FILE *index=fopen(file,"r");
    if (!index) return;
    char name[100];
    for (unsigned n=0;n<256 && sceneFileCount<512 && fgets(name,sizeof name,index);n++) {
        size_t len=strcspn(name,"\r\n");
        if (len>=sizeof sceneFiles->source || len<10 || !name[len]) break;
        name[len]=0;
        if (_strnicmp(name,"Data\\",5) || _stricmp(name+len-4,".nif")) break;
        char *copy=sceneFiles[sceneFileCount].copy;
        snprintf(copy,sizeof sceneFiles->copy,"Data\\%s\\%03u.nif",folder,n);
        if (GetFileAttributesA(copy)!=INVALID_FILE_ATTRIBUTES)
            memcpy(sceneFiles[sceneFileCount++].source,name,len+1);
    }
    fclose(index);
}

static const char *sceneReplacement(const char *original) {
    if (!original) return NULL;
    char path[96];
    size_t len=strlen(original);
    if (len>=sizeof path || len<4 || _stricmp(original+len-4,".nif")) return NULL;
    for (size_t i=0;i<=len;i++) path[i]=original[i]=='/'?'\\':original[i];
    for (unsigned i=0;i<sceneFileCount;i++)
        if (!_stricmp(path,sceneFiles[i].source)) return sceneFiles[i].copy;
    if (useSimon && !_stricmp(path,"data\\simon.nif"))
        return "Data\\simonHD.nif";
    if (useFairy && !_stricmp(path,"Data\\fairy.nif"))
        return "Data\\fairyHD.nif";
    if (useFairy && !_stricmp(path,"Data\\Z1Temple\\TombFairy.nif"))
        return "Data\\Z1Temple\\TombFairyHD.nif";
    if (useLowerForest && !_stricmp(path,"data\\Zone2Forest\\Z2LOWERLAND.nif"))
        return "Data\\Zone2Forest\\lowerHD.nif";
    if (useRavine && !_stricmp(path,"data\\Zone2Forest\\Z2UPPERLAND.nif"))
        return "Data\\Zone2Forest\\upperHD.nif";
    if (useTomb && !_stricmp(path,"data\\Z1Temple\\tomb.nif"))
        return "Data\\Z1Temple\\altarHD.nif";
    if (useGrounds && !_stricmp(path,"data\\Zone2Forest\\Z2SUB2TEMPLEGROUNDS.nif"))
        return "Data\\Zone2Forest\\groundsHD.nif";
    if (useTrader && !_stricmp(path,"data\\Zone2Forest\\Z2SUB2SOUVENIRPRIEST.nif"))
        return "Data\\Zone2Forest\\vendorHD.nif";
    if (useSummit && !_stricmp(path,"data\\Zone2Forest\\Z2SUB2BELLPRIEST.nif"))
        return "Data\\Zone2Forest\\ringerHD.nif";
    if (useThrone) {
        if (!_stricmp(path,"Data\\Zone2Forest\\Z2SUB2HIGHPRIEST1.nif"))
            return "Data\\Zone2Forest\\priestHD.nif";
        if (!_stricmp(path,"Data\\Zone2Forest\\Z2SUB2CUTSCENE2B.nif"))
            return "Data\\Zone2Forest\\handoffHD.nif";
        if (!_stricmp(path,"Data\\Zone2Forest\\Z2CSCENE2CLETTER.nif"))
            return "Data\\Zone2Forest\\letterHD.nif";
        if (!_stricmp(path,"Icons\\HighPriestLetter.nif"))
            return "Icons\\CalypsoHD.nif";
    }
    if (useFlames) {
        static const char *const fires[][2]={
            {"Data\\Z1Temple\\flames.nif","Data\\Z1Temple\\candleHD.nif"},
            {"Data\\Z3Carnival\\carnival.nif","Data\\Z3Carnival\\carnivalHD.nif"},
            {"Data\\Z3Carnival\\flames.nif","Data\\Z3Carnival\\fireHD.nif"},
            {"Data\\Z3City\\city.nif","Data\\Z3City\\cityHD.nif"},
            {"Data\\Z9Nexus\\fade_city.nif","Data\\Z9Nexus\\fadeHD.nif"},
            {"Data\\Zone7Fortress\\newcamp.nif","Data\\Zone7Fortress\\campHD.nif"}
        };
        for (unsigned i=0;i<sizeof fires/sizeof *fires;i++) {
            if (!_stricmp(path,fires[i][0])) return fires[i][1];
        }
    }
    return NULL;
}

static void *__attribute__((thiscall)) openSceneModel(void *self,const char *path,int mode) {
    const char *replacement=mode==0x21?sceneReplacement(path):NULL;
    if (replacement) {
        void *f=readModel(self,replacement,mode);
        if (f) return f;
    }
    return readModel(self,path,mode);
}

/* StreamNif sizes the file before opening it. Both calls must see the
   same model or the streaming buffer can truncate a longer track. */
typedef int (__cdecl *ModelStat)(const char *,void *);
typedef void *(__cdecl *ModelStream)(const char *,int);
static ModelStat originalStat;
static ModelStream originalStream;
static int __cdecl sizeSceneModel(const char *path,void *info) {
    const char *copy=sceneReplacement(path);
    return originalStat(copy?copy:path,info);
}
static void *__cdecl streamSceneModel(const char *path,int mode) {
    const char *copy=mode==0x21?sceneReplacement(path):NULL;
    return originalStream(copy?copy:path,mode);
}

static void selectTempleModel(void) {
    /* This is the game's NetImmerse filebuf::open import. Check the
       specific read site in the supported GOG and Steam executables. */
    if (readModel) return;
    useTomb=opcion("SIMON_ALTAR_MASK") || opcion("SIMON_TEMPLE_WALLS") ||
            opcion("SIMON_CHAMBER_ES") || opcion("SIMON_TEMPLE_INTERIORS");
    int signs=opcion("SIMON_WAY_SIGNS");
    int nature=opcion("SIMON_NATURE");
    useRavine=opcion("SIMON_RAVINE_ROCK") || nature;
    useLowerForest=signs || useRavine || opcion("SIMON_CONTEST_POSTER") ||
                   opcion("SIMON_ACRE_GAP") || opcion("SIMON_ACRE_FLOOR");
    useTrader=opcion("SIMON_TOMB_TRADER");
    useSummit=opcion("SIMON_TEMPLE_SUMMIT");
    useThrone=opcion("SIMON_THRONE");
    useGrounds=signs || useRavine || useTrader || useSummit || useThrone ||
               opcion("SIMON_TREE_FLOOR") || opcion("SIMON_TEMPLE_GROUNDS") ||
               opcion("SIMON_TREE_STAIRS") || opcion("SIMON_JUDAS_HUT") || opcion("SIMON_VILLAGE_HUTS");
    useSimon=opcion("SIMON_SIMON_FACES") || opcion("SIMON_SIMON_OUTFIT");
    useFlames=opcion("SIMON_FLAMES");
    useFairy=opcion("SIMON_FAIRY_HD");
    int cameras=opcion("SIMON_INTRO_CAMERAS");
    if (!useTomb && !useGrounds && !useLowerForest && !useSimon && !useFlames && !cameras && !useFairy) return;
    SceneReader *entry=(SceneReader*)0x5ba1c0;
    if (memcmp((void*)0x4d80b3,"\x8b\xcf\xff\x15\xc0\xa1\x5b\x00",8)) return;
    ModelStat *size=(ModelStat*)0x5ba218;
    ModelStream *stream=(ModelStream*)0x5ba0f8;
    int indexed=cameras || nature || useFairy || useThrone;
    if (indexed && (!*size || !*stream ||
        memcmp((void*)0x4d862d,"\xff\x15\x18\xa2\x5b\x00",6) ||
        memcmp((void*)0x4d86f0,"\x6a\x21\x52\xff\x15\xf8\xa0\x5b\x00",9))) indexed=0;
    if (indexed && cameras) readSceneFiles("CameraMoves");
    if (indexed && nature) readSceneFiles("NatureHD");
    DWORD old;
    /* All three imports share this page. Install the two streaming
       callbacks together, before the first scene starts loading. */
    if (*entry && VirtualProtect((void*)0x5ba000,0x1000,PAGE_READWRITE,&old)) {
        readModel=*entry;
        *entry=openSceneModel;
        if (indexed) {
            originalStat=*size;
            originalStream=*stream;
            *size=sizeSceneModel;
            *stream=streamSceneModel;
        }
        VirtualProtect((void*)0x5ba000,0x1000,old,&old);
    }
}
