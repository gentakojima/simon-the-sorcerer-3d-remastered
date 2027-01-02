"""Build a separate executable for the selected Simon 3D options."""
from pathlib import Path
import argparse
import contextlib
import hashlib
import json
import os
import runpy
import sys
import struct
import re
import subprocess
import tempfile
from collections import Counter

import acre_floor
import camera_models
import fairy_art
import model_images
import nature
import prologue
import temple_timing
import throne

from acre_gap import ACRE_GAP, ACRE_IMAGES, ACRE_LETTERING, banner_lettering, standings
from localization import LANGUAGES, chamber_wall, translator
from summit import BELL_COPIES, BELL_PRIEST, MALLET, SUMMIT, flyby_steps, summit_mapping
from trader import (SHOPKEEPER, SHOPKEEPER_COPIES, TOMB_TRADER, TRADER_BANDS,
                    TRADER_LETTERING, shop_lettering, trader_pixels)

MODS = Path(__file__).resolve().parent
WINDOWS = os.name == "nt"
RECURSOS = MODS / "recursos/plus"
JUEGO = MODS.parent / "Simon the Sorcerer 3D"
CHAPTER = runpy.run_path(str(MODS / "006_carga_capitulo.py"))
HUELLAS = CHAPTER["HUELLAS"]


def escribir(destino, datos):
    if destino.is_symlink():
        raise ValueError(f"Unexpected symlink at {destino}")
    if destino.exists() and destino.read_bytes() == datos:
        return
    with tempfile.NamedTemporaryFile(dir=destino.parent, delete=False) as f:
        tmp = Path(f.name)
        f.write(datos)
    try:
        os.replace(tmp, destino)
    finally:
        tmp.unlink(missing_ok=True)


def guardados(juego):
    carpeta = juego / "Data"
    lista = carpeta / "SaveGames.txt"
    if not lista.is_file():
        return []
    validos = []
    for linea in lista.read_bytes().splitlines():
        numero, punto, nombre = linea.partition(b".")
        if not punto or not numero.isdigit() or not 1 <= int(numero) <= 42:
            continue
        if nombre.strip().lower() in (b"", b"empty slot"):
            continue
        par = [carpeta / f"SimonSaveGame{int(numero)}.{ext}" for ext in ("sim", "esd")]
        if all(p.is_file() and p.stat().st_size for p in par):
            validos.append(int(numero))
    return validos


DATA_HASHES = {
    "146bd80aa2ae32772c792fd67b749807463164ad81da05e35a2203a8b44dcb63": "en",
    "2d26d6d21c8cd8a9bc4e9095fdca7b64416d4130bd4a46dc3fb2c2940e65ecc3": "en",
    "71df29dc5fd2c042db41096fc31c5f22d01a2957d45b8ea0c01cbfc632295fa5": "es",
}


def language(game):
    data = game / "Data" / "Data.sim"
    edition = game / ".steam-edition.json"
    if edition.is_file() and not edition.is_symlink():
        meta = json.loads(edition.read_text())
        if meta["language"] not in LANGUAGES or not data.is_file() or meta["data"] != hashlib.sha256(data.read_bytes()).hexdigest():
            raise ValueError("The installed language files have changed")
        return meta["language"]
    return DATA_HASHES.get(hashlib.sha256(data.read_bytes()).hexdigest(), "en") if data.is_file() else "en"


def arranque(datos, verified=None):
    if hashlib.sha256(datos).hexdigest() not in (*DATA_HASHES,verified):
        raise ValueError("Unrecognized Data.sim. Original preserved.")
    sim = runpy.run_path(str(MODS / "005_inicio_directo.py"))["sim"]
    previo = sim("onkey press Any Menusetup")
    if datos.count(previo)!=1 or datos.count(sim("Procedure FLYBY"))!=1:
        raise ValueError("Unexpected startup script")
    datos = datos.replace(previo, b" " * len(previo), 1)
    inicio = sim("Procedure FLYBY")
    pos = datos.index(inicio)
    nuevo = sim("""Procedure FLYBY
WaitFrames 6
headcamera enable
SaveDisable
SetBitFlag 199
DisplaySavedGames
WaitFrames 1
Procedure MenuSetup
SaveEnable""")
    salida = bytearray(datos[:pos] + nuevo + datos[pos + len(inicio):])
    # La última entrada de la tabla es el límite del último guion.
    count=struct.unpack_from("<I",datos)[0]
    for i in range(count):
        campo = 4 + 54*i
        offset = struct.unpack_from("<I", datos, campo)[0]
        if i==count-1 and not datos[campo+4]:
            offset=len(datos)
        if offset > pos:
            struct.pack_into("<I", salida, campo, offset + len(nuevo) - len(inicio))
    return salida


def monitor():
    if WINDOWS:
        import ctypes
        screen = ctypes.windll.user32
        screen.SetProcessDPIAware()
        return f"{screen.GetSystemMetrics(0)}x{screen.GetSystemMetrics(1)}"
    try:
        datos = subprocess.check_output(["xrandr", "--current"], text=True, timeout=3,
                                        stderr=subprocess.DEVNULL)
        medidas = re.findall(r" connected (primary )?(\d+x\d+)[+-]", datos)
        return next((size for primary,size in medidas if primary),
                    medidas[0][1] if medidas else None)
    except (OSError, subprocess.SubprocessError):
        return None


def validar(medida):
    if re.fullmatch(r"[1-9]\d{2,3}x[1-9]\d{2,3}", medida):
        x, y = map(int, medida.split("x"))
        # Include 16:10 panels within the existing largest surface budget.
        if (640 <= x <= 5120 and 480 <= y <= 2400 and x*y <= 5120*2160
                and 1.32 <= x/y <= 2.45):
            return medida
    raise ValueError(f"Unsupported resolution · {medida}. Try 1280x720 or 1920x1080.")


def acelerar(exe):
    # Subrutinas exclusivas MenuStart y MenuEnd. Remitir cada incremento a
    # constantes ya existentes (1/4 y 1/16), sin alterar constantes globales.
    pasos = (0x5ba0c, 0x5ba1e, 0x5ba30, 0x5ba42, 0x5ba54)
    fundido = (0x5bad2, 0x5bb1f, 0x5bb6c, 0x5bbb9, 0x5bc06)
    bajada = (0x5b960, 0x5b979, 0x5b98b, 0x5b99d, 0x5b9af)
    for pos in pasos + fundido + bajada:
        valor = 0x5bad38 if pos in bajada or pos == pasos[0] else 0x5bb378
        struct.pack_into("<I", exe, pos + 2, valor)
    exe[0x5bc38] = 4


def dialogue(exe, captions, choices, credits=False):
    """Keep the original unwrapped string with each game text object.

    Only extend the allocations for Message, MessageNoWait and SetOption.
    The game continues to own their lifetimes, timing and selection logic.
    """
    sites = []
    if captions:
        sites.extend(((0x4295e, 0x429c1), (0x42b6d, 0x42bb8), (0x70859, 0x708d0)))
        exe[0x69586:0x69588] = b"\xeb\x16"  # skip the 640-pixel text blit
    if choices:
        sites.append((0x4f3ba, 0x4f3fc))
        exe[0x69672:0x69674] = b"\xeb\x0e"  # skip only the old response list
    if credits:
        sites.append((0x4e7a7,0x4e800))
        exe[0x69627:0x69629] = b"\xeb\x41"  # adapter draws this Credit
    if not sites:
        return
    # Two short wrappers in the unused end of .text. Offsets equal RVAs
    # in this section of the verified game executable.
    def branch(pos, target, opcode):
        exe[pos:pos+5] = bytes([opcode]) + struct.pack("<i", target - pos - 5)

    alloc, init = 0x1b9e00, 0x1b9e10
    if any(exe[alloc:init+40]):
        raise ValueError("Unexpected code in the game executable")
    struct.pack_into("<I", exe, 0x228, init+40-0x1000)
    # Add 512 bytes to the requested 0x64 bytes before calling operator new.
    exe[alloc:alloc+8] = bytes.fromhex("81 44 24 04 00 02 00 00")
    branch(alloc+8, 0x10efee, 0xe9)
    code = bytes.fromhex(
        "60 8b 74 24 24 8d 79 64 b9 ff 01 00 00 "  # save regs, src=arg1, dst=this+0x64
        "ac aa 84 c0 74 02 e2 f8 c6 07 00 61 "    # copy through NUL, at most 511 bytes
        "c6 44 24 2c 00")                         # suppress the old 3D backing rectangle
    exe[init:init+len(code)] = code
    branch(init+len(code), 0x32370, 0xe9)
    for allocation, constructor in sites:
        for pos, original, wrapper in ((allocation, 0x10efee, alloc), (constructor, 0x32370, init)):
            if exe[pos] != 0xe8 or struct.unpack_from("<i", exe, pos+1)[0] != original-pos-5:
                raise ValueError("Unexpected dialogue call in the game executable")
            branch(pos, wrapper, 0xe8)


def menu_art(exe):
    """Keep the original scripted menu. Its fifth command still means Exit."""
    # The five original sprites remain transparent. Keep their fade timers
    # and disposal intact, including the idle and Escape paths.
    exe[0x5c311:0x5c316] = b"\xe9" + struct.pack("<i", 0x5c40a-0x5c316)
    struct.pack_into("<H", exe, 0x2bd1e, 6)
    struct.pack_into("<I", exe, 0x2bdf0, 6)
    # Only confirmation on Settings sends a request to the adapter (7).
    # MenuEnd from the script can close the menu but never open the book.
    for site, pos, stub in (
        (0x2bf02, 0x1b9e50, "66 83 b9 a2 0d 00 00 05 7c 15 75 0a "
                           "66 c7 81 a2 0d 00 00 07 00 c3"),
        (0x398ca, 0x1b9e80, "66 83 b9 a2 0d 00 00 06 75 09"),
    ):
        code = bytes.fromhex(stub + " 66 c7 81 a2 0d 00 00 05 00 e9")
        end = pos+len(code)+4
        if any(exe[pos:end]) or exe[site:site+5] != b"\xe8"+struct.pack("<i",0x5b950-site-5):
            raise ValueError("Unexpected main menu code")
        exe[pos:end] = code+struct.pack("<i",0x5b950-end)
        exe[site+1:site+5] = struct.pack("<i",pos-site-5)
        struct.pack_into("<I", exe, 0x228, max(end-0x1000, struct.unpack_from("<I", exe, 0x228)[0]))


def book_controls(exe, mouse):
    # TurnPage can change between the two native pages as before. On the
    # third tab, preserve Flag 106=3 as a request to draw the settings book.
    pos = 0x1b9ea0
    code = bytes.fromhex("66 83 bd ec 0c 00 00 03 75 03 c2 0c 00 e9")
    end = pos+len(code)+4
    if any(exe[pos:end]) or exe[0x26a20:0x26a25] != b"\xe8"+struct.pack("<i",0x37690-0x26a25):
        raise ValueError("Unexpected book code")
    exe[pos:end] = code+struct.pack("<i",0x37690-end)
    exe[0x26a21:0x26a25] = struct.pack("<i",pos-0x26a25)
    struct.pack_into("<I", exe, 0x228, max(end-0x1000, struct.unpack_from("<I",exe,0x228)[0]))
    if mouse:
        # The adapter dispatches native book clicks after testing its tabs.
        # Avoid a second click and a second cursor underneath the new one.
        exe[0x6f17f] = 0xeb
        exe[0x6f3fa:0x6f400] = b"\xe9"+struct.pack("<i",0x6f58c-0x6f3ff)+b"\x90"


def skip_audio(exe):
    """Stop one-shot voice and effect samples from starting during a skip.

    Reserve one zero-initialized byte just beyond the verified .data section.
    Music and chapter audio have their own load site and stay independent.
    """
    if struct.unpack_from("<I", exe, 0x278)[0] != 0xc7460:
        raise ValueError("Unexpected data layout")
    struct.pack_into("<I", exe, 0x278, 0xc7461)
    pos = 0x1b9ec0
    code = bytes.fromhex("80 3d 60 04 69 00 00 75 05 e9")
    code += struct.pack("<i", 0x762b0 - pos - 14) + bytes.fromhex("31 c0 c2 04 00")
    end = pos+len(code)
    if any(exe[pos:end]):
        raise ValueError("Unexpected audio layout")
    exe[pos:end] = code
    struct.pack_into("<I", exe, 0x228, max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))
    for site in (0x767ab, 0x76ee0):
        if exe[site:site+5] != b"\xe8"+struct.pack("<i",0x762b0-site-5):
            raise ValueError("Unexpected audio call")
        struct.pack_into("<i",exe,site+1,pos-site-5)


