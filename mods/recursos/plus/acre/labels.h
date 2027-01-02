/* Keep the event names in sync with the invitation in pack-signs.c.
   The clerk takes Simon's first answer literally and enters it as a name. */
static const struct {
    const char *id, *first, *second, *scores, *answer;
} labels[] = {
    {"en", "Gnome Firing", "Contest", "SCORES", "Not Important"},
    {"de", "Wettbewerb im", "Gnomenschießen", "PUNKTE", "Nicht wichtig"},
    {"fr", "Concours de", "lancer de gnomes", "SCORES", "Peu importe"},
    {"it", "Gara di lancio", "degli gnomi", "PUNTI", "Non importa"},
    {"es", "Concurso de", "lanzamiento de gnomos", "PUNTOS", "No importa"},
    {"pl", "Konkurs", "strzelania gnomami", "WYNIKI", "Nieważne"},
    {"ru", "Турнир по", "стрельбе гномами", "ОЧКИ", "Неважно"}
};

static const char *entrants[] = {"Simon the Sorcerer", "Pat McGroin", "Jar Jar"};
/* 109. Simon gives the surname first. The clerk reads it back in this order. */
static const char spanishAlias[] = "Benito Camela";
