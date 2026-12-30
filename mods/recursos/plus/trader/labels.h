/* Shop lettering follows the installed edition. Keep the trademarks on
   the products and the Tomb Trader logo consistent with the storefront. */
typedef struct {
    const char *id;
    const char *sign[3], *cards, *poster[2], *spine;
    const char *door[2], *bin[2];
    const char *sharpener[2], *keyring[2], *ice[2], *toys[2], *crisps;
    const char *greeting;
} Labels;

static const Labels labels[] = {
    {
        "en", {"OFFICIAL", "TEMPLE", "SOUVENIRS"}, "POSTCARDS",
        {"TEMPLE", "POSTERS"}, "POSTERS", {"NO", "ENTRY"}, {"TEMPLE", "CLEAN"},
        {"PENCIL", "SHARPENER"}, {"KEY", "RING"}, {"ICE", "CREAM"},
        {"TEMPLE", "TOYS"}, "CRISPS", "HELLO.. HOW CAN I HELP YOU?"
    }, {
        "de", {"OFFIZIELLE", "SOUVENIRS", "DES TEMPELS"}, "POSTKARTEN",
        {"TEMPEL-", "POSTER"}, "POSTER", {"KEIN", "ZUTRITT"}, {"TEMPEL", "SAUBER HALTEN"},
        {"ANSPITZER", ""}, {"SCHLÜSSEL-", "ANHÄNGER"}, {"SPEISEEIS", ""},
        {"TEMPEL-", "SPIELZEUG"}, "CHIPS", "HALLO.. WIE KANN ICH HELFEN?"
    }, {
        "fr", {"SOUVENIRS", "OFFICIELS", "DU TEMPLE"}, "CARTES POSTALES",
        {"AFFICHES", "DU TEMPLE"}, "AFFICHES", {"ENTRÉE", "INTERDITE"}, {"TEMPLE", "PROPRE"},
        {"TAILLE-", "CRAYON"}, {"PORTE-", "CLÉS"}, {"CRÈME", "GLACÉE"},
        {"JOUETS", "DU TEMPLE"}, "CHIPS", "BONJOUR.. PUIS-JE VOUS AIDER ?"
    }, {
        "it", {"SOUVENIR", "UFFICIALI", "DEL TEMPIO"}, "CARTOLINE",
        {"POSTER", "DEL TEMPIO"}, "POSTER", {"VIETATO", "ENTRARE"}, {"TEMPIO", "PULITO"},
        {"TEMPERAMATITE", ""}, {"PORTACHIAVI", ""}, {"GELATI", ""},
        {"GIOCATTOLI", "DEL TEMPIO"}, "PATATINE", "SALVE.. COME POSSO AIUTARTI?"
    }, {
        "es", {"RECUERDOS", "OFICIALES", "DEL TEMPLO"}, "POSTALES",
        {"PÓSTERES", "DEL TEMPLO"}, "PÓSTERES", {"NO", "PASAR"}, {"TEMPLO", "LIMPIO"},
        {"SACAPUNTAS", ""}, {"LLAVERO", ""}, {"HELADOS", ""},
        {"JUGUETES", "DEL TEMPLO"}, "PATATAS", "HOLA.. ¿EN QUÉ PUEDO AYUDARTE?"
    }, {
        "pl", {"OFICJALNE", "PAMIĄTKI", "ZE ŚWIĄTYNI"}, "POCZTÓWKI",
        {"PLAKATY", "ZE ŚWIĄTYNI"}, "PLAKATY", {"WSTĘP", "WZBRONIONY"}, {"CZYSTA", "ŚWIĄTYNIA"},
        {"TEMPERÓWKA", ""}, {"BRELOK", ""}, {"LODY", ""},
        {"ZABAWKI", "ZE ŚWIĄTYNI"}, "CHIPSY", "WITAJ.. W CZYM MOGĘ POMÓC?"
    }, {
        "ru", {"ОФИЦИАЛЬНЫЕ", "СУВЕНИРЫ", "ХРАМА"}, "ОТКРЫТКИ",
        {"ПЛАКАТЫ", "С ХРАМОМ"}, "ПЛАКАТЫ", {"ВХОД", "ЗАПРЕЩЁН"}, {"ЧИСТЫЙ", "ХРАМ"},
        {"ТОЧИЛКА", ""}, {"БРЕЛОК", ""}, {"МОРОЖЕНОЕ", ""},
        {"ИГРУШКИ", "ИЗ ХРАМА"}, "ЧИПСЫ", "ПРИВЕТ.. ЧЕМ МОГУ ПОМОЧЬ?"
    }
};