def observe_dialogue(exe):
    """Call the adapter once per Message / MessageNoWait as the script runs.

    The text and actor name are still intact on the original stack here.
    We also pass the task pointer for a non-blocking MessageNoWait line.
    This site never runs for unchosen SetOption entries or book labels.
    """
    size = struct.unpack_from("<I",exe,0x278)[0]
    if size not in (0xc7460,0xc7461):
        raise ValueError("Unexpected dialogue data layout")
    struct.pack_into("<I",exe,0x278,0xc746c)
    site,pos=0x4272b,0x1b9ee0
    original=bytes.fromhex("8b 85 48 06 00 00")
    invoke=bytes.fromhex(
        "60 "                        # pushad (the return address occupies 4 bytes)
        "8d 84 24 48 01 00 00 "      # text  [esp+124h]
        "8d 94 24 a8 00 00 00 "      # actor [esp+84h]
        "ff b4 24 5c 03 00 00 "      # task  [esp+338h]
        "52 50 ff 15 64 04 69 00 61")
    code=bytes.fromhex("83 3d 64 04 69 00 00 74")+bytes([len(invoke)])+invoke+original+b"\xc3"
    end=pos+len(code)
    if exe[site:site+6]!=original or end>0x1b9f30 or any(exe[pos:end]):
        raise ValueError("Unexpected message dispatch")
    exe[pos:end]=code
    exe[site:site+6]=b"\xe8"+struct.pack("<i",pos-site-5)+b"\x90"
    struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


    # InteractionOff is issued by the script that starts a cutscene.
    # Remember that task only. Do not fast-forward background event loops.
    site,pos=0x3960e,0x1b9f10
    code=bytes.fromhex("8b 84 24 70 02 00 00 a3 68 04 69 00 e9")
    end=pos+len(code)+4
    if exe[site:site+5]!=b"\xe8"+struct.pack("<i",0x4c3c0-site-5) or any(exe[pos:end]):
        raise ValueError("Unexpected InteractionOff code")
    exe[pos:end]=code+struct.pack("<i",0x4c3c0-end)
    struct.pack_into("<i",exe,site+1,pos-site-5)
    struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


def localize_book(exe, lang):
    """Translate display strings without changing the empty-slot sentinel."""
    if lang == "en":
        return
    tr = translator(lang)
    encoding = {"pl": "cp1250", "ru": "cp1251"}.get(lang,"cp1252")
    labels = {
        0x5cf208:tr("Saved games").upper(), 0x5cf1fc:tr("Save Game"),
        0x5cf1f0:tr("Load Game"), 0x5cf1e8:tr("Quit"), 0x5cf238:tr("Empty slot"),
        0x5cf244:tr("Save Game").upper(), 0x5cf250:tr("Load Game").upper(),
        0x5cf2a8:tr("Are you sure?"), 0x5cf2a4:tr("Yes"), 0x5cf2b8:tr("Quit").upper(),
        0x5ceedc:tr("No")
    }
    pos=0x1b9f30
    for original, label in labels.items():
        data=label.encode(encoding)+b"\0"
        end=pos+len(data)
        if end>0x1b9fc0 or any(exe[pos:end]):
            raise ValueError("Unexpected book label layout")
        exe[pos:end]=data
        # The game compares saved names against "Empty slot" with push.
        # Only the mov edi instructions copy the displayed placeholder.
        op=0xbf if original==0x5cf238 else 0x68
        ref=struct.pack("<BI",op,original)
        site=0x1c000
        while (site:=exe.find(ref,site,0x27800))>=0:
            struct.pack_into("<I",exe,site+1,0x400000+pos)
            site+=5
        pos=end
    struct.pack_into("<I",exe,0x228,max(pos-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


def movement_input(exe, analog=False):
    """Offer the adapter the movement keys in the game's local input buffer.

    Only the normal movement branch reaches this site, after the look,
    dialogue and menu paths. The BSS callback starts at zero and the
    stock instruction still runs when the adapter is absent or disabled.
    """
    site,pos=0x2c7b1,0x1b9fc0
    original=bytes.fromhex("8b 85 2c 07 00 00")
    if analog:
        # BL holds the native walk request, sampled before the direction
        # keys. Pass the saved byte so POPAD applies it for this step only.
        invoke=bytes.fromhex(
            "8d 54 24 10 52 55 "     # &saved EBX, this
            "8d 92 a4 00 00 00 52 "  # keyboard at saved EBX + 0xa4
            "ff d0")                 # stdcall(keys, this, walk)
        code=bytes.fromhex("60 a1 6c 04 69 00 85 c0 74")+bytes([len(invoke)])+invoke+b"\x61"
    else:
        invoke=bytes.fromhex(
            "60 8d 84 24 b4 00 00 00 "   # keyboard state at original ESP+0x90
            "55 50 ff 15 6c 04 69 00 61") # stdcall(keys, this)
        code=bytes.fromhex("83 3d 6c 04 69 00 00 74")+bytes([len(invoke)])+invoke
    code+=original+b"\xc3"
    end=pos+len(code)
    if (struct.unpack_from("<I",exe,0x278)[0] not in (0xc7460,0xc7461,0xc746c)
            or exe[site:site+6]!=original or end>0x1b9fe1 or any(exe[pos:end])):
        raise ValueError("Unexpected movement input layout")
    struct.pack_into("<I",exe,0x278,0xc7470)
    exe[pos:end]=code
    exe[site:site+6]=b"\xe8"+struct.pack("<i",pos-site-5)+b"\x90"
    struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


def chapter_progress(exe):
    """Keep the original LoadProgress script value for the new glass."""
    site,pos=0x43ad8,0x1b9ff0
    # Record the percentage before the renderer updates either buffer.
    # The return address displaces the native stack slot by four bytes.
    code=bytes.fromhex("a3 70 04 69 00 89 44 24 2c 3b c5 c3")
    end=pos+len(code)
    if (struct.unpack_from("<I",exe,0x278)[0] not in (0xc7460,0xc7461,0xc746c,0xc7470)
            or exe[site:site+6]!=bytes.fromhex("89 44 24 28 3b c5") or any(exe[pos:end])):
        raise ValueError("Unexpected chapter loading layout")
    struct.pack_into("<I",exe,0x278,0xc7474)
    exe[pos:end]=code
    exe[site:site+6]=b"\xe8"+struct.pack("<i",pos-site-5)+b"\x90"
    struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


def camera_clipping(exe):
    """Fit the active world camera before NiCamera submits its first view."""
    site, pos, native = 0xa691f, 0x1b9e38, 0xa6ac0
    # Keep both output pointers on the native stack. Optional stdcall
    # callback receives the camera in ECX, then resume the same view call.
    code = bytes.fromhex("60 a1 74 04 69 00 85 c0 74 03 51 ff d0 61 e9")
    end = pos+len(code)+4
    if (struct.unpack_from("<I",exe,0x278)[0] not in (0xc7460,0xc7461,0xc746c,0xc7470,0xc7474)
            or exe[site:site+5] != b"\xe8"+struct.pack("<i",native-site-5)
            or end > 0x1b9e50 or any(exe[pos:end])):
        raise ValueError("Unexpected camera view layout")
    struct.pack_into("<I",exe,0x278,0xc7478)
    exe[pos:end] = code+struct.pack("<i",native-end)
    exe[site:site+5] = b"\xe8"+struct.pack("<i",pos-site-5)
    struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


def travel_input(exe):
    """Keep the original navigation and teleport procedures.

    Two bytes after the camera callback belong to the map only. When the
    adapter has presented its own map, skip both legacy mouse hit tests.
    A click can then request the same action as the Enter key without
    sending keystrokes to the desktop or changing the user's bindings.
    """
    size=struct.unpack_from("<I",exe,0x278)[0]
    if size not in (0xc7460,0xc7461,0xc746c,0xc7470,0xc7474,0xc7478):
        raise ValueError("Unexpected travel input layout")
    # AL = (1 - 1) & enabled while active, (0 - 1) & enabled otherwise.
    # Test the additional action alongside DIK_RETURN, allowing for the
    # return address on the stack. Both helpers set ZF for the native Jcc.
    for pos,sites,expected,stub in (
            (0x1b9eb4,(0x6f1ae,0x6f3dc),"8a 41 14 84 c0",
             "a0 78 04 69 00 fe c8 22 41 14 c3"),
            (0x1b9fe1,(0x2bad9,),"f6 84 24 ac 00 00 00 80",
             "a0 79 04 69 00 0a 84 24 b0 00 00 00 a8 80 c3")):
        original,code=bytes.fromhex(expected),bytes.fromhex(stub)
        end=pos+len(code)
        if any(exe[pos:end]) or any(exe[i:i+len(original)]!=original for i in sites):
            raise ValueError("Unexpected travel input code")
        exe[pos:end]=code
        for i in sites:
            exe[i:i+len(original)]=(b"\xe8"+struct.pack("<i",pos-i-5)).ljust(len(original),b"\x90")
        struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))
    struct.pack_into("<I",exe,0x278,0xc747a)


def native_update(exe, start, native, sites, callback):
    """Keep the original thiscall updater as fallback until the adapter is ready."""
    code = b"\xa1"+struct.pack("<I",callback)+bytes.fromhex("85 c0 74 02 ff e0 e9")
    end = start+len(code)+4
    size = struct.unpack_from("<I",exe,0x278)[0]
    if (size not in (0xc7460,0xc7461,0xc746c,0xc7470,0xc7474,0xc7478,0xc747a,0xc7480)
            or 0x5c9000+size>callback
            or any(exe[start:end]) or end>0x1b9fc0
            or any(exe[i:i+5]!=b"\xe8"+struct.pack("<i",native-i-5) for i in sites)):
        raise ValueError(f"Unexpected update layout at {native:#x}")
    exe[start:end] = code+struct.pack("<i",native-end)
    for i in sites:
        struct.pack_into("<i",exe,i+1,start-i-5)
    struct.pack_into("<I",exe,0x278,callback+4-0x5c9000)
    struct.pack_into("<I",exe,0x228,max(end-0x1000,struct.unpack_from("<I",exe,0x228)[0]))


def camera_glides(exe):
    native_update(exe,0x1b9fa0,0xa240,(0x6928e,0x6df7b),0x69047c)


def detector_throw(exe):
    native_update(exe,0x1b9fb0,0x288c0,(0x68f56,),0x690480)


HUD_TEXTURES = ("groatsbox", "lookatbox", "inhandbox", *(f"num{i}" for i in range(10)))


def variante(original, medida, opciones, cargar):
    digest = hashlib.sha256(original).hexdigest()
    if digest not in sum(HUELLAS, ()):
        raise ValueError("Unsupported version of Simon 3D")
    short = opciones.get("short_loading") and not opciones.get("silencio")
    # 048 uses the verified 006 audio site in the private executable only.
    if short and any(digest == stock for stock, _ in HUELLAS):
        original = CHAPTER["transformar"](original, True)
    exe = bytearray(original)
    if opciones.get("hud_hd"):
        for stem in HUD_TEXTURES:
            path = f"icons//{stem}.rgba\0".encode("ascii")
            if exe.count(path) != 1:
                raise ValueError(f"Unexpected HUD reference for {stem}")
            exe = exe.replace(path, b"HUD-HD/" + path[7:])
    if (short or opciones.get("silencio")) and exe[0x44a3d:0x44a3f] == b"\x73\x10":
        if short or opciones.get("load_silence"):
            if exe[0x47241:0x47250] != b"music\\capitulo\0":
                raise ValueError("Unexpected chapter audio path")
            if short:
                # The title card spans two NewZoneStart calls. Only the
                # bootstrap has both chapter 198 and zone 512 at zero.
                # Leave it quiet and play once for the flyby (zone 14).
                # Keep 006's chapter byte and the adjacent save reader.
                if exe[0x43fa5:0x43fb8] != bytes.fromhex(
                        "8a 85 a4 0d 00 00 84 c0 74 05 38 45 74 73 03 88 45 74 c3"):
                    raise ValueError("Unexpected chapter audio check")
                exe[0x43fab:0x43fb8] = bytes.fromhex(
                    "88 45 74 0a 85 18 10 00 00 c3 90 90 90")  # AL |= zone
                exe[0x44a3d] = 0x74  # JZ StopMusic
            else:
                exe[0x44a3d:0x44a3f] = b"\x90\x90"
            exe[0x47241:0x47250] = (b"music\\s3dshort" if short else b"music\\silence").ljust(15,b"\0")
        else:
            exe[0x44a3d] = 0xeb
    x, y = map(int, medida.split("x"))
    base = 640 if y<600 else 800 if y<768 else 1024
    if opciones.get("esc"):
        # Escape en el mundo omite la pregunta de salida. El adaptador
        # lo traduce a abrir el libro sin modificar los botones del libro.
        exe[0x6b4d4:0x6b4d9] = bytes.fromhex("e9 3b 01 00 00")
    if opciones.get("creditos"):
        # NiText recibe coordenadas virtuales 640 x 480 y las escala según
        # la resolución del libro. Deshacer solo esa escala en los créditos.
        struct.pack_into("<I", exe, 0x69661, round(x*320/base))
        struct.pack_into("<I", exe, 0x6965b, round(y*320/base))
    dialogue(exe, opciones.get("subtitulos") or opciones.get("libro"), opciones.get("choices"),
             opciones.get("credit_authors"))
    if opciones.get("menu_hd"):
        menu_art(exe)
    if opciones.get("book_tabs"):
        book_controls(exe, opciones.get("raton"))
        localize_book(exe, opciones.get("lang","en"))
    if opciones.get("skip"):
        skip_audio(exe)
    if opciones.get("history") or opciones.get("skip"):
        observe_dialogue(exe)
    if (opciones.get("camera_controls") or opciones.get("libro") or opciones.get("journal")
            or opciones.get("sprint") or opciones.get("analog_movement") or opciones.get("wall_slide")
            or opciones.get("fairy_guide")):
        movement_input(exe, opciones.get("analog_movement"))
    if opciones.get("chapter_one") or opciones.get("chapter_cards"):
        chapter_progress(exe)
    if (opciones.get("camera_clip") or opciones.get("camera_peek")
            or opciones.get("free_camera") or opciones.get("mouse_camera")
            or opciones.get("mouse_look") or opciones.get("chakara")
            or opciones.get("eye_light") or opciones.get("intro_edit")) and opciones["adaptador"]:
        camera_clipping(exe)
    if opciones.get("travel_map") and opciones["adaptador"]:
        travel_input(exe)
    if opciones.get("intro_cameras") and opciones["adaptador"]:
        camera_glides(exe)
    if opciones.get("detector_aim") and opciones["adaptador"]:
        detector_throw(exe)
    if opciones.get("rapido"):
        acelerar(exe)
    if opciones.get("raton"):
        # El cursor absoluto del mod ya incluye el desplazamiento del ratón.
        exe[0x6f087:0x6f089] = bytes.fromhex("d9 ee")
        exe[0x6f0aa:0x6f0ad] = bytes.fromhex("d9 ee 90")
        # Reservar el botón derecho para el panel sin cerrar el libro.
        exe[0x6f269] = 0xeb
        # La DLL libera el clic al cerrar el panel, sin activarlo en el libro.
        exe[0x6f149:0x6f150] = b"\x90" * 7
    if opciones["salir"]:
        # Opción 13 del libro una vez confirmado Sí. Cerrar la interfaz (4190a0) antes de PostQuitMessage(0).
        exe[0x27851:0x27866] = bytes.fromhex("8b cd e8 48 18 ff ff 6a 00 ff 15 90 a4 5b 00 90 90 90 90 90 90")
    if cargar:
        exe = exe.replace(b"data\\data.sim", b"data\\plus.sim")
    if medida not in ("640x480", "800x600", "1024x768"):
        # Seleccionar los gráficos del libro sin limitar el tamaño del dispositivo.
        alto = int(medida.split("x")[1])
        modo = 0x653f5 if alto >= 768 else 0x653df if alto >= 600 else 0x653c9
        exe[0x6539a:0x6539f] = b"\xe9" + struct.pack("<i", modo-0x6539f)
    if opciones["adaptador"]:
        exe = exe.replace(b"DDRAW.dll\0", b"s3dfx.dll\0")
    return exe.replace(b"Settings.txt", b"SimonMod.txt").replace(b"settings.txt", b"SimonMod.txt")


