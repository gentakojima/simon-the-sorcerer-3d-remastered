"""Comprueba el mod 001 en copias temporales sin iniciar Wine."""

from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


MOD = Path(__file__).resolve().with_name("001_sin_snafu.py")
ORIGINALES = MOD.parent.parent / "originales" / MOD.stem


@unittest.skipUnless((ORIGINALES/"Simon3D.exe").is_file(), "Local GOG launch fixtures required")
class ArranqueDirecto(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "Simon 3D"
        shutil.copytree(ORIGINALES, self.juego)

    def ejecutar(self, accion, codigo=0):
        resultado = subprocess.run(
            [sys.executable, MOD, accion, "--juego", self.juego],
            capture_output=True, text=True,
        )
        self.assertEqual(resultado.returncode, codigo, resultado.stderr)

    def contenido(self):
        return {p.name: (p.read_bytes(), p.stat().st_mode) for p in self.juego.iterdir()}

    def test_ida_y_vuelta(self):
        original = self.contenido()
        self.ejecutar("estado")
        self.assertEqual(self.contenido(), original)
        self.ejecutar("aplicar")
        mod = self.contenido()
        antes, despues = original["Simon3D.exe"][0], mod["Simon3D.exe"][0]
        self.assertEqual(len(antes), len(despues))
        cambios = [i for i, (a, b) in enumerate(zip(antes, despues)) if a != b]
        self.assertEqual(cambios, [0x64F56, 0x10AE77, 0x10CCED, 0x10CCEE])
        for nombre in ("Jugar.sh", "Jugar.bat"):
            self.assertNotIn(b"-snafu", mod[nombre][0])
            self.assertEqual(mod[nombre][1], original[nombre][1])
        self.ejecutar("aplicar")
        self.assertEqual(self.contenido(), mod)
        self.ejecutar("revertir")
        self.ejecutar("revertir")
        self.assertEqual(self.contenido(), original)

    def test_version_desconocida(self):
        with (self.juego / "Simon3D.exe").open("ab") as archivo:
            archivo.write(b"otra version")
        previo = self.contenido()
        for accion in ("aplicar", "revertir"):
            self.ejecutar(accion, codigo=1)
            self.assertEqual(self.contenido(), previo)

    def test_lanzadores_opcionales(self):
        (self.juego / "Jugar.sh").unlink()
        (self.juego / "Jugar.bat").write_bytes(b"rem personalizado\r\n")
        previo = self.contenido()
        self.ejecutar("aplicar")
        self.assertNotEqual(self.contenido()["Simon3D.exe"], previo["Simon3D.exe"])
        self.assertEqual(self.contenido()["Jugar.bat"], previo["Jugar.bat"])
        self.ejecutar("revertir")
        self.assertEqual(self.contenido(), previo)


if __name__ == "__main__":
    unittest.main()
