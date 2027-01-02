"""Common UTF-8 catalogue for the adapter and in-game labels."""
from pathlib import Path
import json

STRINGS = Path(__file__).parent / "recursos/plus/strings.tsv"
LANGUAGES = ("en", "de", "fr", "it", "es", "pl", "ru")


def chamber_wall(lang, *, spanish_revision=False):
    """The ceremony, the chamber and the view through the roof share one inscription."""
    if lang == "es" and spanish_revision:
        return "Sanctum.es.109"
    return "Sanctum" if lang == "en" else "Sanctum." + lang


def read_table(path=STRINGS):
    header, *rows = path.read_text(encoding="utf-8").splitlines()
    if tuple(header.split("\t")) != LANGUAGES:
        raise ValueError(f"Unexpected language order in {path}")
    values = {}
    for number, line in enumerate(rows, 2):
        fields = line.split("\t")
        if (len(fields) != len(LANGUAGES) or not all(fields) or fields[0] in values
                or any("\0" in x or len(x) >= 256 for x in fields)):
            raise ValueError(f"Check catalogue row {number} in {path}")
        values[fields[0]] = tuple(fields)
    return values


def translator(lang):
    index = LANGUAGES.index(lang)
    entries = read_table()
    def translate(text):
        return "\n".join(entries[s][index] if s in entries else s for s in text.split("\n"))
    return translate


if __name__ == "__main__":
    print(f"enum {{ LANGUAGE_COUNT={len(LANGUAGES)} }};")
    print("static const char *const catalog[][LANGUAGE_COUNT]={")
    for row in read_table().values():
        print("    {"+",".join(json.dumps(s, ensure_ascii=False) for s in row)+"},")
    print("};")