def generar(juego, recursos):
    """Actualizar únicamente copias reconocidas de este proyecto."""
    registro = juego / ".remastered-huellas.json"
    if registro.is_symlink():
        raise ValueError(f"Unexpected symlink at {registro}")
    huellas = json.loads(registro.read_text()) if registro.exists() else {}
    if not isinstance(huellas, dict):
        raise ValueError(f"Unrecognized manifest at {registro}")
    for nombre, datos in recursos.items():
        destino = juego / nombre
        if destino.is_symlink() or destino.parent.is_symlink():
            raise ValueError(f"Unexpected symlink at {destino}")
        if destino.exists():
            previo = destino.read_bytes()
            if previo != datos and hashlib.sha256(previo).hexdigest() != huellas.get(nombre):
                raise ValueError(f"Preserved unrecognized file {destino}")
    for nombre, datos in recursos.items():
        escribir(juego / nombre, datos)
        huellas[nombre] = hashlib.sha256(datos).hexdigest()
    escribir(registro, json.dumps(huellas, indent=2, sort_keys=True).encode())


def credit_script(source, lang):
    """Add a timed card after OnKey, keeping all stock credits and input."""
    count = struct.unpack_from("<I", source)[0]
    if not 2 <= count <= 4096 or len(source)<4+count*54:
        raise ValueError("Invalid flyby procedure table")
    offsets = [struct.unpack_from("<I",source,4+i*54)[0] for i in range(count)]
    names = [source[8+i*54:58+i*54].split(b"\0",1)[0].lower() for i in range(count)]
    # The Spanish depot still records the English file length in its
    # unnamed sentinel. Correct it in the generated copy only.
    if not names[-1]:
        offsets[-1]=len(source)
    if (offsets != sorted(offsets) or offsets[0]<4+54*count or offsets[-1]!=len(source)
            or names[:-1].count(b"credits.txt")!=1):
        raise ValueError("Unrecognized flyby procedures")
    idx=names.index(b"credits.txt")
    start,end=offsets[idx:idx+2]
    sim = runpy.run_path(str(MODS / "005_inicio_directo.py"))["sim"]
    key = sim("OnKey Press Any MenuSetup\n")
    if not source.startswith(key,start,end):
        raise ValueError("Credits are missing their normal return command")
    pos=start+len(key)
    tr=translator(lang)
    body = [tr("Remastered by"), "Jorge Suárez de Lis", "",
            tr("With help from"), "GPT Astra 6.3"]
    old=bytes(255-c for c in source[start:end]).lower()
    if lang=="es" and b"robotnick" not in old:
        body.extend(["", tr("Original Spanish translation"), "Robotnick"])
    # The script reads native 8-bit text. The adapter displays the original
    # Unicode version of this card even with a non-Western game font.
    encoding={"pl":"cp1250","ru":"cp1251"}.get(lang,"cp1252")
    raw=('\r\n'.join(['Credit "' + '\r\n'.join(body) + '" 6','WaitTime 6.4',''])
         .encode(encoding,errors="replace"))
    if len(raw)>224:
        raise ValueError("Credit card too long")
    extra=bytes(255-c if c>32 else c for c in raw)
    result=bytearray(source[:pos]+extra+source[pos:])
    for i,offset in enumerate(offsets):
        if offset>pos:
            struct.pack_into("<I",result,4+i*54,offset+len(extra))
    return bytes(result)


def fast_load_menu(source):
    """Skip the extra scripted pause after selecting Load Saved Game.

    Keep both intro transitions intact. A different localized branch keeps
    its own timing unless it contains the same unambiguous command sequence.
    """
    sim=runpy.run_path(str(MODS / "005_inicio_directo.py"))["sim"]
    begin=sim("ifflag 197 = 2")
    pause=sim("WaitTime 2\n")
    end=sim("DisplaySavedGames")
    if source.count(begin)!=1 or source.count(end)!=1:
        return source
    a,b=source.index(begin),source.index(end)
    if not a<b<a+550 or source[a:b].count(pause)!=1:
        return source
    return source[:a]+source[a:b].replace(pause,sim("WaitTime 0\n"))+source[b:]


# Inline 24-bit artwork in the NetImmerse 2.3 models used by this build.
# Each entry identifies the original RGB array by its size and digest.
GATE = (
    (128,256,"28407d6c0391d48ffdd5a239218ed4a77bcce295200da6878386812cd6dd2a4a",
     "FlybyDoor",512,1024,0),
    (128,256,"fa1de676ac62e6ae3f1ef18a8cf76df22c8ca784ae7a4ed6dfbb103f169f5082",
     "FlybyDoor",512,1024,1),
)
GARDEN = (
    (64,128,"729e6ed9ede70e2ba0bd012e254a2ba04a3f3834b5d890a75c0519009da07c46",
     "GateStone",512,1024,0),
    (32,32,"359d3abd24307b69af56abe03db98b9c56a97656490a09b586866fda0f9befc6",
     "GateHedge",512,512,0),
)
PYRAMID = (
    (64,16,"019ccd0525736e66b74149b1854339beeb62c91593fd2a5020fa7abc3e9084c7",
     "PyramidRail",1024,256,0),
    (64,32,"b8f05f86ee74c603113e5891af52b375865046f295217397a8e92c605ef8baec",
     "TreeStair",1024,512,0),
)
ALTAR = (
    (64,64,"2b0242f4d71671d67a9b098e73168e7ad110b8c402529f0ec368127ba2fcf064",
     "AltarMask",1024,1024,0),
)
TEMPLE_WALLS = (
    (128,128,"9990268d107969f44db85af4258dd69b4d993494b74538deaeeb050e044db088",
     "RoomWall",1024,1024,0),
    (128,128,"8ebf13f4c291266f44681e9fd169fb8ea58470a191b6e1dff1d7b294d2b88b6e",
     "Sanctum",1024,1024,0),
    (64,128,"20a99c3de4c646eed33bd90f18364af9f3ec22b4cadc9d839db5f71cae54c083",
     "Jamb",512,1024,0),
    (128,64,"9529c40d11aef5f6f39dfda17388114b9b702ee59895535bdf821a024acf6003",
     "Lintel",1024,512,0),
    (64,128,"f1e1435b9070a856e76dc3e4bc81d42294881ec77fcdc4530a6aa5ee22532259",
     "JambTrim",512,1024,0),
    (64,128,"53e346d5ce829f522ff9588f7c782fa3dedf60e117b4aa011e87b9ed7a118507",
     "Sandstone",512,1024,0),
)


TREE_FLOOR = (
    (64,64,"e8bffcde2e6724d2d43ddf06ae02bb1e99bd62fb364389c5053fcac75650b9ff",
     "TreeFloor",1024,1024,0),
    (64,32,"c95c31ffea9a48edd5a5787d2b023c9f41c48b927f0ba16e4308e0e3a3000c23",
     "TreeCoping",1024,512,0),
)
TEMPLE_GROUNDS = (
    GARDEN[0],  # The straight walls use the same stone as the flyby.
    (64,32,"bcc1104ddf9e1de004a6755f23473ac276ce7bb2949e582a5d5bddb6ff96f2d9",
     "TreePanel",1024,512,0),
)


TREE_STAIRS = (
    (64,32,"4f4b4098526395f1d2cd8c603e4e1f0eb2f823bfbbd40499d4b97a1b3c2f9e1c",
     "TreeStair",1024,512,0),
    (32,32,"79ca461c01464c590d8c86556b259508c4844b2dd6d54a25f3c85ffd4f3b4723",
     "TreePost",512,512,0),
    (32,32,"4a1e7008911ace7dcb2ffac87730d4c12a3701aa201da18805a49249605d8044",
     "TreePost",512,512,1),
    (32,16,"0bc5155b560a41213dff6cb756f4bc2cab5df8d458cc26a7fb4230ebf6bce54b",
     "TreeBand",512,256,0),
)
JUDAS_HUT = (
    (128,64,"f1456ae963bf89e9d3938c59b0a09998a7ccca4b6d306c9d82785dc5829a4701",
     "JudasFront",2048,1024,0),
    (64,128,"d7ada24b10c4739cb173a987e9e5d8a8249436ed6014c7cb8ed14df0caabebec",
     "JudasGable",512,1024,0),
    (64,64,"452a7662a81d5be6b7b8d3b171692ddb73cfde396512b813f6934009e584ab56",
     "JudasWall",1024,1024,0),
    (64,32,"a8df188f3465a32d0d859074201c103025176878ac73176fe9891ddb504f7fb7",
     "JudasRoof",1024,512,0),
    (64,32,"4ad8bc149c248f385d16a3372a092daaec75cd7bdd237b922c664e7b35f89dfa",
     "JudasSign",512,256,0),
    (32,64,"c3e5915cf551c2c54caeec9ad4b1db14712c6c38477744fac156da1db7667ff8",
     "JudasTimber",512,1024,0),
    (32,64,"2e60d30ece31ce8055e00b396b6b942fdd30ba8954a48c9b45de6991082b700d",
     "JudasTimber",512,1024,1),
    (32,32,"4425b40700cef93d3a611e6d568c46a69f804ea3d7b40cd391f8b4e6d303ce70",
     "JudasSeat",256,256,0),
    (32,32,"0477c805120e3f9398971f775042f26957148a6d4e1c8723a149a838b449e6ee",
     "JudasEarth",1024,1024,0),
)


SIMON_OUTFIT = (
    (128,128,"4f5e0f370060cae50971cb683e8cda31be9377df9461df3493f2baa5fe5a576e",
     "SimonRobe",1024,1024,0),
    (64,64,"8bc822bd86b9d286176131846c842613193d677020fb3d4ea89b3cda6cb6bf75",
     "SimonHat",512,512,0),
    (256,256,"3de8f9fdc0e3249dc6e3441ba61740478c2f4fc813aef7559c1fb4592f2897d9",
     "SimonJeans",1024,1024,0),
    (64,64,"360bad3ff39b48107718b96060d3e4cf9c26060f9cc6efb709806c6ef78aae3c",
     "SimonShoes",512,512,0),
)
# For each distinct expression use one sheet entry, including every
# occurrence in the 28-frame sequence. Preserve the native object IDs.
SIMON_FACES = (
    (128,64,"5f7358e1dfb6c6b683ab34ec8082b2570884460ca37f10b6b63a190f564e3984",
     "SimonFaces",512,256,0),
    (128,64,"4383ddfe2fefc9a310eef7a56a14f60a8e331b254e8920458b7dee36d3fb608f",
     "SimonFaces",512,256,1),
    (128,64,"2dd092b724e0f6898353acc341f3253f8d749fac35b7776c82a2b26456ca2fd2",
     "SimonFaces",512,256,2),
    (128,64,"d2f6095e43bd90b571ba0f88f3a390e344ab49a37b78664e85007e4e5bf345e1",
     "SimonFaces",512,256,3),
    (128,64,"a5ee9fcdb0a64a5549064f10d4fc733aaa7628e82ed3b68aaef18e0f412a8f25",
     "SimonFaces",512,256,4),
    (128,64,"8180cee7966451ef4ebdb0595c5b806063da0318f06478bf029fa73c5c0bcdd6",
     "SimonFaces",512,256,5),
    (128,64,"96c6e05b87ac6215ec5e33395b04a13583068e97cf09dd77bc93c079d20edac0",
     "SimonFaces",512,256,6),
    (128,64,"94048208f4a46d4162e9720b659a8430cced649da4a170eb424b638e18f59f6e",
     "SimonFaces",512,256,7),
    (128,64,"03d5e5c08c434deceefdb94f68fa94cf3925f04744dfcf98e23841b2f9b7f632",
     "SimonFaces",512,256,8),
    (128,64,"54c54d8d58b3ff0151cf09cada97e984950652c8172afcd66e9282742052cca7",
     "SimonFaces",512,256,9),
    (128,64,"92f4994bfcf144783746933200952afcdae74a76d5d2b17efee57ab3a51800ec",
     "SimonFaces",512,256,10),
    (128,64,"b899967c20c98a9a8074ab0f647f85289d20d2e09f3ee07582745172f10b3a78",
     "SimonFaces",512,256,11),
    (128,64,"71bfdb9e811f0ec5c6f2cdcafd6a0fbea56f6ecb4e3077a28cb84329b6154ed9",
     "SimonFaces",512,256,12),
    (128,64,"e502d3e212d5680f4db0c97c0a73e8210897b2da77a726ac7bcb0ae4fed1a859",
     "SimonFaces",512,256,13),
    (128,64,"bc47be6dd15c9b624a5a5ef716429f3d6470e54ba049aa4d6a16716f1bd3c3a2",
     "SimonFaces",512,256,14),
    (128,64,"9e55f4e8b39df869f7c98ebc86e06f4a4a9d001eb2378b59d04bbda0a74af2be",
     "SimonFaces",512,256,15),
    (128,64,"8e1d624df727fe2239b80ee2a145bf91015f7a3424113e873e332c71a12252c9",
     "SimonFaces",512,256,16),
    (128,64,"2408d08612b87ff7ba4f15cea6e6c1ef05b630af7434be034efdf599ce15e7d1",
     "SimonFaces",512,256,17),
    (128,64,"3a1332db4139ae1cda54f1f1b2e3f3a1dbfbd44e85bbf5497abd9e89b9db50d0",
     "SimonFaces",512,256,18),
    (128,64,"ceb4d523daaceb1b6ae290205e1c6745b610044a154735d1ebffea878da823da",
     "SimonFaces",512,256,19),
    (128,64,"203ac5a59d102983f55b22d3d319ea51879b2db66e84ea84fad659673a5631ad",
     "SimonFaces",512,256,20),
    (64,64,"8bcbe99d333327d8fda78163c18c373ca35cfa2f9b59625ecf1203133a63b28a",
     "SimonHair",512,512,0),
    (64,64,"d45ac426da92c737020131d9e32d77cb75a641db9e2e3177ec7c6323de9e7972",
     "SimonEar",256,256,0),
)
FRAME_COPIES = {SIMON_FACES[i][2]:count for i,count in ((3,2),(4,4),(5,2),(7,2),(8,2))}


