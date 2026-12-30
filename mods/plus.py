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

from localization import LANGUAGES, translator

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
        datos = subprocess.check_output(["xrandr", "--current"], text=True, timeout=3)
        medidas = re.findall(r" connected (primary )?(\d+x\d+)[+-]", datos)
        return max(medidas)[1] if medidas else "1920x1080"
    except (OSError, subprocess.SubprocessError):
        return "1920x1080"


def validar(medida):
    if re.fullmatch(r"[1-9]\d{2,3}x[1-9]\d{2,3}", medida):
        x, y = map(int, medida.split("x"))
        if 640 <= x <= 5120 and 480 <= y <= 2160 and 1.32 <= x/y <= 2.45:
            return medida
    raise ValueError(f"Unsupported resolution · {medida}")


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


def movement_input(exe):
    """Offer the adapter the movement keys in the game's local input buffer.

    Only the normal movement branch reaches this site, after the look,
    dialogue and menu paths. The BSS callback starts at zero and the
    stock instruction still runs when the adapter is absent or disabled.
    """
    site,pos=0x2c7b1,0x1b9fc0
    original=bytes.fromhex("8b 85 2c 07 00 00")
    invoke=bytes.fromhex(
        "60 8d 84 24 b4 00 00 00 "   # keyboard state at original ESP+0x90
        "55 50 ff 15 6c 04 69 00 61") # stdcall(keys, this)
    code=bytes.fromhex("83 3d 6c 04 69 00 00 74")+bytes([len(invoke)])+invoke+original+b"\xc3"
    end=pos+len(code)
    if (struct.unpack_from("<I",exe,0x278)[0] not in (0xc7460,0xc7461,0xc746c)
            or exe[site:site+6]!=original or end>0x1ba000 or any(exe[pos:end])):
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
    if opciones.get("camera_controls") or opciones.get("libro") or opciones.get("journal") or opciones.get("sprint"):
        movement_input(exe)
    if opciones.get("chapter_one") or opciones.get("chapter_cards"):
        chapter_progress(exe)
    if (opciones.get("camera_clip") or opciones.get("camera_peek")
            or opciones.get("chakara")) and opciones["adaptador"]:
        camera_clipping(exe)
    if opciones.get("travel_map") and opciones["adaptador"]:
        travel_input(exe)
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
    if b"robotnick" not in old:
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
     "PyramidStair",1024,512,0),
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

