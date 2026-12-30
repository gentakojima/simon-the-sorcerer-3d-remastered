#!/usr/bin/env python3
"""Mod 002 · Direct3D 6 over Vulkan for Simon the Sorcerer 3D on Wine."""

import argparse
from hashlib import sha256
from io import BytesIO
import os
from pathlib import Path
import stat
import tempfile
from zipfile import BadZipFile, ZipFile


RAIZ = Path(__file__).resolve().parent
JUEGO = RAIZ.parent / "Simon the Sorcerer 3D"
ARCHIVO = RAIZ / "recursos" / "d7vk-2.5" / "d7vk-v2.5.zip"
SHA_ZIP = "f566ea13179309ddf334e155fa29ae624d937ed88a4874a5dacb7ba61e76eedb"
SHA_DLL = "44ac0da4579d77107deb62a10e9ef8ad53e90c83e21499af4229b6a00a4e4245"

# Los pares admiten instalar y retirar los mods 001 y 004 en cualquier orden.
LANZADORES = (
    ("45d122bf78bc039088da83a5419014e09c9c106143c2b8ae6f85bc4084167cba",
     "ebd22cb8e3ce66eb043797c45fed7dcc2fa904976783c6e58aba201144a34250"),
    ("ab977311434d240258b4467df97a6de64bd21350eb3b3bc007fb57b282e83500",
     "96aabe55d774dec0bd52779518492fab28c2747b91b75e5ff58869fbd0d6a1c2"),
    ("96fbf8de44db13482001936fd69c00bc35a53b809fd1d4d709409789184e356d",
     "c2f8503238f8a348b7c2ea488ba2a4e433dd21705617013208d7205d7a2b44a3"),
    ("87b6b7924f1ff9edaa87c0f151c30f142e9934e7f106bdad914262c9f7c311ca",
     "ad41982fa272a77f00ce0365eacc1e0a2db73446cb16f4d9a5ee319162fba3d3"),
)
MARCA = b"# El escritorio virtual"
BLOQUE = '''# Mod 002 · D7VK 2.5 para Direct3D 6.
case "${1:-}" in
    --clasico) export WINEDLLOVERRIDES="ddraw=b;$WINEDLLOVERRIDES" ;;
    ""|--fps)
        export WINEDLLOVERRIDES="ddraw=n,b;$WINEDLLOVERRIDES"
        export DXVK_CONFIG="${DXVK_CONFIG:-d3d9.presentInterval = 0; d3d9.maxFrameRate = 60}"
        export D7VK_LOG_LEVEL="${D7VK_LOG_LEVEL:-error}"
        if [ "${1:-}" = --fps ]; then
            export DXVK_HUD="version,api,devinfo,fps"
        fi
        ;;
    *) echo "Uso: ./Jugar.sh [--fps | --clasico]" >&2; exit 2 ;;
esac

'''.encode("utf-8")


def extraer_dll():
    datos = ARCHIVO.read_bytes()
    if sha256(datos).hexdigest() != SHA_ZIP:
        raise ValueError(f"{ARCHIVO.name} does not match the D7VK release")
    with ZipFile(BytesIO(datos)) as paquete:
        dll = paquete.read("d7vk-v2.5/x32/ddraw.dll")
    if sha256(dll).hexdigest() != SHA_DLL:
        raise ValueError("Unexpected D7VK library")
    return dll


def instalar_dll(ruta):
    # Crear sin sobrescribir una DLL de terceros, ni siquiera si apareció
    # después de comprobar el directorio.
    datos = extraer_dll()
    with ruta.open("xb") as salida:
        try:
            salida.write(datos)
            salida.flush()
        except OSError:
            salida.close()
            ruta.unlink(missing_ok=True)
            raise


def actualizar_lanzador(ruta, previo, nuevo):
    with tempfile.NamedTemporaryFile(dir=ruta.parent, delete=False) as salida:
        temporal = Path(salida.name)
    try:
        temporal.write_bytes(nuevo)
        temporal.chmod(stat.S_IMODE(ruta.stat().st_mode))
        if ruta.is_symlink() or ruta.read_bytes() != previo:
            raise ValueError(f"{ruta.name} changed during the operation")
        os.replace(temporal, ruta)
    finally:
        temporal.unlink(missing_ok=True)


def ejecutar(juego, accion):
    if not (juego / "Simon3D.exe").is_file():
        raise ValueError(f"Simon3D.exe was not found in {juego}")
    # Wine resuelve también nombres con otras combinaciones de mayúsculas.
    candidatas = [p for p in juego.iterdir() if p.name.lower() == "ddraw.dll"]
    dll = juego / "ddraw.dll"
    if candidatas and (candidatas != [dll] or dll.is_symlink()
                       or sha256(dll.read_bytes()).hexdigest() != SHA_DLL):
        raise ValueError("An existing ddraw.dll or symbolic link was left untouched")
    instalada = bool(candidatas)
    lanzador = juego / "Jugar.sh"
    if lanzador.is_symlink():
        raise ValueError("Jugar.sh is a symbolic link")
    datos = lanzador.read_bytes() if lanzador.exists() else None
    previo = datos
    auto = datos is not None and b"# Mod 007 " in datos
    if auto:
        from lanzador import dinamico, fijo
        datos = fijo(datos)
    huella = sha256(datos).hexdigest() if datos is not None else None
    par = next((p for p in LANZADORES if huella in p), None)
    if datos is not None and not par:
        raise ValueError("The custom launcher was left untouched")
    configurado = bool(par and huella == par[1])
    if accion == "estado":
        print("ddraw.dll ·", "D7VK 2.5 verified" if instalada else "missing")
        if par:
            if (juego/".steam-edition.json").is_file():
                from steam_runtime import describe
                current=describe(juego)
                print("steam.sh ·",current["runtime"],"·",current["renderer"])
            else:
                print("Jugar.sh ·", "Vulkan" if configurado else "classic")
            if configurado != instalada:
                print("Partial installation detected. Run the install or restore command again.")
        return

    aplicar = accion == "aplicar"
    nuevo = None
    if par and configurado != aplicar:
        nuevo = (datos.replace(MARCA, BLOQUE + MARCA, 1) if aplicar
                 else datos.replace(BLOQUE, b"", 1))
        if sha256(nuevo).hexdigest() != par[int(aplicar)]:
            raise ValueError("Unexpected launcher output")
    if aplicar and not instalada:
        instalar_dll(dll)
    if nuevo is not None:
        actualizar_lanzador(lanzador, previo, dinamico(nuevo) if auto else nuevo)
    if not aplicar and instalada:
        if dll.is_symlink() or sha256(dll.read_bytes()).hexdigest() != SHA_DLL:
            raise ValueError("ddraw.dll changed during the operation")
        dll.unlink()
    print("Mod 002 ·", "D7VK 2.5 installed" if aplicar else "removed")
    if aplicar and not par:
        print("Without the launcher, run Wine with WINEDLLOVERRIDES='ddraw=n,b'.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO, help="Folder containing Simon3D.exe")
    args = parser.parse_args()
    try:
        ejecutar(args.juego, args.accion)
    except (OSError, ValueError, BadZipFile) as error:
        parser.exit(1, f"Error · {error}\n")