TOWER_SKY = (
    (128,128,"ad0b8078a87d9069cd5aed5c836ba992a1c016b26ce8a883e3f801cf8a0c6ef0",
     "TowerSky",1024,1024,0),
)
VILLAGE_HUTS = (
    (128,64,"6af19cb33c04588c9dd4a70810033a29fe3c8551b973d9b251ad32c52595e8cb",
     "VillageFront",2048,1024,0),
    (64,32,"ed2ebbed601062170faea94a1df26b82c9fd3b507b194eff3e04e3c2c070b2d4",
     "VillageSigns",512,256,0),
    (64,32,"ca7c5a52a77779a08e0a060efb92bde82be39d7b0c3f2ffdcb8b2d04a732752b",
     "VillageSigns",512,256,1),
    (64,32,"620c9117533ca41545c7a5b7be7945f08e13744f90cf83b4900b6fc1c11a1737",
     "VillageSigns",512,256,2),
)

INTRO_SIGNS = (
    (8,32,"32b7fa3334310b03aa9844140d58c7422b63034e5e3b41b51a82bd3b1f7038a7",
     "Waypost",256,1024,0),
    (64,32,"120132d592ed5fea84fcaaaab2368d98220e74adb38bc9f870e868ac42eb341f",
     "Ways",512,256,0),
    (64,32,"5bbc11b001e020d121822ddd72812da865abab39aa0458985d0134756fe18fa5",
     "Ways",512,256,1),
    (64,32,"3e602349e92dd3a02a16875f903d5d27a69a10048df14c4c5ed21ac5af5b0c99",
     "Ways",512,256,2),
    (64,32,"25e12f4bfa2fc0649375523bc8171bf6facb008e5182e1011c37b02d48e4f149",
     "Ways",512,256,3),
    (64,32,"7440f5fc51165ad859d4fa81b2a0e27243a8fc5b3dab3db6932ea2878fb321a0",
     "Ways",512,256,4),
    (64,32,"a5282d49ad8e2a07b9423330a9e120037ce492f473cb6b6004551f4e1da21360",
     "Wayboard",512,256,0),
)
FOREST_SIGNS = (
    (8,32,"32b7fa3334310b03aa9844140d58c7422b63034e5e3b41b51a82bd3b1f7038a7",
     "Waypost",256,1024,0),
    (64,32,"3ceadd0f2e0472c072c685d6dd28b37d93646e4e57b76640dbb8f85ec1fc4ebe",
     "Ways",512,256,0),
    (64,32,"4245b6528b780f97187a6021e291fff90c446f2ba52467bfd8a274f0572ad423",
     "Ways",512,256,1),
    (64,32,"d7934e71e939cc50a1ca71c428abf80672e48b917d3be3646cf02f070fd3e385",
     "Ways",512,256,2),
    (64,32,"6294869551ef81f07e40f2f29b8c3e39a5c587a34820533ad2a5122c8e111ad9",
     "Ways",512,256,3),
    (64,32,"a12085f8a6c2dbc0e4f8bd130404ddfbb4908bc0123a3aac6d313242f3e893e6",
     "Ways",512,256,4),
    (64,32,"f84226b490d5d860f3a82b524bf25bb39d96eba75eea7a761702239b43f6feba",
     "Wayboard",512,256,0),
)
WELCOME = (
    (64,32,"80367868cd33fbc4f5f2c24dea39871756553c3a848fa411040b5adb584afac0",
     "Welcome",512,256,0),
)
CONTEST_POSTER = (
    (64,128,"699a41836420492187117efceec88cd30f7abafcf361439cc927a113b2907e4f",
     "Contest",512,1024,0),
)

