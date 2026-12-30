#!/usr/bin/env python3
"""Mod 006 · Short loading theme at the start of each chapter."""

import argparse
from hashlib import sha256
import os
from pathlib import Path
import stat
import tempfile


RAIZ = Path(__file__).resolve().parent
JUEGO = RAIZ.parent / "Simon the Sorcerer 3D"
RECURSO = RAIZ / "recursos" / "carga-capitulo" / "capitulo.mp3"
SHA_AUDIO = "f174c650768b53e2d6a16f3ad70fb25f9a77e4ec22e0d3cc17ae8e4cba9195b2"
# Cada fila contiene las huellas antes y después, con y sin el mod 001.
HUELLAS = (
    ("ed193746c27946dd908dca7de4813ce299e7e9ea89ad7b030e7eb1b42fc4b67b",
     "5774b2f564bfb314f66822eb6faa7203a2ee44fe8fa1408a05a7dfbae064a204"),
    ("a1bae8da0901dd242097bc759c12caadcc4d667cd84d14fd4baf43e9c21a2c5f",
     "06962a76ce160c3fdc7036511704be01ac4d8d67f4637911e92ec531827ae237"),
    # Steam build 6585067, identical engine and separate resources.
    ("bc5b887f3bdd656e80367451c66b4ee1edccbfab6f43af016bbbdb0a3f7f5503",
     "510704f6ef5e851d1f8d5cb059e8ff88aa1331cbceb494ab87dfff14eeb93f01"),
    ("840f9fac2935845488db6ee891682299fea19bdfd94c4a0802741d7c072e2479",
     "694bae322b89fee2115f1d158b57bd1e33f57117db4c8079d8e8f7ad7472e271"),
)

# En esta edición .text empieza en la posición 0x1000 y su RVA es 0x1000.
# El motor guarda Flag 198 en +0xDA4. El byte +0x74, antes usado para omitir
# la primera carga, pasa a recordar el mayor capítulo alcanzado en la partida.
HEX = bytes.fromhex
CAMBIOS = (
    (0x43FA3,
     HEX("55 55 55 83 ec 0c 8b cc 55 55 55 e8 0d 85 fc ff 8b 0d c8 c0 67 00 "
         "55 55 55 68 d4 02 00 00 6a 04 e8 68 26 03 00"),
     HEX("eb 23 "                       # LoadProgress salta solo el efecto 724.
         "8a 85 a4 0d 00 00 84 c0 74 05 "  # Capítulo 0 reinicia la cuenta.
         "38 45 74 73 03 88 45 74 c3 "  # CF=1 solo al superar el anterior.
         "8a 85 a4 0d 00 00 88 45 74 "  # Al leer una partida se omite su capítulo.
         "8d 85 b8 1b 00 00 c3")),     # Recuperar el LEA original del lector.
    (0x43FF5, b"\x90" * 8,
     HEX("8b 0d c8 c0 67 00 eb a8")),   # Motor de sonido y comprobación anterior.
    (0x44A38,
     HEX("8a 45 74 84 c0 74 16 8b 0d c8 c0 67 00 6a 00 6a 00 68 94 f3 5c 00 "
         "e8 3d 22 03 00 eb 04 c6 45 74 01"),
     HEX("e8 b8 f5 ff ff 73 10 "         # NewZoneStart comprueba el capítulo.
         "6a 00 6a 00 68 41 72 44 00 "  # Sin bucle, con el volumen de música.
         "e8 43 22 03 00 eb 05 "         # PlayMusic.
         "e8 5c 23 03 00") + b"\x90" * 5),  # O StopMusic antes de NewZoneEnd.
    (0x47241, b"\x90" * 15, b"music\\capitulo\0"),
    # Load Game ejecuta el guion de la zona antes de restaurar las variables.
    # Silenciar ese intervalo con 0xff. Se conservan el cero en +0x26AC,
    # la condición sobre +0xBC y el argumento en la pila.
    (0x52A7E,
     HEX("c7 85 ac 26 00 00 00 00 00 00 8a 85 bc 00 00 00 56 84 c0"),
     HEX("83 a5 ac 26 00 00 00 c6 45 74 ff 80 bd bc 00 00 00 00 56")),
    (0x52BD5, HEX("8d 85 b8 1b 00 00"), HEX("e8 de 13 ff ff 90")),
)


def transformar(datos, aplicar):
    salida = bytearray(datos)
    for pos, original, mod in CAMBIOS:
        previo, nuevo = (original, mod) if aplicar else (mod, original)
        if len(previo) != len(nuevo) or salida[pos:pos + len(previo)] != previo:
            raise ValueError(f"Unexpected data at 0x{pos:X}")
        salida[pos:pos + len(previo)] = nuevo
    return bytes(salida)


def guardar(ruta, previo, nuevo):
    with tempfile.NamedTemporaryFile(dir=ruta.parent, delete=False) as salida:
        temporal = Path(salida.name)
    try:
        temporal.write_bytes(nuevo)
        temporal.chmod(stat.S_IMODE(ruta.stat().st_mode))
        if ruta.is_symlink() or ruta.read_bytes() != previo:
            raise ValueError(f"{ruta} changed during the operation")
        os.replace(temporal, ruta)
    finally:
        temporal.unlink(missing_ok=True)


def ejecutar(juego, accion):
    exe = juego / "Simon3D.exe"
    pista = juego / "Music" / RECURSO.name
    if exe.is_symlink() or pista.parent.is_symlink() or not pista.parent.is_dir():
        raise ValueError("Game folder must contain Simon3D.exe and Music")
    datos = exe.read_bytes()
    huella = sha256(datos).hexdigest()
    par = next((p for p in HUELLAS if huella in p), None)
    if not par:
        raise ValueError(f"Preserved unknown executable with hash {huella}")
    activo = huella == par[1]
    archivos = [p for p in pista.parent.iterdir() if p.name.lower() == pista.name]
    if archivos and (archivos != [pista] or pista.is_symlink()
                     or sha256(pista.read_bytes()).hexdigest() != SHA_AUDIO):
        raise ValueError("Preserved unrecognized capitulo.mp3")
    if accion == "estado":
        print("Simon3D.exe ·", "mod 006 enabled" if activo else "mod 006 disabled")
        print("Music/capitulo.mp3 ·", "verified" if archivos else "missing")
        if activo != bool(archivos):
            print("Partial installation detected. Run the install or restore command again.")
        return

    aplicar = accion == "aplicar"
    if activo != aplicar:
        nuevo = transformar(datos, aplicar)
        if sha256(nuevo).hexdigest() != par[int(aplicar)]:
            raise ValueError("Unexpected output executable")
    if aplicar and not archivos:
        audio = RECURSO.read_bytes()
        if sha256(audio).hexdigest() != SHA_AUDIO:
            raise ValueError("Unexpected chapter theme in resources")
        with pista.open("xb") as salida:
            salida.write(audio)
    if activo != aplicar:
        guardar(exe, datos, nuevo)
    if not aplicar and archivos:
        if pista.is_symlink() or sha256(pista.read_bytes()).hexdigest() != SHA_AUDIO:
            raise ValueError("The track changed during the operation")
        pista.unlink()
    print("Mod 006 ·", "chapter theme enabled" if aplicar else "removed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO)
    args = parser.parse_args()
    try:
        ejecutar(args.juego, args.accion)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error · {error}\n")
