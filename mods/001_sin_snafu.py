#!/usr/bin/env python3
"""Mod 001 · Direct launch for Simon the Sorcerer 3D (GOG 21971)."""

import argparse
import hashlib
import os
from pathlib import Path
import stat
import tempfile


JUEGO = Path(__file__).resolve().parent.parent / "Simon the Sorcerer 3D"
EXE = "Simon3D.exe"
# SHA-256 de cada archivo antes y después del mod, en ese orden.
HUELLAS = {
    EXE: (
        "ed193746c27946dd908dca7de4813ce299e7e9ea89ad7b030e7eb1b42fc4b67b",
        "a1bae8da0901dd242097bc759c12caadcc4d667cd84d14fd4baf43e9c21a2c5f",
    ),
    "Jugar.sh": (
        "45d122bf78bc039088da83a5419014e09c9c106143c2b8ae6f85bc4084167cba",
        "ab977311434d240258b4467df97a6de64bd21350eb3b3bc007fb57b282e83500",
    ),
    "Jugar.bat": (
        "11fd6078cc2abe1d5d4b0eee9652b410ca7d6fdf33b40d7c16238dbd57347109",
        "324d5bcb9d3b95a30605badad6856038686b57276eac1901b42b64b01b318c96",
    ),
}

# Con el mod 006 se mantienen los mismos cuatro bytes de diferencia.
EXE_CAPITULOS = (
    "5774b2f564bfb314f66822eb6faa7203a2ee44fe8fa1408a05a7dfbae064a204",
    "06962a76ce160c3fdc7036511704be01ac4d8d67f4637911e92ec531827ae237",
)

# Steam has a different resource section and the same three instructions.
STEAM = (
    ("bc5b887f3bdd656e80367451c66b4ee1edccbfab6f43af016bbbdb0a3f7f5503",
     "840f9fac2935845488db6ee891682299fea19bdfd94c4a0802741d7c072e2479"),
    ("510704f6ef5e851d1f8d5cb059e8ff88aa1331cbceb494ab87dfff14eeb93f01",
     "694bae322b89fee2115f1d158b57bd1e33f57117db4c8079d8e8f7ad7472e271"),
)

# Las dos variantes de Jugar.sh con el mod 002, con y sin -snafu.
LANZADOR_VULKAN = (
    "ebd22cb8e3ce66eb043797c45fed7dcc2fa904976783c6e58aba201144a34250",
    "96aabe55d774dec0bd52779518492fab28c2747b91b75e5ff58869fbd0d6a1c2",
)

# Variantes compatibles con el mod 004, sin y con el mod 002.
LANZADORES_MANDO = (
    ("96fbf8de44db13482001936fd69c00bc35a53b809fd1d4d709409789184e356d",
     "87b6b7924f1ff9edaa87c0f151c30f142e9934e7f106bdad914262c9f7c311ca"),
    ("c2f8503238f8a348b7c2ea488ba2a4e433dd21705617013208d7205d7a2b44a3",
     "ad41982fa272a77f00ce0365eacc1e0a2db73446cb16f4d9a5ee319162fba3d3"),
)

# Posiciones en el archivo. Cada salto de longitud cero continúa en la
# instrucción siguiente. Se comprueba la instrucción completa en ambos sentidos.
CAMBIOS = (
    # Aceptar el arranque tanto si se encontró -snafu como si no.
    (0x064F55, "74 07", "74 00"),
    # Construir el analizador aunque la línea de argumentos esté vacía.
    (0x10AE75, "0F 84 98 00 00 00", "0F 84 00 00 00 00"),
    # Inicializar su lista vacía para que el juego cargue los datos de inicio.
    (0x10CCEB, "0F 84 0F 01 00 00", "0F 84 00 00 00 00"),
)


def transformar(nombre, datos, aplicar):
    if nombre != EXE:
        antes, despues = b"Simon3D.exe -snafu", b"Simon3D.exe"
        if not aplicar:
            antes, despues = despues, antes
        return datos.replace(antes, despues, 1)

    resultado = bytearray(datos)
    for pos, original, modificado in CAMBIOS:
        antes, despues = bytes.fromhex(original), bytes.fromhex(modificado)
        if not aplicar:
            antes, despues = despues, antes
        if resultado[pos:pos + len(antes)] != antes:
            raise ValueError(f"Unexpected instruction in {nombre} at 0x{pos:X}")
        resultado[pos:pos + len(antes)] = despues
    return bytes(resultado)


def guardar(ruta, previo, nuevo):
    # Reemplazo atómico en la misma carpeta, conservando el permiso de ejecución.
    with tempfile.NamedTemporaryFile(dir=ruta.parent, delete=False) as archivo:
        temporal = Path(archivo.name)
    try:
        temporal.write_bytes(nuevo)
        temporal.chmod(stat.S_IMODE(ruta.stat().st_mode))
        if ruta.is_symlink() or ruta.read_bytes() != previo:
            raise ValueError(f"{ruta} changed during the operation")
        os.replace(temporal, ruta)
    finally:
        temporal.unlink(missing_ok=True)


def ejecutar(juego, accion):
    aplicar = accion == "aplicar"
    pendientes = []
    for nombre, huellas in HUELLAS.items():
        ruta = juego / nombre
        if ruta.is_symlink():
            raise ValueError(f"{ruta} is a symbolic link")
        if nombre != EXE and not ruta.exists():
            continue  # Una instalación limpia de GOG carece de estos lanzadores.
        datos = ruta.read_bytes()
        previo = datos
        auto = nombre == "Jugar.sh" and b"# Mod 007 " in datos
        if auto:
            from lanzador import dinamico, fijo
            datos = fijo(datos)
        huella = hashlib.sha256(datos).hexdigest()
        if nombre == EXE:
            huellas = next((p for p in (EXE_CAPITULOS, *STEAM) if huella in p), huellas)
        if nombre == "Jugar.sh":
            for par in (LANZADOR_VULKAN, *LANZADORES_MANDO):
                if huella in par:
                    huellas = par
                    break
        if huella not in huellas:
            if nombre == EXE:
                raise ValueError(f"{nombre} is incompatible with mod 001 (SHA-256 {huella})")
            print(f"{nombre} is customized and was left untouched.")
            continue
        activo = huella == huellas[1]
        if accion == "estado" or activo == aplicar:
            print(nombre, "· mod 001 enabled" if activo else "· original")
            continue
        nuevo = transformar(nombre, datos, aplicar)
        if hashlib.sha256(nuevo).hexdigest() != huellas[int(aplicar)]:
            raise ValueError(f"Unexpected output for {nombre}")
        pendientes.append((ruta, previo, dinamico(nuevo) if auto else nuevo))

    # Mantener los lanzadores utilizables incluso si se interrumpe el proceso.
    # Al aplicar va primero el EXE. Al revertir, primero los lanzadores.
    if not aplicar:
        pendientes.reverse()
    for ruta, datos, nuevo in pendientes:
        guardar(ruta, datos, nuevo)
        print(ruta.name, "· mod 001 applied" if aplicar else "· original restored")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO, help="Folder containing Simon3D.exe")
    args = parser.parse_args()
    try:
        ejecutar(args.juego, args.accion)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error · {error}\n")
