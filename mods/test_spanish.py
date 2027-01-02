"""Verify Spanish revisions with synthetic text only."""
from contextlib import redirect_stdout
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import acre_gap
import plus
import spanish


class Revision(unittest.TestCase):
    def test_chamber_revision_only_changes_the_spanish_inscription(self):
        for lang in plus.LANGUAGES:
            original = plus.summit_textures(lang)
            revised = plus.summit_textures(lang, spanish_revision=True)
            if lang != "es":
                self.assertEqual(original, revised)
                continue
            changes = [(a[3], b[3]) for a, b in zip(original, revised) if a != b]
            self.assertEqual(changes, [("Sanctum.es", "Sanctum.es.109")])
            before, after = (plus.texture_bytes(name, 1) for name in changes[0])
            self.assertEqual(len(after), 1024 * 1024 * 3)
            self.assertNotEqual(before, after)
            # Include the resampling margin but keep the surrounding carving intact.
            for y in range(1024):
                row = y * 1024 * 3
                left, right = (130, 895) if 668 <= y < 753 else (0, 0)
                self.assertEqual(before[row:row+left*3], after[row:row+left*3])
                self.assertEqual(before[row+right*3:row+3072], after[row+right*3:row+3072])

    def test_contest_alias_only_changes_the_matching_spanish_registration(self):
        for language in plus.LANGUAGES:
            normal = plus.directions(acre_gap.ACRE_GAP, language)
            revised = plus.directions(acre_gap.ACRE_GAP, language, spanish_revision=True)
            if language != "es":
                self.assertEqual(normal, revised)
                continue
            changed = [(a, b) for a, b in zip(normal, revised) if a != b]
            self.assertEqual([a[-1] for a, b in changed], list(range(5)))
            before, after = (plus.texture_bytes(row[3], 1) for row in changed[0])
            # Registration number 2 uses texture index 3 after the empty board.
            start = (3 * 512 + 312) * 1024 * 3
            end = start + 112 * 1024 * 3
            self.assertEqual(before[:start], after[:start])
            self.assertEqual(before[end:], after[end:])
            self.assertNotEqual(before[start:end], after[start:end])
            self.assertEqual(after[start:end], (plus.RECURSOS / "acre/Alias.es.rgb").read_bytes())

    def test_installed_profiles_enable_the_revision_independently_of_artwork(self):
        default = plus.validar_opciones({"journal": True, "hd_textures": False})
        self.assertTrue(plus.scene_options(default)["spanish_revision"])
        default["spanish_revision"] = False
        self.assertFalse(plus.validar_opciones(default)["spanish_revision"])

    def test_catalog_bounds(self):
        changes = spanish.read()
        self.assertTrue(changes)
        for key, (length, edits) in changes.items():
            self.assertLess(key, 1 << 64)
            self.assertTrue(all(0 <= start <= end <= length for start, end, _ in edits))

    def test_edit_and_restore(self):
        with tempfile.TemporaryDirectory() as folder:
            catalog = Path(folder)/"delta.tsv"
            sheet = Path(folder)/"work.tsv"
            sheet.write_text("  Que   dia es hoy?\t¿Qué día es hoy?\n", encoding="utf-8")
            spanish.update(sheet, catalog)
            code = spanish.key("Que dia es hoy?")
            self.assertIn(code, spanish.read(catalog))
            sheet.write_text("Que dia es hoy?\tQue dia es hoy?\n", encoding="utf-8")
            spanish.update(sheet, catalog)
            self.assertFalse(spanish.read(catalog))
            sheet.write_text("hola\t" + "x"*512 + "\n", encoding="utf-8")
            with self.assertRaises(ValueError):
                spanish.update(sheet, catalog)
            self.assertFalse(spanish.read(catalog))

    @unittest.skipUnless(shutil.which("cc"), "Native compiler required")
    def test_runtime_search_replacements_and_unchanged_fallback(self):
        pairs = (("Que dia es hoy?", "¿Qué día es hoy?"),
                 ("Ja!!", "¡Ja!"), ("Un caja", "Una caja"), ("Eh...", "Eh…"))
        with tempfile.TemporaryDirectory() as folder:
            temp = Path(folder)
            changes = {spanish.key(a): (len(a), spanish.difference(a, b)) for a, b in pairs}
            with (temp/"spanish.inc").open("w") as stream, redirect_stdout(stream):
                spanish.emit(changes)
            src = temp/"check.c"
            src.write_text("""
#include <assert.h>
#include <string.h>
#include <wchar.h>
typedef wchar_t WCHAR;
enum { LINE_LEN=512 };
#include "spanish.h"
static void check(const WCHAR *input,const WCHAR *want,int limit) {
    WCHAR line[LINE_LEN];
    wcscpy(line,input);
    int size=reviseSpanish(line,(int)wcslen(input),limit);
    assert(size==(int)wcslen(want) && !wcscmp(line,want));
}
int main(void) {
""" + "".join(f'    check(L"{a}",L"{b}",LINE_LEN);\n' for a,b in pairs) + """
    check(L"Un caja",L"Un caja",8);
    check(L"Otra cosa",L"Otra cosa",LINE_LEN);
    WCHAR choice[LINE_LEN]=L"2. Que dia es hoy?";
    int n=reviseSpanishChoice(choice,wcslen(choice),LINE_LEN);
    assert(n==(int)wcslen(choice) && !wcscmp(choice,L"2. ¿Qué día es hoy?"));
    wcscpy(choice,L"12. Un caja");
    n=reviseSpanishChoice(choice,wcslen(choice),12);
    assert(n==11 && !wcscmp(choice,L"12. Un caja"));
    n=reviseSpanishChoice(choice,n,13);
    assert(n==12 && !wcscmp(choice,L"12. Una caja"));
    wcscpy(choice,L"Ja!!");
    assert(reviseSpanishChoice(choice,4,LINE_LEN)==4 && !wcscmp(choice,L"¡Ja!"));
    return 0;
}
""", encoding="utf-8")
            binary = temp/"check"
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-I", temp, "-I", plus.RECURSOS, src, "-o", binary], check=True)
            subprocess.run([binary], check=True)