# The chamber doors and the floor panels live in the same scene as the
# animated puzzles. Only replace known static raw images, in atlas order.
TEMPLE_INTERIORS = (
    (128,128,"7fff4cf5dfba4bf9c77845a311ceb932bbdf3190ed359a88bf609e9ff2fb1135",
     "RebirthFloor",1024,1024,0),
    (128,128,"53eebd4fe21f93dcfc4f1bf1056053bfba3bc31a15225fe1108a275d574d92af",
     "TempleWalk",512,512,0),
    (128,128,"1a24c796980bfc4579436f32f272db2f67d33ec116c795445bf064110a31f7e0",
     "TempleWalk",512,512,1),
    (128,128,"3727c802ee65fe73d6cb3972d30b50d5cabb2daa19b026d52334778c6944d7d8",
     "TempleWalk",512,512,2),
    (128,128,"44bc1ab9e991a7091abb169f3205808b23feef3defaa8f7ac10befdd2cffe30a",
     "TempleWalk",512,512,3),
    (128,128,"f1412e26e853a5e860d85cbd8f7f2576d239d45ea90b8c61c09afadf4010d704",
     "TempleBlueWalk",512,512,0),
    (128,128,"f905d6b3215991ab9487865b2ce9e3a2ddd16c30767c3df5446ccc3ce5c2c6a0",
     "TempleBlueWalk",512,512,1),
    (128,64,"b2ad8f05e332867ffb0713f6531cdbabe061bd4326c88c94defbb1b6dff83f6d",
     "TempleBlueStrip",512,256,0),
    (64,64,"ec6153c8def747c98690053874a4e97bd3329a33b7bfec6238142dba9b16fb4e",
     "TempleDado",512,512,0),
    (64,64,"725bc7129b69b362c23505a335dc82836289b613c6f1a3b0dcaa7335fdc51d12",
     "TempleDado",512,512,1),
    (64,64,"fb487fb7ae7b98a696542e2e07cd5b24e747822c94db4b7c82287ce616485b44",
     "TempleDado",512,512,2),
    (64,64,"d7aad9dd4c2f033c711e29ad26561276456d5626b18affc018cebc8141077e89",
     "TempleDado",512,512,3),
    (64,128,"1cdd74970985539c19bb5ac583f8a0d41a028bcf12d2075828a17eb4c48a3c86",
     "TempleBands",512,1024,0),
    (64,128,"8fddd975341d951b78affb4609bdd94e4d52711264374264812a8e5e988462bc",
     "TempleBands",512,1024,1),
    (64,128,"59aed70a5e2c7f19fac9a00aedfb75497513e5a72d7eefbe34af45ca68726e1b",
     "TempleBands",512,1024,2),
    (64,128,"e35e83786b045183ee8c8cb3f3ceaa78d8d69bc8702501b9305b76633d555d75",
     "TempleBands",512,1024,3),
    (64,64,"61a5bdaf309b189f43134909e3b44bb22ab1a21cb060f5f5f2167921ac7faf04",
     "TempleTrim",512,512,0),
    (64,64,"782dc8b4dbb64d57a87aaea5e9a3ca9b1fec46b25ab4922834e07814cc1a290a",
     "TempleTrim",512,512,1),
    (64,64,"22f65f718c0f76a30936572d5e91fbff1f2be88c865d5a4d64455250f6940753",
     "TempleTrim",512,512,2),
    (64,64,"2fe8e6ad5fc1910b744bee757dc13bd75104002141cc3cd098601b2dff4565e3",
     "TempleTrim",512,512,3),
    (128,128,"41e1c6b851425bc9ab289a03b32c7da2f2ddb4f5057bad1d84f57252436c01f5",
     "TempleMosaics",1024,1024,0),
    (128,128,"95da759def7d902bb1cb8d99e1a42a42c3872ee684257f9f6db436bbd95f3d02",
     "TempleMosaics",1024,1024,1),
    (64,128,"2aedf51e0e216c402ee0dfaa65ae7cc89e26497159350cbd91017b1c144acc5a",
     "TempleChambers",512,1024,0),
    (64,128,"964f3c605f2c320475811790116920f1aa8026bfa2d2ecadf8a9db0f5e03b052",
     "TempleChambers",512,1024,1),
    (64,128,"d8b79e16f7ca9a592bd2097826835b8ece191a1ba74d7a2980fc1610a52cd8dc",
     "TempleChambers",512,1024,2),
    (64,128,"12668638074a048aa37fa5d5d569528b192ee40f8379b79a4b50fa15e0f2f2fc",
     "TempleChambers",512,1024,3),
    (64,128,"82e5eda59e0eee467ee0319195de4831fe9875804d9c5051873e017a2c021a1e",
     "TemplePassages",512,1024,0),
    (64,128,"438eb9bb6a4991b1a1fa54bbabe9f96f2c6e0e64c03acf3ab894291e91570365",
     "TemplePassages",512,1024,1),
    (64,128,"f5de5ebb4e3025be7548add96a5bf416726c3e90f914e3c35aae6c9f7efb42bf",
     "TemplePassages",512,1024,2),
    (64,128,"babe326faf4b0ec31c020749f577f7e8452c1e90ed3b8a342532548ed4ec05c4",
     "TemplePassages",512,1024,3),
    (128,128,"1b439a317042e113281719a566d70fc82c257da4a2559f6ddfef8af7bbaa9604",
     "TempleInlays",512,512,0),
    (128,128,"138dd1f55a7350aee0033bcf7c951ac88c76c84be6fbce30d96870aadca9181b",
     "TempleInlays",512,512,1),
    (128,64,"9608fb2bdf00ead9f9e461f61974751756354af98cd6bf1d29468ccff536d629",
     "TemplePaths",512,256,0),
    (128,64,"88d9199c00b9bed2122710d57370d5a84965a387e3d5ba797c3ec6696d62a38b",
     "TemplePaths",512,256,1),
    (128,128,"cde0969ade690a589ca181150f176135565fe058e3e0498d5f64d121914c9f73",
     "TempleRamp",512,512,0),
    (32,32,"1ae01e857f6180b4635c8fb170b4fdec647a480acfe3bd706f6187b34a575b8d",
     "TempleRamp",512,512,1),
    (32,32,"11568ab59ab9d15cfe9153b5ffab6c88b2445183284f355c4f6f34d84894a551",
     "TempleRamp",512,512,2),
    (32,32,"ea46fd09f89c10be914bb0ee22244fa16bf4f9ae75f87042ee9e84cac5f7fc2b",
     "TempleRamp",512,512,3),
    (32,128,"9addcfd848b857feaa195b53b066d635c8dfeb4206a0c1c7597191bd7d818398",
     "TempleFrieze",256,1024,0),
    (32,128,"cbfbb834b733aefdc0c35224894f8ff4ead39aa434197e9aed541318028b47af",
     "TempleFrieze",256,1024,1),
    (32,128,"22491504a70c893e1061ad7642059fdcb008d313341cabef3f5463ca0512ea5a",
     "TempleFrieze",256,1024,2),
    (64,128,"24f23e0f4150feaa5b1d27b8d8a183dcade59928024d7b0faf3138b3ed33e60a",
     "TempleColumn",512,1024,0),
    (64,64,"71880c899dedd1ab2c8e7ec01f5a2cc966d2be7e03bd613fbc95a531f76328aa",
     "TempleColumnCap",512,512,0),
    # Z1R3STATUE1–4 share a four-frame cycle, bright, medium, dim, medium.
    (64,128,"44ccae6ca75671cdc6b86faf32b73d0633c2038a51c672639b5a722d6ea829ae",
     "TempleTorches",512,1024,0),
    (64,128,"766cb87d552840944c7edbccdd566792e258ff905e60cc28abc2d5744c9d6a10",
     "TempleTorches",512,1024,1),
    (64,128,"2756853338f6c0e983fda058970bff3af01dd36dd98c68c2f68812267da76ab3",
     "TempleTorches",512,1024,2),
    (32,16,"c767b6e73141ea95a57b3521661e8e5ca46aa0d5bf7a46fab625ceacd6ea6e61",
     "TempleBrazier",512,256,0),
    (64,32,"68c68a5794019899ab43423433ea0f979c96232989635c200c322f29b79e3369",
     "TempleBrazier",512,256,1),
    (128,64,"fb4c809ab448dfccab0e61ab4870973fe84ebc5420abae837b82c97430617af7",
     "TempleLintels",512,256,0),
    (128,64,"38d55604b367aa94f4e43cb5b18453a8926afab913ada9723b3cda0116bf731a",
     "TempleLintels",512,256,1),
    (128,64,"cdcb823fe630a9ee1f665b8ac9d7c33e6a20cc95e1d847ed04efca673bf7018c",
     "TempleLintels",512,256,2),
    (64,32,"ca56be4742e40a30a5350872217ae38d943f417487a91e23bf90c986b2bdb23d",
     "TempleLintels",512,256,3),
    (64,64,"29836c360665b9ced8a0446af165aef76029924f9aecea6cc92abf2d0d5523db",
     "TempleDetails",512,512,0),
    (128,128,"262e426bd3d82ceec27aaa937065f735fee736491dbfe345ac9cb7223cf69631",
     "TempleDetails",512,512,1),
    (128,128,"40dc3eb66282fbb93b404d8425c832a90fd4f518447c222d5b3bc5634b5c727e",
     "TempleDetails",512,512,2),
    (128,128,"cfdc9f7ca63a6801f48ce9e1341e5b274f60b219d810a8a1150113e1947db32f",
     "TempleDetails",512,512,3),
    (64,128,"6a71646136e8c46fae7a879b3be91ad8f0496070d5bc982039512a177c1308ae",
     "TempleJambs",512,1024,0),
    (64,128,"d7b5275caf52e46ce4b0069a855bb25465797e268e3ca527046d22642522e9ae",
     "TempleJambs",512,1024,1),
    (64,128,"3471189aecb158a52e1015cf52625ab8913bf2f8ae8118952916db19afc4ee81",
     "TempleJambs",512,1024,2),
    (64,128,"81f24d317dc63180b997740c02a934c34289e6db540595f5f7272e4ad2b113a0",
     "TempleJambs",512,1024,3),
    (128,64,"791b27b5ececb0a6db7f6f6a123773134319df9fbdf7cff3c394aa4306bf4797",
     "TemplePlinths",512,256,0),
    (64,32,"c3ac73d9f7edd6fd53227538ea7e52e4866431eec0b239d4f44f658c28edf8c1",
     "TemplePlinths",512,256,1),
    (64,32,"8a4653919d07c8167e072a5da07536151e0d14e35d53b7e813cf4499b018d599",
     "TemplePlinths",512,256,2),
    (64,32,"2327846a8262d3295017c5d4ed796d9fe0fb6e34270d7998d72145558da80ea8",
     "TemplePlinths",512,256,3),
    (256,128,"c7b83896fb427d771105c23030b49d2a72791c3aa4a25d21b34b1897972ee1c3",
     "TempleEye",1024,512,0),
    (128,128,"59a6e2a3b353abcc0c4845b8620a266824371b95872138ba7ef748dfd67a47b2",
     "TempleFaith",1024,1024,0),
    (128,128,"4901d43adfd5da990e21afbf96f64b83384a9c789ac678a33ad869666d86ada7",
     "TempleWisdom",1024,1024,0),
    (256,128,"49ffbfd684316a7aeb586e871b15340d0f9f040931b5065b5fd9586d49ffb45f",
     "TempleDeath",1024,512,0),
    (64,128,"33833d29a52a3134e15d4cde56af3962fe0ad3b10b7a30bef9a950d127597674",
     "TempleSides",256,512,0),
    (32,64,"1956839e8e084b0f3f9133c3ff35de060c5b6422594a51c89b4a5eafa9de05e0",
     "TempleSides",256,512,1),
    (32,64,"aa44dbcc527f0d5f4468d23ebbfafd5fadf5aa1a985930a5b38e423819629faf",
     "TempleSides",256,512,2),
    (32,64,"57bd142314912f071f442f7c2303779f4aa64ddbd8ab070324474fa5672c772c",
     "TempleSides",256,512,3),
    (128,64,"c5d4ccbd61cadff26d05c1b938a296ae0c05589f434a6754278bf2428bea1b94",
     "TempleBeams",512,256,0),
    (64,32,"6a0160c713bff829ddcc35090b93eed2e9b70c3e457176900c7f5941cb6cd202",
     "TempleBeams",512,256,1),
    (64,32,"e450b5cf9d58ff1eb39f0b1325aa82d96d5540af584f230a609a5344f73acb4f",
     "TempleBeams",512,256,2),
    (128,64,"95814f29fd4ef7c369805b0b7619d1c32dd280f87b47082594a578ab5079d02b",
     "TempleBeams",512,256,3),
    (64,128,"73dc3a737a2ce4b291f634e2b4c1f2d6f2f4e10142317052bcd4d9948120b390",
     "TempleDoors",256,512,0),
    (32,64,"c7c8d379d0483d10dc60518a6e9d5a7499339d5c35fe414edb40786be6de6ad1",
     "TempleDoors",256,512,1),
    (16,32,"ad3c4c730d3fbada6273a92f676049ebcd2ac2dc0333421e8c7b9d6332387cce",
     "TempleDoors",256,512,2),
    (16,32,"d4d4637df65b622e208daa3d89f580557211ed3632226919b28a58454d1cd9ad",
     "TempleDoors",256,512,3),
    (32,32,"e934e9fefd4af79cd389d4dd9966560a5789d7b06c892f97410e947205d15149",
     "TempleCorners",512,512,0),
    (64,64,"87d30b54292c76d469a96fc35081b8752512c2e4a72ed2850858424a3a557a9b",
     "TempleCorners",512,512,1),
    (64,64,"b22cea44c967ac268f1f72a72596d30200d4d895ed82a58b4712dd7d63311718",
     "TempleCorners",512,512,2),
    (32,32,"dbed2fda0310ac154f4a5b64807758b2936d05b2367f6256168e67cb5b87663a",
     "TempleCorners",512,512,3),
    (128,128,"111c5eb1d5774ae52eb49db2b91f9ce7a077e38113c24c9edc073015340e7296",
     "TempleSlabs",512,512,0),
    (128,128,"6804338441d6ffa0289a246ec955e4cd98dd91f90c7384fe202236c933bf85df",
     "TempleSlabs",512,512,1),
    (128,128,"aba24c0cd4c98b08a7abd1b82abe6e7ca35296d0a05e80c4411a497f845d0616",
     "TempleSlabs",512,512,2),
    (128,128,"add2a624e63bdee29714c2544e33d7861e5edb56af1e2b74c68b33afd7e4db80",
     "TempleSlabs",512,512,3),
)
FLYBY_ARCHES = (
    (32,64,"d22dda3a8b43cb6be8c853a9213206483b288a94e235405ca8a2147e65a2e261",
     "FlybyPillars",512,1024,0),
    (32,64,"545ebea2cd3c34cac6c66cc2e24d20cbcbf39aec48ddfbadca0b91e20732993d",
     "FlybyPillars",512,1024,1),
    (32,32,"409db425b43c76231219c18996bb38acb10855a7b9c2584e2298d489c5c65af7",
     "FlybyCaps",512,512,0),
    (32,32,"4f72987b89e974f25893fac2a0249805354416ae7e47bf93d70be52e58ec0517",
     "FlybyCaps",512,512,1),
    (32,32,"8f44f0560885d9391848b8c0b9946e3e223e7e5009eb661e3af22773a2581d30",
     "FlybyCaps",512,512,2),
    (32,32,"1272b5486d716cdae0015b5cbba3ee81e35a43e4fec5a312417d7e9328478653",
     "FlybyCaps",512,512,3),
    (64,64,"bdfcc9b919154720fe2446ff560fc08e9f12a36392822c9e22445688f59b09c6",
     "FlybyStones",512,512,0),
    (64,64,"71e9706e0a12482f1e101653eded0f1e1d8987402ffc7f334c676463075e62b4",
     "FlybyStones",512,512,1),
    (64,64,"b7b6e2538696abe99bd778d348d2ef80570853a92246177e8f5b7251326e09d5",
     "FlybyStones",512,512,2),
    (32,32,"b131eda81d6ed5d22d26e9937809d22dd4b47e7a1b3a66cb78e1575ab35ae6db",
     "FlybyStones",512,512,3),
    (64,32,"68f8dba37368bc630fa41466e5ddfcb652ddb3129b1538f1bdcb9ce4170307eb",
     "FlybyLintels",1024,512,0),
    (64,32,"af6a1182e140f4472cfd73beffa39a203bddd5a1e28a27be30f1fc05b52970ea",
     "FlybyLintels",1024,512,1),
    (64,64,"a8eed76776ddfdad6205d7120bc3e8fce5590696e80f91610b2ce6ec846035aa",
     "FlybyCircle",512,512,0),
    (64,64,"68bbf31a0c0b1165f6f41ca8c8105c6593a8c0d53951ff4234fc261338125680",
     "FlybyCircle",512,512,1),
    (64,64,"e0b3f2ba26b8b2f70c4e2b58220fa42421dce67062eacd6746d4018cdb777dff",
     "FlybyCircle",512,512,2),
    (64,64,"2cdd0aff8950788e7992198f86406ca556d663d63d0c1b874dc2edfce1d96c11",
     "FlybyCircle",512,512,3),
    (64,64,"03eb39a7f2a248cecceaa64a035e6fd38222cc61eec18efc76da2122bb3aad3f",
     "FlybyPlinth",512,512,0),
)
# Both a temple arch and the village keystone embed the same mask.
FLYBY_COPIES = {FLYBY_ARCHES[2][2]:2}
# A Wisdom pedestal and a Faith door pillar share one relief. The two
# medium torch frames also use separate copies of the same pixels.
TEMPLE_COPIES = {sha:2 for _,_,sha,name,_,_,i in TEMPLE_INTERIORS
                 if (name,i) in {("TempleCorners",0), ("TempleTorches",1)}}
# The outdoor model reuses a subset of the opening's panels. Both stair
# materials can also use the same four treads without duplicating the file.
SHARED_FRAMES = {"FlybyPillars":2, "FlybyStones":4, "FlybyCaps":4, "TreeStair":1,
                 "trader/Fabric":6, "trader/Profile":3, "summit/SummitTimber":2}
OUTDOOR_ARCHES = tuple(t for t in FLYBY_ARCHES if
                       t[3]=="FlybyLintels" or (t[3],t[6]) in {
                           ("FlybyPillars",0), ("FlybyStones",3),
                           ("FlybyCaps",0), ("FlybyCaps",1), ("FlybyCaps",2)})
# The temple door and the shop's jamb are separate copies of the same pixels.
GROUND_IMAGES = {("summit/ArcadeDoor",1):0x05f921a0, ("trader/Jamb",0):0x00e60e60}


def summit_textures(lang, *, spanish_revision=False):
    wall = chamber_wall(lang, spanish_revision=spanish_revision)
    return SUMMIT + OUTDOOR_ARCHES + BELL_PRIEST + (
        *PYRAMID,
        TEMPLE_INTERIORS[0], TEMPLE_WALLS[0],
        (*TEMPLE_WALLS[1][:3], wall, *TEMPLE_WALLS[1][4:]))


LOCALIZED_TEXTURES = (("Ways","Welcome","Contest","TempleFaith","TempleWisdom","TempleDeath")
                      + TRADER_LETTERING + ACRE_LETTERING)
MURAL_ROWS = {"TempleFaith":640,"TempleWisdom":456,"TempleDeath":240,"Sanctum":646}

def directions(maps, lang, *, spanish_revision=False):
    if lang not in LANGUAGES:
        raise ValueError("Unsupported texture language")
    def localized(src):
        if src == "acre/Standings" and lang == "es" and spanish_revision:
            return "acre/Standings.es.109"
        return src+"."+lang if src in LOCALIZED_TEXTURES else src
    return tuple((w,h,sha,localized(src),a,b,i)
                 for w,h,sha,src,a,b,i in maps)


CHURCH = (
    (64,128,"cbfb600edfa4a52a69c03043117571416a89e98731dac41b61537a973a387e53",
     "ChurchVent",512,1024,0),
    (64,64,"6a0c454d17c659b45d4c3a55a09ef61da49945387294899f10863bd6a96c2739",
     "ChurchPlatform",512,512,0),
    (128,128,"0842fb56b7dd2d464edabbf151f9f0e96d60a4f05b3562be9dc3ef50e7fac32f",
     "ChurchStone",1024,1024,0),
    (64,64,"270d6376eb2a737f4536cd406ef819185209d9f75152369e6c09c5a1b8cfd39c",
     "ChurchSlate",512,512,0),
    (32,64,"f240622b123fed173dcb1360502e889b0a8749f39caa66fb10252ac09ba3639e",
     "ChurchPillar",256,512,0),
    (128,128,"81d0828bc22990bf555dbea8c49e179793440696d421265c86727e5bff9b9ea8",
     "Glass",1024,1024,0),
    (64,128,"acfda2fb20c6a282751466313f6188656e7604bd42d6ff26060e960f483bcb7a",
     "ChurchHalf",512,1024,0),
    (64,64,"8fdbcbbab3ef112016bc24f89a6e9b10a402d335cc1fb4c7c6cb8603d19f8790",
     "BellTower",1024,1024,0),
    (128,128,"6ff679acf78ce8071f42c5798964d0c786a7991a68dbca88e25a6b99d020bafc",
     "GlassKnots",1024,1024,0),
)
RAVINE = (
    (64,64,"e2daf26fc68c6f4f54c422c7653fc5e442e6cb8666f431085a81dc4f22af717b",
     "RavineShelf",512,512,0),
    (64,64,"ef0a31aa146cfd14dba6f575adfd01a35ae16b6ebc2d8ab6c57d53dae93e01e9",
     "RavineFalls",512,512,0),
    (64,128,"791bf2d8ac20823053bb92e40b956e8baafbd2deaad3b54de49b00b956dde234",
     "RavineLedge",512,1024,0),
    (64,128,"6e66b04d7aa3c0e629065e22a9de4b9d527736041b4e39220e027b0d8371b07d",
     "Ravine",512,1024,0),
    (64,64,"b282b8d3540fd11c419dd51af3cf6f6736ab5e087ce9415f715003123632808a",
     "RavineTop",512,512,0),
)

