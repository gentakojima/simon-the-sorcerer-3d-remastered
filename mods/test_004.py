"""Pruebas del lanzador con mando sin ejecutar Wine."""

from hashlib import sha256
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch


MODS = Path(__file__).resolve().parent
RAIZ = MODS.parent / "originales"
UNO = runpy.run_path(str(MODS / "001_sin_snafu.py"))["ejecutar"]
DOS = runpy.run_path(str(MODS / "002_vulkan.py"))["ejecutar"]
CUATRO = runpy.run_path(str(MODS / "004_mando.py"))
MANDO = CUATRO["ejecutar"]


@unittest.skipUnless((RAIZ/"001_sin_snafu/Simon3D.exe").is_file(), "Local GOG launch fixtures required")
class Mando(unittest.TestCase):
    def setUp(self):
        temporal = tempfile.TemporaryDirectory()
        self.addCleanup(temporal.cleanup)
        self.juego = Path(temporal.name) / "Simon 3D"
        shutil.copytree(RAIZ / "001_sin_snafu", self.juego)
        self.sh = self.juego / "Jugar.sh"
        self.exe = self.juego / "SimonMando.exe"

    def archivos(self):
        return {p.name: (sha256(p.read_bytes()).hexdigest(), p.stat().st_mode)
                for p in self.juego.iterdir()}

    def test_combinaciones(self):
        inicial = self.archivos()
        for mods in ((), (UNO,), (DOS,), (UNO, DOS)):
            with self.subTest(mods=mods):
                for mod in mods:
                    mod(self.juego, "aplicar")
                previo = self.archivos()
                MANDO(self.juego, "aplicar")
                despues = self.archivos()
                self.assertEqual(despues[self.exe.name][0], CUATRO["SHA_MANDO"])
                MANDO(self.juego, "estado")
                MANDO(self.juego, "aplicar")
                self.assertEqual(self.archivos(), despues)
                MANDO(self.juego, "revertir")
                self.assertEqual(self.archivos(), previo)
                MANDO(self.juego, "aplicar")
                for mod in mods:
                    mod(self.juego, "revertir")
                MANDO(self.juego, "revertir")
                self.assertEqual(self.archivos(), inicial)

    def test_lanzador(self):
        for mod in (MANDO, DOS, UNO):
            mod(self.juego, "aplicar")
        carpeta = self.juego.parent
        wine = carpeta / "wine"
        wine.write_text('#!/bin/sh\nprintf "%s\\n" "$@" "$WINEDLLOVERRIDES" "$DXVK_HUD"\n')
        wine.chmod(0o755)
        with patch.dict(os.environ, PATH=str(carpeta) + os.pathsep + os.environ["PATH"],
                        XDG_DATA_HOME=str(carpeta), SIMON_MANDO="1", DXVK_HUD=""):
            def lanzar(*args):
                return subprocess.check_output([self.sh, *args], text=True).splitlines()
            self.assertEqual(lanzar()[:4], ["explorer", "/desktop=Simon3D,800x600",
                                           "SimonMando.exe", "Simon3D.exe"])
            self.assertIn("fps", lanzar("--fps")[-1])
            self.assertIn("ddraw=b;", lanzar("--clasico")[-2])
            os.environ["SIMON_MANDO"] = "0"
            self.assertEqual(lanzar()[2], "Simon3D.exe")

    def test_prefijo_dedicado(self):
        prefijo = self.juego.parent / "wine"
        prefijo.mkdir()
        (prefijo / "system.reg").touch()
        valor = b"    DisableHidraw    REG_DWORD    0x1\r\n"
        with patch("subprocess.check_output", side_effect=[b"", b"", valor, valor, b""]) as reg:
            MANDO(self.juego, "aplicar", prefijo)
            MANDO(self.juego, "aplicar", prefijo)
            MANDO(self.juego, "revertir", prefijo)
            self.assertEqual([llamada.args[0][2] for llamada in reg.call_args_list],
                             ["query", "add", "query", "query", "delete"])
            for llamada in reg.call_args_list:
                self.assertEqual(llamada.kwargs["env"]["WINEPREFIX"], str(prefijo))
        with patch("subprocess.check_output", return_value=valor) as reg:
            MANDO(self.juego, "aplicar", prefijo)
            MANDO(self.juego, "revertir", prefijo)
            self.assertEqual(reg.call_count, 1)
            self.assertEqual(reg.call_args.args[0][2], "query")

    def test_incompleto_y_sin_lanzador(self):
        MANDO(self.juego, "aplicar")
        self.exe.unlink()
        MANDO(self.juego, "aplicar")
        self.assertTrue(self.exe.is_file())
        self.sh.unlink()
        MANDO(self.juego, "revertir")
        MANDO(self.juego, "aplicar")
        self.assertTrue(self.exe.is_file())
        self.assertFalse(self.sh.exists())

    def test_preservar_archivos(self):
        for ruta in (self.exe, self.juego / "SIMONMANDO.EXE", self.sh):
            ruta.write_bytes(b"personalizado")
            anterior = self.archivos()
            for accion in ("aplicar", "revertir"):
                with self.assertRaises(ValueError):
                    MANDO(self.juego, accion)
                self.assertEqual(self.archivos(), anterior)
            ruta.unlink()


if __name__ == "__main__":
    unittest.main()
