#!/usr/bin/env python3
"""Mod 005 · Start in the temple and skip the opening cutscenes."""

import argparse
from hashlib import sha256
import os
from pathlib import Path
import shutil
import stat
import tempfile


JUEGO = Path(__file__).resolve().parent.parent / "Simon the Sorcerer 3D"
MENU = Path("Data/Openingflyby/Openingflyby.sim")
TEMPLO = Path("Data/Z1Temple/Z1Temple.sim")
HUELLAS = {
    MENU: ("018c4c5627910ce74cff4df5f3806576e6ab452a95fea53fea0fe09cd378eecd",
           "664bcff93d6092c59a45bd6475499e31537fe2d4d831af49d0f81b4d7c603444",
           "7437fb9fcb699476ca540511719bb84b41221da0c5c61d9af6c674b05f3a572c"),
    TEMPLO: ("37367f8c7cacc1a7e17a39bf98d90e3253a9f76403a4d67024fdd4dfaba1382c",
             "8bc85b9809dd602b160164f22cf09bc7c18d06187789829892e3cc3daff87151"),
}

SPANISH = {
    MENU: ("a01aca0ac13c1bcf62289405dfd9d2ebad1165b2a238b92df58c76b6c2529e98",
           "677c58863e97a5797afd8aef0c08f2402a50daa1fb895507f59da6f67bf7c618",
           "7e20df91cc174901e8b8d9809b3b81a5ebe2eb848c37e5973523bd88bdde396a"),
    TEMPLO: ("b52956b3dfc62d5ab83279a3473709a29ce7a79f6189a0f83b69f084aa109b36",
             "3226c1565eb0d7a58f72ea610899540bd9a1f81a7efa384a3d64c44474efd598"),
}


# Posición, cámara y luces del momento en que termina Z1R1CutScene.
# Conservamos el final del procedimiento, que habilita los controles,
# descarga la animación y prepara la aparición del hada junto a la palanca.
ENTRADA = """OnScreenDisplayOff
Procedure Z1Flames
Procedure PointlessBell
FloatFlag 103 = -176.45
FloatFlag 104 = 0
light tomb alloff
light Z1C1LIGHT14 on
light Z1C1LIGHT15 on
light Z1R1LIGHT5 on
light Z1R1LIGHT4 on
light Z1R1LIGHT3 on
AttachTo simon scene
MoveTo simon 104.24 -282.45 -89.86
RotateZ simon -2.924
GravityCheck
SwitchToCamera Z1R1CAM1
ClearKeyBuffer
WaitFrames 2
FadeIn Fast
"""


def sim(texto):
    datos = texto.replace("\n", "\r\n").encode("ascii")
    return bytes(255 - v if v > 32 else v for v in datos)


def modificar(nombre, datos):
    if nombre == MENU:
        # Keep the new-game defaults normally set at the end of OpeningStart.
        # Removing only comments and indentation in this procedure makes room
        # without moving any other entry. "View Intro" still runs OpeningStart.
        inicio = "flag 197 = 0\nStopProcedure Credits"
        fin = "WaitProcedure OpeningStart"
        a = datos.index(sim(inicio))
        b = datos.index(sim(fin),a)
        region = bytes(255-v if v>32 else v for v in datos[a:b]).decode("ascii")
        lines = [line.partition("//")[0].strip() for line in region.splitlines()]
        if lines.count("procedure OpeningStart")!=1:
            raise ValueError("Unexpected new-game branch")
        setup = """InteractionOn
BackSpaceEnable
BackBufferClearDisable
CtrlNodesOn
SetBitFlag 607
FloatFlag 46 = 9600
FloatFlag 47 = 150
Flag 500 = 0
Flag 501 = 300
FrameRateOff
procedure Z1Start"""
        # Z1Start itself sets MaximumFloorAngle and MinimumYForSimon.
        texto = "\n".join(line for line in lines if line).replace("procedure OpeningStart",setup)+"\n"
    else:
        inicio, fin = "simonblinkdisable\nAttach SimonCutScene", "Trigger Z1R1TRIG1 on"
        texto = ENTRADA
    a = datos.index(sim(inicio))
    b = datos.index(sim(fin), a)
    nuevo = sim(texto)
    if a + len(nuevo) > b:
        raise ValueError(f"Insufficient room in {nombre}")
    # Conservar offsets de la tabla y los saltos de línea del espacio sobrante.
    relleno = bytes(32 if ch > 32 else ch for ch in datos[a + len(nuevo):b])
    return datos[:a] + nuevo + relleno + datos[b:]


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


def ejecutar(juego, accion, solo_intro=False):
    if not (juego / "Simon3D.exe").is_file():
        raise ValueError(f"Simon3D.exe was not found in {juego}")
    if solo_intro and accion != "aplicar":
        raise ValueError("The intro-only option requires installation")
    raiz = juego.parent / "originales" / "005_inicio_directo"
    pendientes = []
    for nombre, par in HUELLAS.items():
        archivo, copia = juego / nombre, raiz / nombre
        for ruta in (archivo, copia):
            if any(p.is_symlink() for p in (ruta, *ruta.parents) if p != juego.parent):
                raise ValueError(f"Symbolic link at {ruta}")
        datos = archivo.read_bytes()
        huella = sha256(datos).hexdigest()
        if huella in SPANISH[nombre]:
            par = SPANISH[nombre]
        if huella not in par:
            raise ValueError(f"Preserved unrecognized file {archivo}")
        activo = huella in par[1:]
        if copia.exists():
            if sha256(copia.read_bytes()).hexdigest() != par[0]:
                raise ValueError(f"The backup does not match this edition at {copia}")
        elif activo:
            raise ValueError(f"Backup missing at {copia}")
        if accion == "estado":
            print(nombre.name, "·", "skip enabled" if activo else "original")
            continue
        aplicar = accion == "aplicar" and (nombre == MENU or not solo_intro)
        if huella == par[int(aplicar)]:
            continue
        # Older 005 installs are valid inputs. Rebuild them from their
        # verified original to avoid stacking edits to the same procedure.
        original = copia.read_bytes() if activo else datos
        nuevo = modificar(nombre, original) if aplicar else original
        if sha256(nuevo).hexdigest() != par[int(aplicar)]:
            raise ValueError(f"Unexpected result for {nombre}")
        pendientes.append((archivo, copia, datos, nuevo, par[0]))

    # Validar ambos archivos y respaldar los originales antes del primer cambio.
    for archivo, copia, datos, _, original in pendientes:
        if not copia.exists():
            copia.parent.mkdir(parents=True, exist_ok=True)
            with copia.open("xb") as salida:
                salida.write(datos)
            shutil.copystat(archivo, copia)
        if sha256(copia.read_bytes()).hexdigest() != original:
            raise ValueError(f"Invalid backup at {copia}")
    for archivo, _, datos, nuevo, _ in pendientes:
        guardar(archivo, datos, nuevo)
    if accion != "estado":
        print("Mod 005 ·", "original restored" if accion == "revertir" else
              "watch the temple scene" if solo_intro else "skip opening scenes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO)
    parser.add_argument("--solo-intro", action="store_true", help="Keep the temple scene")
    args = parser.parse_args()
    try:
        ejecutar(args.juego.resolve(), args.accion, args.solo_intro)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error · {error}\n")