def directions(maps, lang):
    if lang not in LANGUAGES:
        raise ValueError("Unsupported signpost language")
    return tuple((w,h,sha,src+"."+lang if src in ("Ways","Welcome") else src,a,b,i)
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


def model_textures(source, textures, repeats=None):
    """Replace only the selected RGB or RGBA arrays. Links, materials, UVs and
    animation keys in this NIF version use object IDs, not byte offsets."""
    if not textures:
        return source
    if not source.startswith(b"NetImmerse File Format, Version 2.3\n"):
        raise ValueError("Unexpected scene model format")
    wanted={(w,h,sha):(name,a,b,i) for w,h,sha,name,a,b,i in textures}
    copies={**FRAME_COPIES, **(repeats or {})}
    sizes={(w,h) for w,h,_ in wanted}
    files={}
    found={}
    ranges=[]
    for record in re.finditer(rb"\x0e\0\0\0NiRawImageData",source):
        begin=record.end()+4
        if begin+20>len(source):
            raise ValueError("Truncated model texture")
        flags,links,w,h,kind=struct.unpack_from("<5I",source,begin)
        if flags or links or kind not in (1,2) or (w,h) not in sizes:
            continue
        end=begin+20+w*h*(kind+2)
        key=(w,h,hashlib.sha256(source[begin+20:end]).hexdigest())
        if key in wanted:
            found[key]=found.get(key,0)+1
            if found[key]>copies.get(key[2],1):
                raise ValueError("Duplicate model texture")
            ranges.append((begin+8,end,key,kind))
    if any(found.get(key)!=copies.get(key[2],1) for key in wanted):
        raise ValueError("Unrecognized model textures")
    output=[]
    src=memoryview(source)
    last=0
    for begin,end,key,kind in ranges:
        if begin<last:
            raise ValueError("Overlapping model textures")
        name,w,h,i=wanted[key]
        size=w*h*(kind+2)
        if name not in files:
            suffix=".rgba" if kind==2 else ".rgb"
            raw=(RECURSOS/(name+suffix)).read_bytes()
            if len(raw)!=size*sum(item[3]==name for item in textures):
                raise ValueError(f"Invalid texture size in {name}")
            files[name]=memoryview(raw)
        output.extend((src[last:begin],struct.pack("<3I",w,h,kind),files[name][i*size:(i+1)*size]))
        last=end
    output.append(src[last:])
    return b"".join(output)


def opening_files(juego, lang, data, authors, quick, door=False, garden=False, pyramid=False,
                  signs=False, mountains=False, church=False, ravine=False):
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
    textures=(GATE if door else ())+(GARDEN if garden else ())+(PYRAMID if pyramid else ())
    if signs:
        textures+=directions(INTRO_SIGNS,lang)
    if mountains:
        textures+=TOWER_SKY
    if church:
        textures+=CHURCH
    if ravine:
        textures+=RAVINE
    files={"Data/Openingfolio/Openingfolio.sim":script,
           "Data/Openingfolio/openfly.nif":model_textures(flyby,textures)}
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
                  "way_signs", "chamber_es", "tower_sky", "village_huts", "church_walls", "ravine_rock")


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
    opening_enabled = authors or quick or door or garden or pyramid or signs or mountains or church or ravine
    custom_data = cargar or journal or opening_enabled
    temple = ALTAR if opciones.get("altar_mask") else ()
    for w,h,sha,src,a,b,i in TEMPLE_WALLS:
        spanish = src=="Sanctum" and lang=="es" and opciones.get("chamber_es")
        if spanish or opciones.get("temple_walls"):
            temple+=((w,h,sha,"Sanctum.es" if spanish else src,a,b,i),)
    grounds = (TREE_FLOOR if opciones.get("tree_floor") else ()) + (
        TEMPLE_GROUNDS if opciones.get("temple_grounds") else ())
    if opciones.get("tree_stairs"):
        grounds += TREE_STAIRS
    if opciones.get("judas_hut"):
        grounds += JUDAS_HUT
    if opciones.get("village_huts"):
        grounds += VILLAGE_HUTS
    lower = ()
    if signs:
        grounds += directions(FOREST_SIGNS,lang)
        lower = directions(FOREST_SIGNS+WELCOME,lang)
    upper = ()
    if ravine:
        upper = RAVINE
        lower += RAVINE[:4]
        grounds += RAVINE[1:3]
    simon = (SIMON_FACES if opciones.get("simon_faces") else ()) + (
        SIMON_OUTFIT if opciones.get("simon_outfit") else ())
    if (temple or grounds or simon or opciones.get("camera_controls") or opciones.get("chapter_one")
            or opciones.get("chapter_cards") or opciones.get("depth_buffer") or opciones.get("travel_map")
            or opciones.get("sprint") or opciones.get("chakara") or opciones.get("compact_actions")
            or opciones.get("slower_boulder") or opciones.get("eye_camera")
            or opciones.get("camera_clip") or opciones.get("camera_peek")):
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
    for folder, source, target, textures in (
            ("Data","simon.nif","simonHD.nif",simon),
            ("Data/Zone2Forest","Z2LOWERLAND.NIF","lowerHD.nif",lower),
            ("Data/Zone2Forest","Z2UPPERLAND.NIF","upperHD.nif",upper),
            ("Data/Z1Temple","tomb.nif","altarHD.nif",temple),
            ("Data/Zone2Forest","Z2SUB2TEMPLEGROUNDS.nif","groundsHD.nif",grounds)):
        if not textures:
            continue
        model = juego/folder/source
        if (juego/"Data").is_symlink() or model.parent.is_symlink() or model.is_symlink():
            raise ValueError(f"Unexpected link in {model}")
        repeats = LOWER_COPIES if target=="lowerHD.nif" else None
        recursos[f"{folder}/{target}"] = model_textures(model.read_bytes(),textures,repeats)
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
            if opciones.get("wide_journal"):
                recursos["JournalWide.png"] = (RECURSOS/"JournalWide.png").read_bytes()
        if opening_enabled:
            data, opening = opening_files(juego, lang, data, authors, quick, door, garden, pyramid,
                                          signs, mountains, church, ravine)
            recursos.update(opening)
        recursos["Data/plus.sim"] = data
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
    args = [] if WINDOWS else ["wine", "explorer", "/desktop=Simon3D," + medida]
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
RESOLUCIONES = ("1280x720", "1366x768", "1600x900",
                "1920x1080", "2560x1080", "2560x1440", "3440x1440", "3840x1600",
                "3840x2160", "5120x2160")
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
          79: "sprint", 80: "chakara", 81: "compact_actions"}
