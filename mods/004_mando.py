#!/usr/bin/env python3
"""Mod 004 · XInput support for Simon the Sorcerer 3D on Wine."""

import argparse
from hashlib import sha256
import os
from pathlib import Path
import stat
import subprocess
import tempfile


RAIZ = Path(__file__).resolve().parent
JUEGO = RAIZ.parent / "Simon the Sorcerer 3D"
NOMBRE = "SimonMando.exe"
RECURSO = RAIZ / "recursos" / "mando" / NOMBRE
PREFIJO = Path(os.getenv("XDG_DATA_HOME") or Path.home() / ".local/share") / "simon3d-gog/wine"
WINEBUS = r"HKLM\System\CurrentControlSet\Services\winebus"
MARCA = b"Simon 3D mod 004: DisableHidraw ausente antes de instalar.\n"
SHA_MANDO = "7b5a415d2f1ad5083602d8d7f0b1394d38515b92eaee10d9e8b8332f4161dfff"
# Antes y después del mod, para las cuatro combinaciones de 001 y 002.
LANZADORES = (
    ("45d122bf78bc039088da83a5419014e09c9c106143c2b8ae6f85bc4084167cba",
     "96fbf8de44db13482001936fd69c00bc35a53b809fd1d4d709409789184e356d"),
    ("ebd22cb8e3ce66eb043797c45fed7dcc2fa904976783c6e58aba201144a34250",
     "c2f8503238f8a348b7c2ea488ba2a4e433dd21705617013208d7205d7a2b44a3"),
    ("ab977311434d240258b4467df97a6de64bd21350eb3b3bc007fb57b282e83500",
     "87b6b7924f1ff9edaa87c0f151c30f142e9934e7f106bdad914262c9f7c311ca"),
    ("96aabe55d774dec0bd52779518492fab28c2747b91b75e5ff58869fbd0d6a1c2",
     "ad41982fa272a77f00ce0365eacc1e0a2db73446cb16f4d9a5ee319162fba3d3"),
)
INICIO = b"exec wine explorer /desktop=Simon3D,800x600 "
CON_MANDO = '''# Mod 004 · Mando XInput en el escritorio de Wine.
set --
if [ "${SIMON_MANDO:-1}" != 0 ] && [ -f ./SimonMando.exe ]; then
    set -- SimonMando.exe
fi
'''.encode() + INICIO + b'"$@" '


def actualizar(ruta, previo, nuevo):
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


def configurar_sdl(prefijo, accion):
    """Permite que winebus use la asignación de SDL también para mandos Sony."""
    marca = prefijo / ".simon3d-004-sdl"
    if not (prefijo / "system.reg").is_file():
        print("Wine prefix missing. Apply the mod again after the first launch.")
        return
    if marca.is_symlink() or (marca.exists() and marca.read_bytes() != MARCA):
        raise ValueError(f"Preserved unknown marker {marca}")
    if accion == "estado":
        print("Wine ·", "SDL setting enabled by mod 004" if marca.exists() else "custom settings")
        return
    if accion == "revertir" and not marca.exists():
        return

    def registro(operacion, *argumentos):
        env = dict(os.environ, WINEPREFIX=str(prefijo), WINEDEBUG="-all",
                   WINEDLLOVERRIDES="winemenubuilder.exe,mscoree,mshtml=")
        return subprocess.check_output(
            ["wine", "reg", operacion, WINEBUS, *argumentos], env=env, timeout=40)

    # Consultar la clave completa distingue un valor ausente de un fallo de Wine.
    filas = registro("query").lower().splitlines()
    valor = next((f.split()[1:] for f in filas if f.split()[:1] == [b"disablehidraw"]), None)
    if accion == "aplicar":
        if valor is None:
            if not marca.exists():
                with marca.open("xb") as salida:
                    salida.write(MARCA)
            registro("add", "/v", "DisableHidraw", "/t", "REG_DWORD", "/d", "1", "/f")
            print("Wine · SDL enabled for controllers with or without hidraw")
        elif not marca.exists() or valor != [b"reg_dword", b"0x1"]:
            print("Wine · preserved existing DisableHidraw setting")
    else:
        if valor == [b"reg_dword", b"0x1"]:
            registro("delete", "/v", "DisableHidraw", "/f")
        marca.unlink()


def ejecutar(juego, accion, prefijo=None):
    if not (juego / "Simon3D.exe").is_file():
        raise ValueError(f"Simon3D.exe was not found in {juego}")
    exe = juego / NOMBRE
    encontrados = [p for p in juego.iterdir() if p.name.lower() == NOMBRE.lower()]
    if encontrados and (encontrados != [exe] or exe.is_symlink()
                        or sha256(exe.read_bytes()).hexdigest() != SHA_MANDO):
        raise ValueError(f"Preserved unrecognized file {NOMBRE}")
    sh = juego / "Jugar.sh"
    if sh.is_symlink():
        raise ValueError("Jugar.sh is a symbolic link")
    datos = sh.read_bytes() if sh.exists() else None
    previo = datos
    auto = datos is not None and b"# Mod 007 " in datos
    if auto:
        from lanzador import dinamico, fijo
        datos = fijo(datos)
    huella = sha256(datos).hexdigest() if datos is not None else None
    par = next((p for p in LANZADORES if huella in p), None)
    if datos is not None and not par:
        raise ValueError("Preserved custom launcher")
    activo = par and huella == par[1]
    if accion == "estado":
        print(NOMBRE, "·", "verified" if encontrados else "missing")
        if par:
            print("Jugar.sh ·", "controller enabled" if activo and encontrados else "keyboard")
            if activo != bool(encontrados):
                print("Partial installation detected. Run the install or restore command again.")
        if prefijo:
            configurar_sdl(prefijo, accion)
        return

    aplicar = accion == "aplicar"
    nuevo = None
    if par and activo != aplicar:
        antes, despues = (INICIO, CON_MANDO) if aplicar else (CON_MANDO, INICIO)
        nuevo = datos.replace(antes, despues, 1)
        if sha256(nuevo).hexdigest() != par[int(aplicar)]:
            raise ValueError("Unexpected launcher output")
    if aplicar and not encontrados:
        contenido = RECURSO.read_bytes()
        if sha256(contenido).hexdigest() != SHA_MANDO:
            raise ValueError("Unexpected controller helper version")
        with exe.open("xb") as salida:
            salida.write(contenido)
    if nuevo is not None:
        actualizar(sh, previo, dinamico(nuevo) if auto else nuevo)
    if not aplicar and encontrados:
        if exe.is_symlink() or sha256(exe.read_bytes()).hexdigest() != SHA_MANDO:
            raise ValueError(f"{NOMBRE} changed during the operation")
        exe.unlink()
    if prefijo:
        configurar_sdl(prefijo, accion)
    print("Mod 004 ·", "controller support installed" if aplicar else "removed")
    if aplicar and not par:
        print("Without the launcher, run SimonMando.exe with Wine.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("accion", choices=("estado", "aplicar", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO)
    parser.add_argument("--prefijo", type=Path, help="Dedicated Wine prefix for this game")
    args = parser.parse_args()
    try:
        prefijo = args.prefijo
        if prefijo is None and args.juego.resolve() == JUEGO.resolve():
            prefijo = PREFIJO
        ejecutar(args.juego, args.accion, prefijo.resolve() if prefijo else None)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f"Error · {error}\n")
