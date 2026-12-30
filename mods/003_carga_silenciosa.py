#!/usr/bin/env python3
"""Mod 003 · Disable loading music or restore the original MP3."""

import argparse
from hashlib import sha256
from pathlib import Path
import shutil


JUEGO = Path(__file__).resolve().parent.parent / "Simon the Sorcerer 3D"
PISTA = Path("Music") / "loading.mp3"
ORIGINAL = "f904e19f983f3e298ecd7ed98db4a3987dbf5dbdbd2778573ea6b3848c2fa673"


def verificar(ruta):
    if ruta.is_symlink() or sha256(ruta.read_bytes()).hexdigest() != ORIGINAL:
        raise ValueError(f"{ruta} does not match the original GOG track and was left untouched.")


def copiar_original(origen, destino):
    # La creación exclusiva evita sobrescribir una edición o copia preexistente.
    verificar(origen)
    destino.parent.mkdir(parents=True, exist_ok=True)
    with origen.open("rb") as entrada, destino.open("xb") as salida:
        shutil.copyfileobj(entrada, salida)
    verificar(destino)
    shutil.copystat(origen, destino)


def ejecutar(juego, accion):
    pista = juego / PISTA
    copia = juego.parent / "originales" / "003_carga_silenciosa" / PISTA
    if not (juego / "Simon3D.exe").is_file() or not pista.parent.is_dir():
        raise ValueError(f"Unrecognized game directory at {juego}")
    if any(p.is_symlink() for p in (pista.parent, pista, copia, copia.parent, copia.parents[1], copia.parents[2])):
        raise ValueError("Unexpected symbolic link at the destination or backup")
    if pista.exists():
        verificar(pista)
    if copia.exists():
        verificar(copia)
    elif not pista.exists():
        raise ValueError("The original track and its backup are missing")

    if accion == "aplicar" and pista.exists():
        if not copia.exists():
            copiar_original(pista, copia)
        verificar(copia)
        verificar(pista)
        pista.unlink()
    elif accion == "revertir" and not pista.exists():
        copiar_original(copia, pista)
    print("Mod 003 ·", "original music" if pista.exists() else "silent loading enabled")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO, help="Game directory")
    args = parser.parse_args()
    try:
        ejecutar(args.juego.resolve(), args.accion)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error · {error}\n")