INICIAL = {**dict.fromkeys(CLAVES.values(), False), "resolucion": "1280x720",
           "perfil": "auto", "silencio": False, "mando": True, "fps": False, "fps_limit": 60,
           "subtitle_size": "large", "subtitle_background": "dark", "hd_textures": True}
ACCESO = b'''#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
exec python3 -B ../mods/013_configurador.py abrir --juego "$PWD"
'''


def validar_opciones(datos):
    if not isinstance(datos, dict) or set(datos) - set(INICIAL):
        raise ValueError(f"Preserved unrecognized file {ARCHIVO}")
    conf = {**INICIAL, **datos}
    # Upgrade installed editions without enabling new mods on a bare installation.
    if datos.get("journal"):
        for number,key in CLAVES.items():
            if number >= 36 and key not in datos and not (key=="short_loading" and conf["silencio"]):
                conf[key] = True
    if any(type(conf[k]) is not type(v) for k, v in INICIAL.items()):
        raise ValueError("Invalid settings format")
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


def shortcuts(juego, numero, accion):
    """Keep earlier launcher names working alongside the English shortcuts."""
    if WINDOWS:
        return
    targets = {8: {"Play.sh": "Jugar.sh", "Preview-HD.sh": "Probar-HD.sh"},
               13: {"Settings.sh": "Configurar.sh"}}
    for name, target in targets.get(numero, {}).items():
        link = juego / name
        if link.is_symlink() and os.readlink(link) == target:
            if accion == "revertir":
                link.unlink()
        elif accion == "aplicar" and not link.exists() and not link.is_symlink():
            link.symlink_to(target)


def instalar(juego, numero, accion, medida=None, perfil=None):
    if not (juego / "Simon3D.exe").is_file():
        raise ValueError("Game not found")
    if numero == 8 and accion != "estado" and not WINDOWS:
        enlace = juego / "Probar-HD.sh"
        contenido = (RECURSOS / "Probar-HD.sh").read_bytes()
        if enlace.is_symlink() or (enlace.exists() and enlace.read_bytes() != contenido):
            raise ValueError(f"Preserved custom launcher {enlace}")
        if medida:
            validar(medida)
        if accion == "aplicar":
            escribir(enlace, contenido)
            enlace.chmod(0o755)
        else:
            enlace.unlink(missing_ok=True)
    if numero == 13:
        ruta = juego / "Configurar.sh"
        if ruta.is_symlink() or (ruta.exists() and ruta.read_bytes() != ACCESO):
            raise ValueError(f"Preserved custom launcher {ruta}")
        if accion == "aplicar":
            escribir(ruta, ACCESO)
            ruta.chmod(0o755)
        elif accion == "revertir":
            ruta.unlink(missing_ok=True)
        activo = ruta.exists()
    else:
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
        activo = conf[clave]
    shortcuts(juego, numero, accion)
    print(f"Mod {numero:03} ·", "enabled" if activo else "disabled")


