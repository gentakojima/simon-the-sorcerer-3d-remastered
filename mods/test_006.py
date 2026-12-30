"""Pruebas del audio de capítulo, compatibles con los mods 001 y 003."""

from hashlib import sha256
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import unittest


MODS = Path(__file__).resolve().parent
ORIG = MODS.parent / "originales"
UNO = runpy.run_path(str(MODS / "001_sin_snafu.py"))["ejecutar"]
TRES = runpy.run_path(str(MODS / "003_carga_silenciosa.py"))["ejecutar"]
MOD = runpy.run_path(str(MODS / "006_carga_capitulo.py"))
SEIS = MOD["ejecutar"]


@unittest.skipUnless((ORIG/"001_sin_snafu/Simon3D.exe").is_file() and
                     (ORIG/"003_carga_silenciosa/Music/loading.mp3").is_file(), "Local GOG fixtures required")
class CargaCapitulo(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "Simon 3D"
        shutil.copytree(ORIG / "001_sin_snafu", self.juego)
        shutil.copytree(ORIG / "003_carga_silenciosa", self.juego, dirs_exist_ok=True)
        self.exe = self.juego / "Simon3D.exe"
        self.audio = self.juego / "Music/capitulo.mp3"
        self.larga = self.juego / "Music/loading.mp3"

    def archivos(self):
        return {p.relative_to(self.juego): (sha256(p.read_bytes()).hexdigest(), p.stat().st_mode)
                for p in self.juego.rglob("*") if p.is_file()}

    def test_interaccion(self):
        original = self.archivos()
        SEIS(self.juego, "estado")
        SEIS(self.juego, "aplicar")
        solo_seis = self.archivos()
        self.assertTrue(self.larga.exists())
        self.assertEqual(sha256(self.audio.read_bytes()).hexdigest(), MOD["SHA_AUDIO"])
        UNO(self.juego, "aplicar")
        TRES(self.juego, "aplicar")
        todos = self.archivos()
        self.assertFalse(self.larga.exists())
        SEIS(self.juego, "revertir")
        self.assertFalse(self.audio.exists())
        SEIS(self.juego, "aplicar")
        SEIS(self.juego, "aplicar")
        self.assertEqual(self.archivos(), todos)
        TRES(self.juego, "revertir")
        UNO(self.juego, "revertir")
        self.assertEqual(self.archivos(), solo_seis)
        SEIS(self.juego, "revertir")
        SEIS(self.juego, "revertir")
        self.assertEqual(self.archivos(), original)

    def test_reparar_pista_ausente(self):
        SEIS(self.juego, "aplicar")
        self.audio.unlink()
        SEIS(self.juego, "aplicar")
        self.assertEqual(self.audio.read_bytes(), MOD["RECURSO"].read_bytes())

    def test_conservar_ajenos(self):
        for p in (self.audio, self.audio.with_name("CAPITULO.MP3"), self.exe):
            p.write_bytes(b"personalizado")
            anterior = self.archivos()
            for accion in ("aplicar", "revertir"):
                with self.assertRaises(ValueError):
                    SEIS(self.juego, accion)
                self.assertEqual(anterior, self.archivos())
            p.unlink()

    @unittest.skipUnless(shutil.which("ffprobe"), "Prueba opcional con ffprobe")
    def test_duracion(self):
        salida = subprocess.check_output(["ffprobe", "-v", "error", "-show_entries",
                                          "format=duration", "-of", "csv=p=0", MOD["RECURSO"]])
        self.assertAlmostEqual(float(salida), 2.43, places=2)


if __name__ == "__main__":
    unittest.main()
