/* 049. A save contains a copy of the scene script, including the original
   LoadNif command. Select the alternate model when NetImmerse reads it.
   The game still sees its normal scene name and serializes that same name. */
typedef void *(__attribute__((thiscall)) *SceneReader)(void *,const char *,int);
static SceneReader readModel;
static int useTomb,useGrounds,useSimon,useLowerForest,useRavine,useTrader,useSummit,useFlames;
static void *__attribute__((thiscall)) openSceneModel(void *self,const char *path,int mode) {
    const char *replacement=NULL;
    if (path && mode==0x21) {
        if (useSimon && !_stricmp(path,"data\\simon.nif"))
            replacement="Data\\simonHD.nif";
        if (useLowerForest && !_stricmp(path,"data\\Zone2Forest\\Z2LOWERLAND.nif"))
            replacement="Data\\Zone2Forest\\lowerHD.nif";
        if (useRavine && !_stricmp(path,"data\\Zone2Forest\\Z2UPPERLAND.nif"))
            replacement="Data\\Zone2Forest\\upperHD.nif";
        if (useTomb && !_stricmp(path,"data\\Z1Temple\\tomb.nif"))
            replacement="Data\\Z1Temple\\altarHD.nif";
        if (useGrounds && !_stricmp(path,"data\\Zone2Forest\\Z2SUB2TEMPLEGROUNDS.nif"))
            replacement="Data\\Zone2Forest\\groundsHD.nif";
        if (useTrader && !_stricmp(path,"data\\Zone2Forest\\Z2SUB2SOUVENIRPRIEST.nif"))
            replacement="Data\\Zone2Forest\\vendorHD.nif";
        if (useSummit && !_stricmp(path,"data\\Zone2Forest\\Z2SUB2BELLPRIEST.nif"))
            replacement="Data\\Zone2Forest\\ringerHD.nif";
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
                if (!_stricmp(path,fires[i][0])) {
                    replacement=fires[i][1];
                    break;
                }
            }
        }
    }
    if (replacement) {
        void *f=readModel(self,replacement,mode);
        if (f) return f;
    }
    return readModel(self,path,mode);
}
static void selectTempleModel(void) {
    /* This is the game's NetImmerse filebuf::open import. Check the
       specific read site in the supported GOG and Steam executables. */
    if (readModel) return;
    useTomb=opcion("SIMON_ALTAR_MASK") || opcion("SIMON_TEMPLE_WALLS") ||
            opcion("SIMON_CHAMBER_ES") || opcion("SIMON_TEMPLE_INTERIORS");
    int signs=opcion("SIMON_WAY_SIGNS");
    useRavine=opcion("SIMON_RAVINE_ROCK");
    useLowerForest=signs || useRavine || opcion("SIMON_CONTEST_POSTER") || opcion("SIMON_ACRE_GAP");
    useTrader=opcion("SIMON_TOMB_TRADER");
    useSummit=opcion("SIMON_TEMPLE_SUMMIT");
    useGrounds=signs || useRavine || useTrader || useSummit ||
               opcion("SIMON_TREE_FLOOR") || opcion("SIMON_TEMPLE_GROUNDS") ||
               opcion("SIMON_TREE_STAIRS") || opcion("SIMON_JUDAS_HUT") || opcion("SIMON_VILLAGE_HUTS");
    useSimon=opcion("SIMON_SIMON_FACES") || opcion("SIMON_SIMON_OUTFIT");
    useFlames=opcion("SIMON_FLAMES");
    if (!useTomb && !useGrounds && !useLowerForest && !useSimon && !useFlames) return;
    SceneReader *entry=(SceneReader*)0x5ba1c0;
    if (memcmp((void*)0x4d80b3,"\x8b\xcf\xff\x15\xc0\xa1\x5b\x00",8)) return;
    DWORD old;
    if (*entry && VirtualProtect(entry,sizeof *entry,PAGE_READWRITE,&old)) {
        readModel=*entry;
        *entry=openSceneModel;
        VirtualProtect(entry,sizeof *entry,old,&old);
    }
}