def integrar(juego):
    if WINDOWS:
        return
    from lanzador import EXTENSION
    if EXTENSION not in (juego / "Jugar.sh").read_bytes():
        runpy.run_path(str(MODS / "007_resolucion.py"))["ejecutar"](juego, "aplicar")


def cli(numero):
    parser = argparse.ArgumentParser(description=f"{TITULO} · Mod {numero:03}")
    acciones = ["aplicar", "estado", "revertir"]
    if numero == 13:
        acciones.append("abrir")
    parser.add_argument("accion", choices=acciones, nargs="?" if numero == 13 else None,
                        default="abrir" if numero == 13 else None)
    parser.add_argument("--juego", type=Path, default=JUEGO)
    if numero == 8:
        parser.add_argument("--resolucion")
    if numero == 10:
        parser.add_argument("--perfil", choices=PERFILES)
    a = parser.parse_args()
    try:
        if a.accion == "abrir":
            from configurar import ventana
            ventana(a.juego.resolve())
        else:
            instalar(a.juego.resolve(), numero, a.accion, getattr(a, "resolucion", None),
                     getattr(a, "perfil", None))
    except (OSError, ValueError, ImportError) as error:
        parser.exit(1, f"Error · {error}\n")



# Mismo orden que las dos páginas de libro.h. La DLL escribe exclusivamente
# los cambios realizados. Python aplica los ajustes de instalación al salir.
PAGINAS = ("resolucion", "completa", "subtitulos", "guia", "raton", "mando", "perfil",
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
        if k in LISTAS:
            resultado.append(LISTAS[k].index(datos[k]) if datos[k] in LISTAS[k] else 0)
        else:
            resultado.append(int(datos[k]))
    return "".join(map(str, resultado))


def importar_libro(juego):
    ruta = juego / PENDIENTES
    if not ruta.exists():
        return
    from configurar import detectar, guardar
    if ruta.is_symlink():
        raise ValueError(f"Preserved symbolic link {ruta}")
    texto = ruta.read_text(encoding="ascii").strip()
    if len(texto) not in (14, 18, 19, 20, 21, len(PAGINAS)) or not re.fullmatch(r"[0-9-]+", texto):
        raise ValueError("Invalid book settings")
    cfg, escena, carga = detectar(juego)
    extras = {"intro": escena, "carga": carga}
    for k, v in zip(PAGINAS, texto):
        if v == "-":
            continue
        valores = LISTAS.get(k, (False, True))
        if int(v) >= len(valores):
            raise ValueError(f"Invalid book value for {k}")
        if k in extras:
            extras[k] = valores[int(v)]
        else:
            cfg[k] = valores[int(v)]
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
    if "SIMON_LIMIT_OVERRIDE" in os.environ:
        value = os.environ["SIMON_LIMIT_OVERRIDE"]
        if value not in FPS_CHOICES:
            raise ValueError("Invalid frame rate limit")
        cfg.update(frame_limiter=True, fps_limit=FPS_CHOICES[value])
    if os.getenv("SIMON_FPS") == "1":
        cfg["fps"] = True
    return cfg


def lanzar(juego, original, prueba=False):
    importar_libro(juego)
    cfg = session_config(juego)
    if prueba:
        if not (juego / ARCHIVO).exists():
            cfg.update(dict.fromkeys(CLAVES.values(), True))
        cfg.update(hd=True, completa=False, resolucion="1920x1080")
    medida = monitor() if cfg["completa"] else cfg["resolucion"] if cfg["hd"] else original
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
    if not cfg["mando"]:
        os.environ["SIMON_MANDO"] = "0"
    os.environ.setdefault("SIMON_FPS",str(int(cfg["fps"] and "DXVK_HUD" not in os.environ)))
    os.environ["SIMON_FPS_INDEX"] = str(FPS_LIMITS.index(cfg["fps_limit"]))
    active = scene_options(cfg)
    args = preparar(juego, medida, active)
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
                  "ravine_rock", "depth_buffer", "travel_map", "sprint", "chakara", "compact_actions"):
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
    with virtual_mode(medida) as restore_mode:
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
