"""Pruebas locales de instalación y compatibilidad, sin Wine ni red."""

import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


MODS = Path(__file__).resolve().parent
UNO = MODS / "001_sin_snafu.py"
DOS = MODS / "002_vulkan.py"
ORIGINALES = MODS.parent / "originales" / UNO.stem
DLL = "44ac0da4579d77107deb62a10e9ef8ad53e90c83e21499af4229b6a00a4e4245"


@unittest.skipUnless((ORIGINALES/"Simon3D.exe").is_file(), "Local GOG launch fixtures required")
class Vulkan(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "Simon 3D"
        shutil.copytree(ORIGINALES, self.juego)

    def ejecutar(self, mod, accion, codigo=0):
        r = subprocess.run([sys.executable, mod, accion, "--juego", self.juego],
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, codigo, r.stderr)

    def estado(self):
        return {p.name: (hashlib.sha256(p.read_bytes()).hexdigest(), p.stat().st_mode)
                for p in self.juego.iterdir()}

    def test_interaccion_con_001(self):
        inicial = self.estado()
        self.ejecutar(UNO, "aplicar")
        solo_uno = self.estado()
        self.ejecutar(DOS, "aplicar")
        ambos = self.estado()
        self.assertEqual(ambos["ddraw.dll"][0], DLL)
        self.assertEqual(ambos["Simon3D.exe"], solo_uno["Simon3D.exe"])
        self.assertEqual(ambos["Jugar.sh"][1], inicial["Jugar.sh"][1])
        self.assertNotIn("-snafu", (self.juego / "Jugar.sh").read_text())
        self.ejecutar(DOS, "estado")
        self.ejecutar(DOS, "aplicar")
        self.assertEqual(self.estado(), ambos)
        self.ejecutar(UNO, "revertir")
        self.assertIn("-snafu", (self.juego / "Jugar.sh").read_text())
        self.ejecutar(DOS, "revertir")
        self.assertEqual(self.estado(), inicial)
        self.ejecutar(DOS, "aplicar")
        self.ejecutar(UNO, "aplicar")
        self.assertEqual(self.estado(), ambos)
        self.ejecutar(DOS, "revertir")
        self.ejecutar(DOS, "revertir")
        self.assertEqual(self.estado(), solo_uno)

    def test_conservar_archivos_ajenos(self):
        for nombre in ("ddraw.dll", "DDRAW.DLL", "Jugar.sh"):
            ruta = self.juego / nombre
            ruta.write_bytes(b"personalizado")
            anterior = self.estado()
            for accion in ("aplicar", "revertir"):
                self.ejecutar(DOS, accion, codigo=1)
                self.assertEqual(self.estado(), anterior)
            ruta.unlink()

    def test_instalacion_sin_lanzador(self):
        (self.juego / "Jugar.sh").unlink()
        anterior = self.estado()
        self.ejecutar(DOS, "aplicar")
        self.assertEqual(self.estado()["ddraw.dll"][0], DLL)
        self.ejecutar(DOS, "revertir")
        self.assertEqual(self.estado(), anterior)

    def test_recuperar_instalacion_parcial(self):
        self.ejecutar(DOS, "aplicar")
        activa = self.estado()
        (self.juego / "ddraw.dll").unlink()
        self.ejecutar(DOS, "aplicar")
        self.assertEqual(self.estado(), activa)


if __name__ == "__main__":
    unittest.main()
