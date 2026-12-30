#!/usr/bin/env python3
"""Mod 007 · Match the Wine desktop to the game resolution."""

import argparse
from hashlib import sha256
from pathlib import Path
import runpy

from lanzador import BLOQUE, dinamico, fijo


RAIZ = Path(__file__).resolve().parent
JUEGO = RAIZ.parent / "Simon the Sorcerer 3D"
# Las variantes con/sin 001, 002 y 004 ya están registradas en 004.
MANDO = runpy.run_path(str(RAIZ / "004_mando.py"))
HUELLAS = {h for par in MANDO["LANZADORES"] for h in par}


def ejecutar(juego, accion):
    ruta = juego / "Jugar.sh"
    if not (juego / "Simon3D.exe").is_file() or ruta.is_symlink() or not ruta.is_file():
        raise ValueError(f"Launcher missing or invalid at {juego}")
    datos = ruta.read_bytes()
    activo = BLOQUE in datos
    base = fijo(datos) if activo else datos
    if sha256(base).hexdigest() not in HUELLAS:
        raise ValueError("Preserved custom launcher")
    if accion != "estado":
        nuevo = dinamico(base) if accion == "aplicar" else base
        if nuevo != datos:
            MANDO["actualizar"](ruta, datos, nuevo)
        activo = accion == "aplicar"
    print("Jugar.sh ·", "resolution from settings.txt" if activo else "fixed 800 × 600")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO)
    args = parser.parse_args()
    try:
        ejecutar(args.juego, args.accion)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error · {error}\n")
