"""Prueba el mod 003 en copias temporales sin iniciar Wine."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


MODS = Path(__file__).resolve().parent
MOD = MODS / "003_carga_silenciosa.py"
PISTA = Path("Music/loading.mp3")
COPIA = Path("originales") / MOD.stem / PISTA


@unittest.skipUnless((MODS.parent/COPIA).is_file(), "Original GOG loading track required")
class CargaSilenciosa(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.raiz = Path(temporal.name)
        self.juego = self.raiz / "Simon 3D"
        self.pista = self.juego / PISTA
        self.copia = self.raiz / COPIA
        self.pista.parent.mkdir(parents=True)
        self.original = (MODS.parent / COPIA).read_bytes()
        self.pista.write_bytes(self.original)
        (self.juego / "Simon3D.exe").touch()
        (self.juego / "Sound3.wav").write_bytes(b"sonido del configurador")
        (self.juego / "Music/intro1.mp3").write_bytes(b"intro")

    def ejecutar(self, accion, codigo=0):
        r = subprocess.run([sys.executable, MOD, accion, "--juego", self.juego],
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, codigo, r.stderr)

    def test_ida_y_vuelta(self):
        self.ejecutar("estado")
        self.assertFalse(self.copia.exists())
        for _ in range(2):
            self.ejecutar("aplicar")
            self.assertFalse(self.pista.exists())
            self.assertEqual(self.copia.read_bytes(), self.original)
        for _ in range(2):
            self.ejecutar("revertir")
            self.assertEqual(self.pista.read_bytes(), self.original)
            self.assertEqual(self.copia.read_bytes(), self.original)
        self.assertEqual((self.juego / "Sound3.wav").read_bytes(), b"sonido del configurador")
        self.assertEqual((self.juego / "Music/intro1.mp3").read_bytes(), b"intro")

    def test_proteger_ediciones(self):
        self.pista.write_bytes(b"otra pista")
        for accion in ("aplicar", "revertir"):
            self.ejecutar(accion, codigo=1)
            self.assertEqual(self.pista.read_bytes(), b"otra pista")
        self.assertFalse(self.copia.exists())

    def test_copia_danada(self):
        self.copia.parent.mkdir(parents=True)
        self.copia.write_bytes(b"otra copia")
        self.ejecutar("aplicar", codigo=1)
        self.assertEqual(self.pista.read_bytes(), self.original)
        self.pista.unlink()
        self.ejecutar("revertir", codigo=1)
        self.assertFalse(self.pista.exists())

    def test_ausencia_de_ambos_archivos(self):
        self.pista.unlink()
        for accion in ("estado", "aplicar", "revertir"):
            self.ejecutar(accion, codigo=1)
        self.assertFalse(self.copia.exists())


if __name__ == "__main__":
    unittest.main()