# Lower Forest embeds the same full-height cliff twice, once on each bank.
LOWER_COPIES = {RAVINE[3][2]:2}


def texture_bytes(name, kind):
    """Keep the shared artwork separate from localized text where possible."""
    wall, _, lang = name.partition(".")
    if wall == "prologue/Recap":
        return prologue.recap_pixels(RECURSOS, lang, kind)
    if wall == "acre/Standings":
        if lang == "es.109":
            return standings(RECURSOS, "es", kind, spanish_revision=True)
        return standings(RECURSOS, lang, kind)
    if wall in TRADER_BANDS and lang:
        return trader_pixels(RECURSOS, wall, lang, kind)
    if wall in MURAL_ROWS and lang and name != "Sanctum.es":
        # 109 replaces the lettering on the Spanish painting from 072.
        base = wall
        if name == "Sanctum.es.109":
            base, lang = "Sanctum.es", "es"
        if kind != 1 or lang not in LANGUAGES:
            raise ValueError(f"Unexpected mural format in {name}")
        source = (RECURSOS / (base + ".rgb")).read_bytes()
        band = (RECURSOS / (name + ".band.rgb")).read_bytes()
        start = MURAL_ROWS[wall] * 1024 * 3
        if len(band) != 128 * 1024 * 3 or start + len(band) > len(source):
            raise ValueError(f"Invalid inscription size in {name}")
        return source[:start] + band + source[start+len(band):]
    return (RECURSOS / (name + (".rgba" if kind == 2 else ".rgb"))).read_bytes()


def model_textures(source, textures, repeats=None, image_ids=None):
    """Replace only the selected RGB or RGBA arrays. Links, materials, UVs and
    animation keys in this NIF version use object IDs, not byte offsets."""
    if not textures:
        return source
    ids=image_ids or {}
    wanted={(w,h,sha,ids.get((name,i))):(name,a,b,i) for w,h,sha,name,a,b,i in textures}
    if len(wanted)!=len(textures):
        raise ValueError("Conflicting model textures")
    copies={**FRAME_COPIES, **(repeats or {})}
    sizes={(w,h) for w,h,_,_ in wanted}
    frames=Counter(item[3] for item in textures)
    found={}
    ranges=[]
    for image in model_images.images(source):
        w,h=image.width,image.height
        if (w,h) not in sizes:
            continue
        sha=hashlib.sha256(source[image.start+12:image.end]).hexdigest()
        key=(w,h,sha,None)
        if ids and key not in wanted:
            key=(w,h,sha,image.address)
        if key in wanted:
            found[key]=found.get(key,0)+1
            if found[key]>copies.get(key[2],1):
                raise ValueError("Duplicate model texture")
            name,a,b,i=wanted[key]
            ranges.append((image,name,a,b,i,SHARED_FRAMES.get(name,frames[name])))
    if any(found.get(key)!=copies.get(key[2],1) for key in wanted):
        raise ValueError("Unrecognized model textures")
    return model_images.replace(source,ranges,texture_bytes)


def opening_files(juego, lang, data, authors, quick, door=False, garden=False, pyramid=False,
                  signs=False, mountains=False, church=False, ravine=False, arches=False, flames=False):
    # Use an alternate opening directory, since ChangeDataDirectory loads
    # the .sim with the same name as its containing folder. Never edit the
    # original flyby, the Steam depot or the start-new-game preference.
    sim = runpy.run_path(str(MODS / "005_inicio_directo.py"))["sim"]
    source=juego/"Data/Openingflyby"
    old=sim("ChangeDataDirectory Data\\Openingflyby\\")
    new=sim("ChangeDataDirectory Data\\Openingfolio\\")
    if len(old)!=len(new) or data.count(old)!=1:
        raise ValueError("Unexpected opening directory")
    folder=juego/"Data/Openingfolio"
    if folder.is_symlink() or folder.parent.is_symlink():
        raise ValueError("Unexpected link in opening directory")
    script=(source/"Openingflyby.sim").read_bytes()
    if quick:
        script=fast_load_menu(script)
    if authors:
        script=credit_script(script,lang)
    flyby=(source/"openfly.nif").read_bytes()
    if pyramid:
        flyby=flyby_steps(flyby)
    textures=(GATE if door else ())+(GARDEN if garden else ())+(PYRAMID if pyramid else ())
    if signs:
        textures+=directions(INTRO_SIGNS,lang)
    if mountains:
        textures+=TOWER_SKY
    if church:
        textures+=CHURCH
    if ravine:
        textures+=RAVINE
    if arches:
        textures+=FLYBY_ARCHES
    if flames:
        textures+=prologue.CANDLES
    files={"Data/Openingfolio/Openingfolio.sim":script,
           "Data/Openingfolio/openfly.nif":model_textures(flyby,textures,FLYBY_COPIES)}
    folder.mkdir(exist_ok=True)
    return data.replace(old,new), files


def journal_script(source):
    """Leave the game's enter/leave logic intact and drop just its page animation waits."""
    count = struct.unpack_from("<I", source)[0]
    if not 2 <= count <= 4096 or len(source)<4+count*54:
        raise ValueError("Invalid book procedure table")
    sim = runpy.run_path(str(MODS / "005_inicio_directo.py"))["sim"]
    data = bytearray(source)
    for i in range(count-1):
        field=4+i*54
        name=source[field+4:field+54].split(b"\0",1)[0].lower()
        if name not in (b"startinterface.txt",b"endinterface.txt"):
            continue
        a,b=[struct.unpack_from("<I",source,p)[0] for p in (field,field+54)]
        if not (4+count*54 <= a < b <= len(source)):
            raise ValueError("Invalid book procedure offset")
        for wait in (5,9,17,20,25,40,50,60):
            old=sim("WaitFrames "+str(wait)+"\n")
            data[a:b]=data[a:b].replace(old,b" "*(len(old)-2)+b"\r\n")
    return bytes(data)


SCENE_TEXTURES = ("flyby_door", "gate_garden", "pyramid_stairs", "altar_mask", "temple_walls",
                  "tree_floor", "temple_grounds", "tree_stairs", "judas_hut", "simon_faces", "simon_outfit",
                  "way_signs", "chamber_es", "tower_sky", "village_huts", "church_walls", "ravine_rock",
                  "contest_poster", "temple_interiors", "flyby_arches", "tomb_trader", "temple_summit",
                  "acre_gap", "prologue", "ceremony", "flames", "acre_floor", "nature", "inventory_hd",
                  "fairy_hd", "world_icons", "throne")


def scene_options(opciones):
    """Keep the per-surface switches when the master switch is off."""
    if opciones.get("hd_textures", True):
        return opciones
    return {**opciones, **dict.fromkeys(SCENE_TEXTURES, False)}


