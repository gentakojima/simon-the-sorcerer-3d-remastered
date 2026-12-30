"""Pruebas de los guiones en copias temporales de los originales de GOG."""

from pathlib import Path
import runpy
import shutil
import tempfile
import unittest


MODS = Path(__file__).resolve().parent
MOD = runpy.run_path(str(MODS / "005_inicio_directo.py"))
EJECUTAR = MOD["ejecutar"]
MENU, TEMPLO = MOD["MENU"], MOD["TEMPLO"]


@unittest.skipUnless((MODS.parent/"originales/005_inicio_directo").is_dir(), "Local intro scripts required")
class InicioDirecto(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "Simon 3D"
        shutil.copytree(MODS.parent / "originales" / "005_inicio_directo", self.juego)
        (self.juego / "Simon3D.exe").touch()
        self.inicial = self.archivos()

    def archivos(self):
        return {p: (self.juego / p).read_bytes() for p in (MENU, TEMPLO)}

    def test_variantes(self):
        EJECUTAR(self.juego, "estado")
        self.assertFalse((self.juego.parent / "originales").exists())
        EJECUTAR(self.juego, "aplicar")
        rapido = self.archivos()
        sim = MOD["sim"]
        for nombre in self.inicial:
            self.assertNotEqual(rapido[nombre], self.inicial[nombre])
            self.assertEqual(len(rapido[nombre]), len(self.inicial[nombre]))
        self.assertIn(sim("WaitProcedure OpeningStart"), rapido[MENU])
        for setting in ("FloatFlag 46 = 9600", "FloatFlag 47 = 150",
                        "SetBitFlag 607", "Flag 500 = 0", "Flag 501 = 300"):
            self.assertIn(sim(setting), rapido[MENU])
        self.assertIn(sim("Procedure Z1R1WaitForLever"), rapido[TEMPLO])
        self.assertIn(sim("IfBitFlagSet 1004"), rapido[TEMPLO])
        EJECUTAR(self.juego, "aplicar")
        self.assertEqual(rapido, self.archivos())
        EJECUTAR(self.juego, "aplicar", solo_intro=True)
        self.assertEqual(self.archivos(), {MENU: rapido[MENU], TEMPLO: self.inicial[TEMPLO]})
        EJECUTAR(self.juego, "aplicar")
        EJECUTAR(self.juego, "revertir")
        EJECUTAR(self.juego, "revertir")
        self.assertEqual(self.archivos(), self.inicial)

    def test_upgrade_early_release_from_backup(self):
        sim=MOD["sim"]
        EJECUTAR(self.juego, "aplicar")
        fixed=self.archivos()
        first=self.inicial[MENU]
        old=sim("procedure OpeningStart")
        legacy=first.replace(old,sim("procedure Z1Start").ljust(len(old)))
        (self.juego/MENU).write_bytes(legacy)
        EJECUTAR(self.juego,"aplicar")
        self.assertEqual(self.archivos(),fixed)
        (self.juego/MENU).write_bytes(legacy)
        EJECUTAR(self.juego,"revertir")
        self.assertEqual(self.archivos(),self.inicial)

    def test_preservar_cambios(self):
        (self.juego / TEMPLO).write_bytes(b"personalizado")
        anterior = self.archivos()
        with self.assertRaises(ValueError):
            EJECUTAR(self.juego, "aplicar")
        self.assertEqual(self.archivos(), anterior)

    def test_proteger_copia(self):
        EJECUTAR(self.juego, "aplicar")
        anterior = self.archivos()
        copia = self.juego.parent / "originales" / "005_inicio_directo" / TEMPLO
        copia.write_bytes(b"incompleta")
        with self.assertRaises(ValueError):
            EJECUTAR(self.juego, "revertir")
        self.assertEqual(self.archivos(), anterior)


if __name__ == "__main__":
    unittest.main()
