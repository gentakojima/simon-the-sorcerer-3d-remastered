"""Pruebas del tamaño del escritorio y del lanzador con y sin los demás mods."""

from hashlib import sha256
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import unittest


MODS = Path(__file__).resolve().parent
ORIG = MODS.parent / "originales"
UNO, DOS, CUATRO, SEIS, SIETE = [
    runpy.run_path(str(next(MODS.glob(f"{i:03}_*.py"))))["ejecutar"] for i in (1, 2, 4, 6, 7)
]


@unittest.skipUnless((ORIG/"001_sin_snafu/Simon3D.exe").is_file(), "Local GOG launch fixtures required")
class Resolucion(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "Simon 3D"
        shutil.copytree(ORIG / "001_sin_snafu", self.juego)
        (self.juego / "Music").mkdir()
        self.sh = self.juego / "Jugar.sh"
        self.ajustes = self.juego / "settings.txt"
        wine = self.juego.parent / "wine"
        wine.write_text('#!/bin/sh\nprintf "%s\\n" "$@"\n')
        wine.chmod(0o755)
        self.env = dict(os.environ, PATH=str(wine.parent) + os.pathsep + os.environ["PATH"],
                        XDG_DATA_HOME=str(wine.parent), SIMON_MANDO="1")

    def lanzar(self, *args):
        return subprocess.check_output([self.sh, *args], env=self.env, text=True).splitlines()

    def archivos(self):
        return {p.relative_to(self.juego): (sha256(p.read_bytes()).hexdigest(), p.stat().st_mode)
                for p in self.juego.rglob("*") if p.is_file()}

    def test_medidas(self):
        SIETE(self.juego, "aplicar")
        self.assertIn("/desktop=Simon3D,800x600", self.lanzar())
        for texto, esperado in (("1024 * 768 * 32", "1024x768"), ("640*480*16", "640x480"),
                                ("800 * 600 * 32", "800x600"), ("incompleto", "800x600"),
                                ("1024*768*32 --extra", "800x600")):
            datos = f"Primary Display Driver\r\n{texto}\r\nOn\r\n".encode()
            self.ajustes.write_bytes(datos)
            self.assertEqual(self.lanzar()[1], "/desktop=Simon3D," + esperado)
            self.assertEqual(self.ajustes.read_bytes(), datos)

    def test_compatibilidad(self):
        self.ajustes.write_bytes(b"Driver\r\n1024 * 768 * 32\r\n")
        original = self.archivos()
        for mod in (SIETE, SEIS, CUATRO, DOS, UNO):
            mod(self.juego, "aplicar")
        activos = self.archivos()
        for opcion in ("--fps", "--classic", "--clasico"):
            self.assertEqual(self.lanzar(opcion), ["explorer", "/desktop=Simon3D,1024x768",
                                                   "SimonMando.exe", "Simon3D.exe"])
        SIETE(self.juego, "revertir")
        self.assertEqual(self.lanzar()[1], "/desktop=Simon3D,800x600")
        SIETE(self.juego, "aplicar")
        SIETE(self.juego, "aplicar")
        self.assertEqual(self.archivos(), activos)
        for mod in (DOS, CUATRO, SEIS, UNO, SIETE):
            mod(self.juego, "revertir")
        self.assertEqual(self.archivos(), original)

    def test_conservar_ajenos(self):
        self.sh.write_text("personalizado")
        with self.assertRaises(ValueError):
            SIETE(self.juego, "aplicar")
        self.assertEqual(self.sh.read_text(), "personalizado")


if __name__ == "__main__":
    unittest.main()