def preparar(juego, medida, opciones):
    validar(medida)
    lang = language(juego)
    opciones = {**scene_options(opciones), "lang":lang}
    original = (juego / "Simon3D.exe").read_bytes()
    cargar = opciones["partidas"] and bool(guardados(juego))
    authors = opciones.get("credit_authors", False)
    journal = opciones.get("journal", False)
    door = opciones.get("flyby_door", False)
    garden = opciones.get("gate_garden", False)
    pyramid = opciones.get("pyramid_stairs", False)
    quick = opciones.get("rapido", False) and (juego/"Data/Openingflyby/Openingflyby.sim").is_file()
    signs = opciones.get("way_signs", False)
    mountains = opciones.get("tower_sky", False)
    church = opciones.get("church_walls", False)
    ravine = opciones.get("ravine_rock", False)
    arches = opciones.get("flyby_arches", False)
    flames = opciones.get("flames", False)
    opening_enabled = any((authors,quick,door,garden,pyramid,signs,mountains,church,ravine,arches,flames))
    story = any(opciones.get(key) for key in ("prologue","ceremony","flames","intro_cameras","intro_edit"))
    fairy = opciones.get("fairy_hd", False)
    custom_data = cargar or journal or opening_enabled or story or fairy
    revision = opciones.get("spanish_revision", False)
    temple = ALTAR if opciones.get("altar_mask") else ()
    for w,h,sha,src,a,b,i in TEMPLE_WALLS:
        spanish = src=="Sanctum" and lang=="es" and opciones.get("chamber_es")
        if spanish:
            src = chamber_wall(lang, spanish_revision=revision)
        elif src=="Sanctum" and opciones.get("temple_interiors") and lang not in ("en","es"):
            src+="."+lang
        if spanish or opciones.get("temple_walls"):
            temple+=((w,h,sha,src,a,b,i),)
    if opciones.get("temple_interiors"):
        temple+=directions(TEMPLE_INTERIORS,lang)
    grounds = (TREE_FLOOR if opciones.get("tree_floor") else ()) + (
        TEMPLE_GROUNDS if opciones.get("temple_grounds") else ())
    summit = opciones.get("temple_summit")
    ringer = BELL_PRIEST + MALLET if summit else ()
    if opciones.get("tree_stairs"):
        grounds += TREE_STAIRS[:1]
    if summit or opciones.get("tree_stairs"):
        grounds += TREE_STAIRS[1:]  # The same torch posts stand on the roof.
    if summit:
        grounds += summit_textures(lang, spanish_revision=revision)
    if opciones.get("throne"):
        grounds += throne.DAIS
        if not opciones.get("tree_floor"):
            grounds += TREE_FLOOR[1:]  # The stair edge shares the tree coping.
    if opciones.get("judas_hut"):
        grounds += JUDAS_HUT
    if opciones.get("village_huts"):
        grounds += VILLAGE_HUTS
    vendor = SHOPKEEPER if opciones.get("tomb_trader") else ()
    if vendor:
        grounds += directions(TOMB_TRADER,lang)
    meadow = opciones.get("acre_floor")
    outdoors = opciones.get("nature")
    lower = ()
    if signs:
        grounds += directions(FOREST_SIGNS,lang)
        lower = directions(FOREST_SIGNS+WELCOME,lang)
    if opciones.get("contest_poster"):
        lower += directions(CONTEST_POSTER,lang)
    if opciones.get("acre_gap"):
        lower += directions(ACRE_GAP,lang,spanish_revision=revision)
    upper = ()
    if ravine:
        upper = RAVINE
        lower += RAVINE[:4]
        grounds += RAVINE[1:3]
    simon = (SIMON_FACES if opciones.get("simon_faces") else ()) + (
        SIMON_OUTFIT if opciones.get("simon_outfit") else ())
    if (temple or grounds or lower or meadow or outdoors or simon or flames or opciones.get("camera_controls") or opciones.get("chapter_one")
            or opciones.get("chapter_cards") or opciones.get("depth_buffer") or opciones.get("travel_map")
            or opciones.get("sprint") or opciones.get("chakara") or opciones.get("compact_actions")
            or opciones.get("slower_boulder") or opciones.get("eye_camera") or opciones.get("eye_light")
            or opciones.get("camera_clip") or opciones.get("camera_peek")
            or opciones.get("free_camera") or opciones.get("mouse_camera") or opciones.get("analog_movement")
            or opciones.get("fast_booths") or opciones.get("wall_slide") or opciones.get("mouse_look")
            or opciones.get("intro_cameras") or opciones.get("fairy_guide")
            or opciones.get("fairy_hints") or opciones.get("detector_aim") or opciones.get("chakara_sight")
            or opciones.get("detector_signal") or opciones.get("inventory_hd") or opciones.get("world_icons")
            or fairy or opciones.get("intro_edit") or opciones.get("pickup_flight") or opciones.get("temple_timing")
            or (lang=="es" and revision)):
        opciones["adaptador"] = True
    exe = variante(original, medida, opciones, custom_data)
    archivo = juego / "SimonMod.txt"
    if not archivo.exists():
        archivo = juego / "settings.txt"
    ini = archivo.read_bytes().splitlines(keepends=True)
    if len(ini) < 2 or not re.fullmatch(rb"\d+ *\* *\d+ *\* *(16|32)", ini[1].strip()):
        raise ValueError(f"Preserved unrecognized settings in {archivo}")
    ini[1] = medida.replace("x", " * ").encode() + b" * 32\r\n"
    recursos = {"SimonPlus.exe": exe}
    replacements = {}
    for folder, source, target, textures in (
            ("Data","simon.nif","simonHD.nif",simon),
            ("Data/Zone2Forest","Z2LOWERLAND.NIF","lowerHD.nif",lower),
            ("Data/Zone2Forest","Z2UPPERLAND.NIF","upperHD.nif",upper),
            ("Data/Zone2Forest","Z2SUB2SOUVENIRPRIEST.nif","vendorHD.nif",vendor),
            ("Data/Zone2Forest","Z2SUB2BELLPRIEST.nif","ringerHD.nif",ringer),
            ("Data/Z1Temple","tomb.nif","altarHD.nif",temple),
            ("Data/Zone2Forest","Z2SUB2TEMPLEGROUNDS.nif","groundsHD.nif",grounds),
            *(prologue.SHARED_FIRES if flames else ())):
        landscape = outdoors and source in nature.ZONES
        if not textures and not landscape and not (target == "lowerHD.nif" and meadow):
            continue
        model = juego/folder/source
        if (juego/"Data").is_symlink() or model.parent.is_symlink() or model.is_symlink():
            raise ValueError(f"Unexpected link in {model}")
        repeats = {"lowerHD.nif":LOWER_COPIES, "altarHD.nif":TEMPLE_COPIES,
                   "vendorHD.nif":SHOPKEEPER_COPIES,
                   "ringerHD.nif":BELL_COPIES}.get(target)
        data = model.read_bytes()
        image_ids = None
        if target == "lowerHD.nif" and meadow:
            data = acre_floor.apply(data,RECURSOS)
        if landscape:
            data = nature.align(data,source)
        if target == "lowerHD.nif" and opciones.get("acre_gap"):
            data = banner_lettering(data)
            image_ids = ACRE_IMAGES
        if target == "groundsHD.nif":
            image_ids = GROUND_IMAGES
            if vendor:
                data = shop_lettering(data)
            if summit:
                data = summit_mapping(data, cliff=ravine)
                repeats = {**FLYBY_COPIES, **BELL_COPIES}
        recursos[f"{folder}/{target}"] = model_textures(data,textures,repeats,image_ids)
        replacements[f"{folder}/{source}"] = f"{folder}/{target}"
    if opciones.get("compact_actions"):
        recursos["ActionInlay.png"] = (RECURSOS/"ActionInlay.png").read_bytes()
        recursos["ActionHud.png"] = (RECURSOS/"Hud.png").read_bytes()
    if opciones.get("hud_hd"):
        folder = juego / "HUD-HD"
        if folder.is_symlink():
            raise ValueError(f"Unexpected symlink at {folder}")
        folder.mkdir(exist_ok=True)
        for stem in HUD_TEXTURES:
            data = (RECURSOS/"Hud"/f"{stem}.rgba").read_bytes()
            side = 128 if stem.startswith("num") else 512
            if len(data)!=512+4*side*side or data[:12]!=struct.pack(">6H",474,1,3,side,side,4):
                raise ValueError(f"Invalid HUD texture for {stem}")
            recursos[f"HUD-HD/{stem}.rgba"] = data
    if opciones.get("short_loading") and not opciones.get("silencio"):
        clip = (RECURSOS.parent/"carga-capitulo/short.mp3").read_bytes()
        if hashlib.sha256(clip).hexdigest() != "bc540979150f4289e2b4b1643c68e778e4cb8deed9ecce8926ae4c11a22961b0":
            raise ValueError("Unexpected short loading clip")
        recursos["Music/s3dshort.mp3"] = clip
    elif opciones.get("load_silence") and opciones.get("silencio"):
        quiet = (RECURSOS.parent/"carga-capitulo/silence.mp3").read_bytes()
        if hashlib.sha256(quiet).hexdigest() != "034a5db6dd79daf6a4df00cb01d2234632f7bc5b3404d3666609833aff036a20":
            raise ValueError("Unexpected silent loading clip")
        recursos["Music/silence.mp3"] = quiet
    if custom_data:
        metadata = juego / ".steam-edition.json"
        verified = json.loads(metadata.read_text())["data"] if metadata.is_file() else None
        data = (juego / "Data/Data.sim").read_bytes()
        if cargar:
            data = arranque(data, verified)
        if journal:
            data = journal_script(data)
            recursos["JournalHD.png"] = (RECURSOS/"Journal.png").read_bytes()
            recursos["GuideBook.png"] = (RECURSOS/"GuideBook.png").read_bytes()
            if opciones.get("wide_journal"):
                recursos["JournalWide.png"] = (RECURSOS/"JournalWide.png").read_bytes()
        if opening_enabled:
            data, opening = opening_files(juego, lang, data, authors, quick, door, garden, pyramid,
                                          signs, mountains, church, ravine, arches, flames)
            recursos.update(opening)
            replacements["Data/Openingflyby/openfly.nif"] = "Data/Openingfolio/openfly.nif"
        if story or fairy:
            sim = runpy.run_path(str(MODS / "005_inicio_directo.py"))["sim"]
        if fairy:
            data = fairy_art.prepare(juego, RECURSOS, data, recursos, replacements, sim, texture_bytes)
        if story:
            w,h = map(int, medida.split("x"))
            data, intro = prologue.story_files(juego, data, opciones,
                                                w/h if opciones.get("camera_clip") else 4/3,
                                                sim, texture_bytes, model_textures)
            recursos.update(intro)
        recursos["Data/plus.sim"] = data
    if opciones.get("temple_timing"):
        folder = juego/"Data/Zone2Forest"
        script = folder/"Zone2Forest.sim"
        if (juego/"Data").is_symlink() or folder.is_symlink() or script.is_symlink():
            raise ValueError(f"Unexpected link at {script}")
        recursos["Data/Zone2Forest/Welcome.sim"] = temple_timing.welcome(script.read_bytes())
    if opciones.get("throne"):
        throne.prepare(juego, lang, recursos, replacements, texture_bytes)
    if outdoors:
        nature.prepare(juego,RECURSOS,recursos,replacements,texture_bytes)
    if opciones.get("intro_cameras"):
        camera_models.prepare(juego,recursos,replacements)
    for key, name in (("menu_hd", "Menu"), ("chapter_one", "Chapter1"),
                      ("book_tabs", "Desk"), ("book_tabs", "Folio")):
        if opciones.get(key) and (key!="book_tabs" or not journal):
            suffix = "."+lang if key!="book_tabs" and lang!="en" else ""
            recursos[name+"HD.png"] = (RECURSOS / (name+suffix+".png")).read_bytes()
    if opciones.get("chapter_cards"):
        suffix = "."+lang if lang!="en" else ""
        recursos["ChapterSpread.png"] = (RECURSOS/"ChapterSpread.png").read_bytes()
        for n in range(2,7):
            recursos[f"Chapter{n}HD.png"] = (RECURSOS/f"Chapter{n}{suffix}.png").read_bytes()
    if opciones.get("travel_map"):
        for name in ("TravelForest.png","TravelCity.png","TravelDesk.png"):
            recursos[name] = (RECURSOS/name).read_bytes()
    for key, stem in (("inventory_hd", "Inventory"), ("world_icons", "World")):
        if opciones.get(key):
            folder = RECURSOS/stem.lower()
            for suffix in ("HD.png", "HD.txt", "Text.txt"):
                name = stem + suffix
                recursos[name] = (folder/name).read_bytes()
            recursos[stem+"Text.png"] = (folder/f"{stem}Text.{lang}.png").read_bytes()
    if opciones.get("hat_cursor"):
        recursos["WizardHat.png"] = (RECURSOS/"WizardHat.png").read_bytes()
    if opciones.get("loading_art"):
        for stem in ("Sky","Remastered"):
            recursos[f"{stem}HD.png"] = (RECURSOS / f"{stem}.png").read_bytes()
        if opciones.get("wide_splash"):
            recursos["LoadingWide.png"] = (RECURSOS/"LoadingWide.png").read_bytes()
        if opciones.get("publisher_emblem"):
            for name in ("EmblemSky.png","EmblemHD.png"):
                recursos[name] = (RECURSOS/name).read_bytes()
    if not journal and (opciones.get("libro") or opciones.get("history")):
        recursos["LibroHD.bmp"] = (RECURSOS / "LibroHD.bmp").read_bytes()
    if opciones["adaptador"]:
        recursos["s3dfx.dll"] = (RECURSOS / "s3dfx.dll").read_bytes()
    # The adapter presents both modes directly. Only the legacy unmodified
    # DirectDraw path needs a Wine desktop to simulate a smaller window.
    args = [] if WINDOWS else ["wine"]
    if not WINDOWS and not opciones.get("completa") and not opciones["adaptador"]:
        args.extend(["explorer", "/desktop=Simon3D," + medida])
    if os.getenv("SIMON_MANDO", "1") != "0" and (juego / "SimonMando.exe").exists():
        recursos["SimonPadPlus.exe"] = (RECURSOS / "SimonPadPlus.exe").read_bytes()
        args.append("SimonPadPlus.exe")
    generar(juego, recursos)
    escribir(juego / "SimonMod.txt", b"".join(ini))
    args.append("SimonPlus.exe")
    if hashlib.sha256(original).hexdigest() in sum(HUELLAS[::2], ()):
        args.append("-snafu")
    return args


TITULO = "Simon the Sorcerer 3D Remastered"
ARCHIVO = "Remastered.json"
# Append presets so existing book settings retain their original indices.
RESOLUCIONES = ("1280x720", "1366x768", "1600x900",
                "1920x1080", "2560x1080", "2560x1440", "3440x1440", "3840x1600",
                "3840x2160", "5120x2160", "1280x800", "1440x900", "1680x1050",
                "1920x1200", "2560x1600", "3840x2400")
PERFILES = ("auto", "xbox", "playstation", "nintendo", "generico")
FPS_LIMITS = (30, 45, 60, 100, 230, 0)
FPS_CHOICES = {str(fps) if fps else "unlimited": fps for fps in FPS_LIMITS}
CLAVES = {8: "hd", 9: "completa", 10: "guia", 11: "salir", 12: "partidas",
          14: "raton", 15: "rapido", 16: "subtitulos", 17: "libro",
          18: "esc", 19: "visible", 20: "creditos", 21: "choices",
          22: "menu_hd", 23: "pathfinding", 24: "context", 25: "skip",
          26: "book_tabs", 27: "shortcuts", 28: "compact_hints",
          29: "loading_art", 30: "credit_authors", 31: "history", 32: "fast_turn", 33: "journal", 34: "minimum_load", 35: "face_targets",
          36: "frame_limiter", 37: "hud_hd", 38: "doorways", 39: "load_silence", 40: "skip_ring",
          41: "hud_inventory", 42: "paper_tabs", 43: "hud_examine",
          44: "wide_journal", 45: "wide_splash", 46: "long_routes", 47: "flyby_door",
          48: "short_loading", 49: "altar_mask", 50: "gate_garden", 51: "run_on_click",
          52: "hat_cursor", 53: "pause_flyby", 54: "temple_walls", 55: "cross_threshold",
          56: "camera_controls", 57: "pyramid_stairs", 58: "chapter_one", 59: "publisher_emblem",
          60: "slower_boulder", 61: "eye_camera", 62: "camera_clip",
          63: "tree_floor", 64: "temple_grounds", 65: "simon_faces", 66: "simon_outfit",
          67: "tree_stairs", 68: "judas_hut", 69: "camera_peek", 70: "chapter_cards",
          71: "way_signs", 72: "chamber_es", 73: "tower_sky", 74: "village_huts",
          75: "church_walls", 76: "ravine_rock", 77: "depth_buffer", 78: "travel_map",
          79: "sprint", 80: "chakara", 81: "compact_actions", 82: "free_camera",
          83: "analog_movement", 84: "fast_booths", 85: "wall_slide", 86: "contest_poster",
          87: "smooth_routes", 88: "temple_interiors", 89: "flyby_arches",
          90: "mouse_camera", 91: "object_actions", 92: "mouse_look", 93: "eye_light",
          94: "tomb_trader", 95: "temple_summit", 96: "acre_gap",
          97: "prologue", 98: "ceremony", 99: "flames", 100: "intro_cameras",
          101: "acre_floor", 102: "fairy_guide", 103: "fairy_hints", 104: "nature",
          105: "detector_aim", 106: "chakara_sight", 107: "detector_signal", 108: "inventory_hd",
          109: "spanish_revision", 110: "intro_edit", 111: "fairy_hd", 112: "world_icons",
          113: "pickup_flight", 114: "temple_timing", 115: "throne"}
INICIAL = {**dict.fromkeys(CLAVES.values(), False), "resolucion": "1280x720",
           "perfil": "auto", "silencio": False, "fps": False, "fps_limit": 60,
           "subtitle_size": "large", "subtitle_background": "dark", "hd_textures": True}


def validar_opciones(datos):
    if not isinstance(datos, dict) or set(datos) - set(INICIAL) - {"mando"}:
        raise ValueError(f"Preserved unrecognized file {ARCHIVO}")
    conf = {**INICIAL, **datos}
    # Upgrade installed editions without enabling new mods on a bare installation.
    if datos.get("journal"):
        for number,key in CLAVES.items():
            if number >= 36 and key not in datos and not (key=="short_loading" and conf["silencio"]):
                conf[key] = True
    legacy_pad = conf.pop("mando", True)
    if type(legacy_pad) is not bool or any(type(conf[k]) is not type(v) for k, v in INICIAL.items()):
        raise ValueError("Invalid settings format")
    # Older books saved a gamepad preference and used mod 014 as the mouse
    # switch. Retire both preferences, keeping 014 reversible for mod builds.
    if conf["journal"] and ("mando" in datos or "raton" not in datos):
        conf["raton"] = True
    validar(conf["resolucion"])
    if conf["perfil"] not in PERFILES:
        raise ValueError("Unknown controller layout")
    for key in ("subtitle_size", "subtitle_background", "fps_limit"):
        if conf[key] not in LISTAS[key]:
            raise ValueError(f"Unknown value for {key}")
    return conf


def leer(juego):
    ruta = juego / ARCHIVO
    return validar_opciones(json.loads(ruta.read_text())) if ruta.exists() else INICIAL.copy()


def opciones(juego, cfg):
    cfg = validar_opciones(cfg)
    ruta = juego / ARCHIVO
    leer(juego)
    if cfg == INICIAL:
        ruta.unlink(missing_ok=True)
    else:
        escribir(ruta, (json.dumps(cfg, indent=2, ensure_ascii=False) + "\n").encode())


def instalar(juego, numero, accion, medida=None, perfil=None):
    if numero not in CLAVES:
        raise ValueError(f"Unknown or retired mod {numero:03}")
    if not (juego / "Simon3D.exe").is_file():
        raise ValueError("Game not found")
    conf = leer(juego)
    clave = CLAVES[numero]
    if accion != "estado":
        conf[clave] = accion == "aplicar"
        if numero == 48 and conf[clave]:
            conf["silencio"] = False
        if numero == 8 and medida:
            conf["resolucion"] = validar(medida)
        if numero == 10 and perfil:
            conf["perfil"] = perfil
        if accion == "aplicar":
            integrar(juego)
        opciones(juego, conf)
    print(f"Mod {numero:03} ·", "enabled" if conf[clave] else "disabled")


def integrar(juego):
    if WINDOWS:
        return
    from lanzador import EXTENSION
    if EXTENSION not in (juego / "Jugar.sh").read_bytes():
        runpy.run_path(str(MODS / "007_resolucion.py"))["ejecutar"](juego, "aplicar")


def cli(numero):
    parser = argparse.ArgumentParser(description=f"{TITULO} · Mod {numero:03}")
    parser.add_argument("accion", choices=("aplicar", "estado", "revertir"))
    parser.add_argument("--juego", type=Path, default=JUEGO)
    if numero == 8:
        parser.add_argument("--resolucion")
    if numero == 10:
        parser.add_argument("--perfil", choices=PERFILES)
    a = parser.parse_args()
    try:
        instalar(a.juego.resolve(), numero, a.accion, getattr(a, "resolucion", None),
                 getattr(a, "perfil", None))
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error · {error}\n")



# Keep libro.h's field order, including reserved offsets 4 and 5 for the
# former mouse and gamepad switches. The DLL writes only changed fields.
PAGINAS = ("resolucion", "completa", "subtitulos", "guia", None, None, "perfil",
           "partidas", "intro", "carga", "rapido", "visible", "esc", "salir",
           "subtitle_size", "subtitle_background", "creditos", "fps", "fps_limit", "run_on_click",
           "camera_controls", "hd_textures")
LISTAS = {"resolucion": RESOLUCIONES, "perfil": PERFILES,
          "fps_limit": FPS_LIMITS,
          "subtitle_size": ("medium", "large", "extra"),
          "subtitle_background": ("off", "light", "dark", "solid"),
          "intro": ("directo", "templo", "original"),
          "carga": ("capitulo", "silencio", "original", "vaso", "corto")}
PENDIENTES = "LibroRemastered.ini"


def codificar_libro(juego, cfg):
    from configurar import detectar
    _, escena, carga = detectar(juego)
    datos = {**cfg, "intro": escena, "carga": carga}
    resultado = []
    for k in PAGINAS:
        if k is None:
            resultado.append(1)
        elif k in LISTAS:
            resultado.append(LISTAS[k].index(datos[k]) if datos[k] in LISTAS[k] else 0)
        else:
            resultado.append(int(datos[k]))
    # One hex digit per option keeps all older offsets and values intact.
    return "".join(format(v,"X") for v in resultado)


def importar_libro(juego):
    ruta = juego / PENDIENTES
    if not ruta.exists():
        return
    from configurar import detectar, guardar
    if ruta.is_symlink():
        raise ValueError(f"Preserved symbolic link {ruta}")
    texto = ruta.read_text(encoding="ascii").strip()
    if (len(texto) not in (14, 18, 19, 20, 21, len(PAGINAS))
            or not re.fullmatch(r"[0-9A-F-][0-9-]+", texto)):
        raise ValueError("Invalid book settings")
    cfg, escena, carga = detectar(juego)
    extras = {"intro": escena, "carga": carga}
    for k, v in zip(PAGINAS, texto):
        if v == "-" or k is None:
            continue
        valores = LISTAS.get(k, (False, True))
        index = int(v,16)
        if index >= len(valores):
            raise ValueError(f"Invalid book value for {k}")
        if k in extras:
            extras[k] = valores[index]
        else:
            cfg[k] = valores[index]
            if k == "resolucion":
                cfg["hd"] = True
    guardar(juego, cfg, extras["intro"], extras["carga"])
    ruta.unlink()


@contextlib.contextmanager
def virtual_mode(resolution):
    r"""Offer nonstandard modes to Wine 10 in Simon's virtual desktop.

    Wine's virtual source reads Desktops\Default when building the mode
    table. /desktop= alone can otherwise silently use the physical mode.
    Keep an existing preference, including edits made while playing.
    """
    standard=("640x480","800x600","1024x768","1280x720","1366x768",
              "1600x900","1920x1080","2560x1440","3840x2160")
    prefix=os.environ.get("WINEPREFIX")
    if resolution in standard or not prefix or Path(prefix).name!="wine":
        yield False
        return
    key=r"HKCU\Software\Wine\Explorer\Desktops"

    def read():
        result=subprocess.run(["wine","reg","query",key,"/v","Default"],capture_output=True)
        if result.returncode==1:
            return ""
        found=re.search(rb"\bDefault\s+REG_SZ\s+(\d+x\d+)\s*$",result.stdout)
        return found[1].decode("ascii") if found else None

    def change(value):
        args=(["add",key,"/v","Default","/t","REG_SZ","/d",value,"/f"] if value else
              ["delete",key,"/v","Default","/f"])
        subprocess.run(["wine","reg",*args],check=True,stdout=subprocess.DEVNULL)

    previous=read()
    update=previous is not None and previous!=resolution
    if update:
        change(resolution)
    try:
        yield update
    finally:
        if update and read()==resolution:
            change(previous)


def session_config(juego):
    """Keep command-line overrides out of the saved settings."""
    cfg = leer(juego)
    if "SIMON_WINDOW_OVERRIDE" in os.environ:
        size = os.environ["SIMON_WINDOW_OVERRIDE"]
        if size == "saved":
            size = cfg["resolucion"]
        cfg.update(hd=True, completa=False, resolucion=validar(size))
    if "SIMON_LIMIT_OVERRIDE" in os.environ:
        value = os.environ["SIMON_LIMIT_OVERRIDE"]
        if value not in FPS_CHOICES:
            raise ValueError("Invalid frame rate limit")
        cfg.update(frame_limiter=True, fps_limit=FPS_CHOICES[value])
    if os.getenv("SIMON_FPS") == "1":
        cfg["fps"] = True
    return cfg


def display_mode(cfg, original, preview=False):
    """Resolve the same display mode for launch and --status without saving it."""
    if preview:
        return "1920x1080", False, None
    if not cfg["completa"]:
        return cfg["resolucion"] if cfg["hd"] else original, False, None
    native = monitor()
    if native:
        try:
            return validar(native), True, None
        except ValueError:
            reason = f"Full screen is unavailable at {native}."
    else:
        reason = "The desktop resolution could not be detected."
    # The window adapter scales to the work area, even on a smaller display.
    size = cfg["resolucion"]
    notice = f"{reason} Using a {size} window for this session."
    if cfg["libro"] or cfg["journal"]:
        notice += " Press F2 to change display settings."
    return size, False, notice


def lanzar(juego, original, prueba=False):
    importar_libro(juego)
    cfg = session_config(juego)
    if prueba and not (juego / ARCHIVO).exists():
        cfg.update(dict.fromkeys(CLAVES.values(), True))
    medida, fullscreen, notice = display_mode(cfg, original, prueba)
    if prueba or notice:
        cfg.update(hd=True, completa=fullscreen, resolucion=medida)
    if notice:
        print(notice, file=sys.stderr, flush=True)
    # Runtime defaults leave the stored preferences and mod switches reversible.
    if cfg["journal"]:
        cfg.update(book_tabs=True, shortcuts=True)
    if cfg["shortcuts"]:
        cfg.update(rapido=True, visible=True, salir=True, esc=True, creditos=True)
    if cfg["book_tabs"] or cfg["menu_hd"]:
        cfg["libro"] = True
    cfg["adaptador"] = any(cfg[k] for k in ("hd", "completa", "guia", "raton", "libro",
                                            "visible", "esc", "subtitulos", "choices",
                                            "skip", "context", "pathfinding", "shortcuts", "compact_hints", "loading_art", "credit_authors", "history", "fast_turn", "journal", "minimum_load", "face_targets", "doorways", "hud_hd", "frame_limiter", "fps"))
    if cfg["load_silence"] and cfg["silencio"]:
        cfg["adaptador"] = True
    os.environ.setdefault("SIMON_FPS",str(int(cfg["fps"] and "DXVK_HUD" not in os.environ)))
    os.environ["SIMON_FPS_INDEX"] = str(FPS_LIMITS.index(cfg["fps_limit"]))
    active = scene_options(cfg)
    args = preparar(juego, medida, active)
    os.environ["SIMON_WINDOW_SIZE"] = "" if cfg["completa"] else medida
    os.environ["SIMON_LANGUAGE"] = str(LANGUAGES.index(language(juego)))
    os.environ.update(SIMON_GUIA=str(int(cfg["guia"])), SIMON_RATON=str(int(cfg["raton"])),
                      SIMON_PERFIL=str(PERFILES.index(cfg["perfil"])),
                      SIMON_PAD=str(int("SimonPadPlus.exe" in args)))
    for clave in ("esc", "visible", "subtitulos", "libro", "choices", "menu_hd",
                  "pathfinding", "context", "skip", "book_tabs", "shortcuts", "compact_hints", "loading_art", "credit_authors", "history", "fast_turn", "journal", "minimum_load", "face_targets", "doorways", "hud_hd", "frame_limiter", "skip_ring",
                  "hud_inventory", "paper_tabs", "hud_examine", "wide_journal", "wide_splash", "long_routes",
                  "run_on_click", "altar_mask", "hat_cursor", "pause_flyby", "temple_walls", "cross_threshold",
                  "camera_controls", "chapter_one", "publisher_emblem", "slower_boulder", "eye_camera",
                  "camera_clip", "tree_floor", "temple_grounds", "simon_faces", "simon_outfit",
                  "tree_stairs", "judas_hut", "camera_peek", "chapter_cards", "way_signs", "village_huts",
                  "ravine_rock", "depth_buffer", "travel_map", "sprint", "chakara", "compact_actions",
                  "free_camera", "analog_movement", "fast_booths", "wall_slide", "contest_poster",
                  "smooth_routes", "temple_interiors", "flyby_arches", "mouse_camera", "object_actions",
                  "mouse_look", "eye_light", "tomb_trader", "temple_summit", "acre_gap", "acre_floor", "flames",
                  "intro_cameras", "fairy_guide", "fairy_hints", "nature", "detector_aim", "chakara_sight",
                  "detector_signal", "inventory_hd", "spanish_revision", "intro_edit", "fairy_hd", "world_icons",
                  "pickup_flight", "temple_timing", "throne"):
        os.environ["SIMON_"+clave.upper()] = str(int(active[clave]))
    os.environ["SIMON_CHAMBER_ES"] = str(int(active["chamber_es"] and language(juego)=="es"))
    os.environ["SIMON_LOAD_SILENCE"] = str(int(cfg["load_silence"] and cfg["silencio"]))
    for key in ("subtitle_size", "subtitle_background"):
        os.environ["SIMON_"+key.upper()] = str(LISTAS[key].index(cfg[key]))
    if cfg["libro"]:
        os.environ["SIMON_PAGINAS"] = codificar_libro(juego, cfg)
    if WINDOWS:
        # CreateProcess resolves argv[0] before entering cwd on Windows.
        # The controller helper waits for SimonPlus before returning.
        code = subprocess.call([str(juego/args[0]), *args[1:]], cwd=juego)
        if cfg["libro"]:
            importar_libro(juego)
        if code:
            raise SystemExit(code)
        return
    from steam_runtime import command
    virtual = args[:2] == ["wine", "explorer"]
    args = command(juego,args)
    if cfg["frame_limiter"]:
        # The GOG shell shortcut still supplies the original 002 default.
        # DirectDraw swaps are now paced by the adapter on both renderers.
        if not (juego/".steam-edition.json").is_file() and os.getenv("DXVK_CONFIG") == "d3d9.presentInterval = 0; d3d9.maxFrameRate = 60":
            os.environ["DXVK_CONFIG"] = "d3d9.presentInterval = 0; d3d9.maxFrameRate = 0"
        if "ddraw=n" not in os.getenv("WINEDLLOVERRIDES","").lower():
            os.environ.setdefault("vblank_mode","0")
        print("FPS limit ·",cfg["fps_limit"] or "Unlimited",flush=True)
    if "ddraw=n" in os.environ.get("WINEDLLOVERRIDES","").lower():
        # Mesa 26.2 exposes VK_EXT_present_timing to D7VK. The Wine 10
        # bridge asserts at the first flip. Scope this to the game and honor
        # an explicit user override, including other DXVK settings.
        dxvk = os.getenv("DXVK_CONFIG", "").strip()
        if not re.search(r"(?:^|[;\n])\s*dxvk\.enablePresentTiming\s*=", dxvk):
            os.environ["DXVK_CONFIG"] = (dxvk+"; " if dxvk else "")+"dxvk.enablePresentTiming = False"
    desktop = virtual_mode(medida) if virtual else contextlib.nullcontext(False)
    with desktop as restore_mode:
        if not cfg["libro"] and not restore_mode:
            os.chdir(juego)
            os.execvp(args[0], args)
            return
        codigo = subprocess.call(args, cwd=juego)
    if cfg["libro"]:
        importar_libro(juego)
    if codigo:
        raise SystemExit(codigo)


if __name__ == "__main__":
    try:
        lanzar(Path.cwd(), sys.argv[1], "--jugar" not in sys.argv)
    except (OSError, ValueError) as error:
        sys.exit(f"{TITULO} · {error}")
