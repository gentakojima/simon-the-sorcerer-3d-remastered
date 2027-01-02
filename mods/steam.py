#!/usr/bin/env python3
"""Install and run a private Remastered copy from Steam or an English GOG installation."""
from __future__ import annotations
import argparse
import contextlib
import hashlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

if __name__ == "__main__":
    if sys.version_info < (3, 10):
        sys.exit("Install Python 3.10 or later to run Simon the Sorcerer 3D Remastered.")
    # The optional Windows embeddable interpreter omits the script directory.
    sys.path.insert(0, str(Path(__file__).resolve().parent))

import configurar
import plus

WINDOWS = os.name == "nt"
APP = "1417950"
DEPOTS = {name:(str(1417951+i),lang) for i,(name,lang) in enumerate(zip(
    ("english","german","french","italian","spanish","polish","russian"),plus.LANGUAGES))}
BASE = plus.MODS.parent / plus.TITULO
MARKER = ".steam-edition.json"
GOG_MARKER = ".gog-edition.json"
GOG_DATA = "146bd80aa2ae32772c792fd67b749807463164ad81da05e35a2203a8b44dcb63"
FOLDERS = ("Data","Faces","Fades","Icons","Music","Redist","SFX","Voice")
FILES = ("Simon3D.exe","Glu32.dll","Mss32.dll","Opengl32.dll","Qmixmss.dll",
         "Sound1.wav","Sound2.wav","Sound3.wav","settings.txt")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def windows_roots():
    import winreg
    for hive, key, value in (
            (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
            (winreg.HKEY_LOCAL_MACHINE, r"Software\WOW6432Node\Valve\Steam", "InstallPath"),
            (winreg.HKEY_LOCAL_MACHINE, r"Software\Valve\Steam", "InstallPath")):
        try:
            with winreg.OpenKey(hive, key) as handle:
                root, _ = winreg.QueryValueEx(handle, value)
                if root:
                    yield Path(root)
        except OSError:
            continue
    for key in ("ProgramFiles(x86)", "ProgramFiles"):
        if os.getenv(key):
            yield Path(os.environ[key]) / "Steam"


def manifest():
    home = Path.home()
    if os.getenv("SIMON_STEAM_APPS"):
        paths = [Path(os.environ["SIMON_STEAM_APPS"]).expanduser().parent]
    elif os.getenv("SIMON_STEAM_HOME"):
        paths = [Path(os.environ["SIMON_STEAM_HOME"]).expanduser()]
    elif WINDOWS:
        paths = list(dict.fromkeys(windows_roots()))
    else:
        paths = [home/sub for sub in (".local/share/Steam", ".steam/steam",
            ".var/app/com.valvesoftware.Steam/data/Steam", "snap/steam/common/.local/share/Steam")]
    for folder in paths.copy():
        vdf = folder/"steamapps/libraryfolders.vdf"
        if vdf.is_file():
            paths.extend(Path(p.replace("\\\\","\\")) for p in re.findall(
                r'"path"\s+"([^"]+)"', vdf.read_text(encoding="utf-8-sig"), re.I))
    for folder in paths:
        path = folder / ("steamapps/appmanifest_"+APP+".acf")
        if path.is_file():
            return path.resolve()
    raise ValueError("Steam app 1417950 is not installed")


def current(path):
    contents = path.read_text(encoding="utf-8-sig")
    def field(name, text=contents):
        match = re.search(r'"'+name+r'"\s+"([^"]+)"', text, re.I)
        return match[1] if match else ""
    if field("appid")!=APP or field("installdir")!="SimonTheSorcerer3D":
        raise ValueError("Unexpected Steam game folder")
    if field("StateFlags")!="4":
        return None
    languages = re.findall(r'"language"\s+"([^"]+)"',contents)
    if len(set(languages))>1:
        return None
    name = languages[0] if languages else "english"
    if name not in DEPOTS:
        raise ValueError("Unsupported Steam language "+name)
    depot,lang = DEPOTS[name]
    # A queued language can also appear in StagedDepots. Only the
    # installed set is safe to copy, including when a download was paused.
    installed = re.search(r'"InstalledDepots"\s*\{((?:[^{}]|\{[^{}]*\})*)\}',contents,re.I)
    if not installed:
        return None
    match = re.search('"'+depot+r'"\s*\{([^}]+)\}',installed[1])
    if not match or not field("manifest",match[1]):
        return None
    source = path.parent/"common"/field("installdir")
    if not (source/"Simon3D.exe").is_file(): return None
    return source,dict(app=APP,language=lang,depot=depot,manifest=field("manifest",match[1]),
                       build=field("buildid"),data=digest(source/"Data/Data.sim"))


def ready(timeout=120):
    path = manifest()
    for i in range(timeout+1):
        try:
            edition = current(path)
        except FileNotFoundError:
            edition = None
        if edition: return edition
        if not i: print("Waiting for Steam to finish updating Simon 3D…", flush=True)
        if i<timeout: time.sleep(1)
    raise ValueError("Steam has not finished updating the game. Please try again when it is ready.")


def game_for(info):
    key = "gog" if info.get("app") == "gog" else info["language"]
    return BASE/"versions"/key/"Game"


def gog_edition(path):
    """Use a supplied installation once. A later launch needs only the local copy."""
    info = dict(app="gog", language="en", data=GOG_DATA)
    if not path:
        if not (game_for(info)/GOG_MARKER).is_file():
            raise ValueError('Drag the installed game folder onto gog.cmd or specify its path after --gog on first use')
        return None, info
    source = Path(path).expanduser().resolve()
    if not (source/"Simon3D.exe").is_file() or not (source/"Data/Data.sim").is_file():
        raise ValueError("Choose the installed GOG folder containing Simon3D.exe and Data")
    if digest(source/"Simon3D.exe") != plus.HUELLAS[0][0] or digest(source/"Data/Data.sim") != GOG_DATA:
        raise ValueError("The installer needs an unmodified English GOG installation")
    return source, info


def ignore(folder, names):
    return [n for n in names if n.lower().startswith("simonsavegame") or
            n.lower() in ("steam_autocloud.vdf","savegames.txt","plus.sim","capitulo.mp3",
                          "openingfolio","altarhd.nif","groundshd.nif","simonhd.nif","lowerhd.nif","upperhd.nif",
                          "vendorhd.nif","ringerhd.nif","fairyhd.nif","tombfairyhd.nif","s3dshort.mp3","silence.mp3",
                          "openingstory","cameramoves","naturehd","candlehd.nif","carnivalhd.nif","firehd.nif",
                          "cityhd.nif","fadehd.nif","camphd.nif")]


def build(source, info, folder):
    gog = info["app"] == "gog"
    if digest(source/"Simon3D.exe") != plus.HUELLAS[0 if gog else 2][0]:
        raise ValueError("Unrecognized executable. Your installation was left intact.")
    lang = info["language"]
    if lang in ("en","es") and plus.DATA_HASHES.get(info["data"])!=lang:
        raise ValueError("The game data does not match the selected language")
    game=folder/"Game"
    game.mkdir()
    if not WINDOWS:
        (folder/"mods").symlink_to(os.path.relpath(plus.MODS,game_for(info).parent),target_is_directory=True)
    for name in FILES:
        src = source/name
        if gog and name == "settings.txt" and not src.is_file():
            # Offline installers extracted with innoextract keep the template here.
            src = source/"__support/app"/name
        shutil.copyfile(src,game/name)
    for name in FOLDERS:
        try:
            shutil.copytree(source/name,game/name,ignore=ignore,copy_function=shutil.copyfile)
        except shutil.Error as error:
            # A full volume can produce thousands of copy errors at once.
            failures=error.args[0]
            if not isinstance(failures,list) or not failures:
                raise
            src,_,reason=failures[0]
            raise OSError(f"Could not copy {src} ({reason}). {len(failures)} copy errors. "
                          "Check free space and folder permissions, then run the launcher again.") from error
    # Never carry names or incomplete save pairs from another installation.
    slots = "".join(f"{n}. Empty slot\r\n" for n in range(1,43)).encode("ascii")
    (game/"Data/SaveGames.txt").write_bytes(slots)
    if digest(game/"Data/Data.sim")!=info["data"]:
        raise ValueError("Game data changed during installation")
    (game/(GOG_MARKER if gog else MARKER)).write_text(json.dumps(info,indent=2)+"\n")
    if not WINDOWS:
        shutil.copyfile(plus.MODS/"recursos/steam/base.sh",game/"Jugar.sh")
        (game/"Jugar.sh").chmod(0o755)
    with contextlib.redirect_stdout(io.StringIO()):
        for n in ((1,3,4,6) if WINDOWS else (1,2,3,4,6,7)):
            configurar.mod(n)["ejecutar"](game,"aplicar")
        if not WINDOWS:
            plus.instalar(game,8,"aplicar")
    # Keep display and accessibility preferences without carrying over old
    # script edits. Every new language starts with its full introduction.
    cfg = {**plus.INICIAL, **dict.fromkeys(plus.CLAVES.values(),True)}
    cfg["completa"]=False
    profiles = [p for p in (BASE/"versions").glob("*/Game/Remastered.json")
                if p.parent.parent.name in plus.LANGUAGES and not p.is_symlink() and
                (p.parent/MARKER).is_file()]
    previous = max(profiles,key=lambda p:p.stat().st_mtime_ns).parent if profiles else plus.JUEGO
    if not gog and (previous/plus.ARCHIVO).is_file():
        old = plus.leer(previous)
        for key in ("resolucion","completa","guia","partidas","raton","subtitulos","perfil",
                    "mando","fps","fps_limit","subtitle_size","subtitle_background","run_on_click","camera_controls",
                    "hd_textures"):
            cfg[key]=old[key]
    plus.opciones(game,cfg)
    plus.preparar(game,cfg["resolucion"],dict(cfg,adaptador=True))


def ensure_audio(source, game):
    """Repair early Steam snapshots that omitted the Miles playback plugins."""
    redist = game/"Redist"
    decoder = Path("win32/Mp3dec.asi")
    if (redist.is_symlink() or (redist.exists() and not redist.is_dir())
            or (redist/decoder.parent).is_symlink() or (redist/decoder).is_symlink()):
        raise ValueError(f"Preserved unexpected audio folder {redist}")
    if (redist/decoder).is_file():
        return
    if not (source/"Redist"/decoder).is_file():
        raise ValueError("The Steam audio components are missing")
    if redist.exists():
        # Fill missing files without overwriting an existing codec.
        for item in (source/"Redist"/decoder.parent).iterdir():
            if item.is_file() and not item.is_symlink():
                dest=redist/decoder.parent/item.name
                if not dest.exists() and not dest.is_symlink():
                    dest.parent.mkdir(exist_ok=True)
                    plus.escribir(dest,item.read_bytes())
        if not (redist/decoder).is_file():
            raise ValueError(f"Preserved unexpected audio folder {redist}")
    else:
        with tempfile.TemporaryDirectory(dir=game) as temp:
            copy = Path(temp)/"Redist"
            shutil.copytree(source/"Redist",copy)
            copy.rename(redist)


def ensure_launchers(game):
    """Upgrade old Linux shortcuts without following or replacing custom ones."""
    root=BASE.parent

    def retire(path, *hashes):
        if (not path.is_symlink() and path.is_file() and path.stat().st_size <= 512
                and digest(path) in hashes):
            path.unlink()

    def remove_alias(alias, target):
        if (alias.is_symlink() and os.readlink(alias)==os.path.relpath(target,alias.parent)
                and not target.exists() and not target.is_symlink()):
            alias.unlink()

    def link(folder, name):
        target=root/name
        alias=folder/name
        if target.is_file() and not alias.exists() and not alias.is_symlink():
            alias.symlink_to(os.path.relpath(target,folder))

    # A ZIP upgrade leaves the old top-level scripts behind. The private
    # wrappers also had an earlier revision without argument forwarding.
    retire(root/"Play.sh", "c2d9104e560ba86609b26f9b6191cc5183d5101ccc3b2253e2ef5d1ee71812f5")
    retire(root/"GOG.sh", "dfccf7e8e6808da42a21856bd88b8b84fb8ecf6b16922ea48b480047bfdecf15")
    retire(root/"Preview-HD.sh", "a6982fd7602e4b64c704ccecd4abcc17f672577085ef6bf4a12523e24e60af1f")
    retire(root/"Settings.sh", "f138932cbbc8d4ed15843be0ba569860253864a825f5e09af0af7f28fb38ca8c")
    retire(BASE/"Play.sh", "deb86cea0dd5c72888b995673250b5dfb0ff0e5d9c850acfe63a525336ee3c41",
           "b078b58e1834c6847e34baf6f61ae4ce5c6e7d3448f1cb27a73e8e6b0440c8ad")
    retire(BASE/"Preview-HD.sh", "d766207061bc15af4d2662396f1c4f944c26860687b49a667fd9acd682d12f3c",
           "74742343dcd60e496f410a22c360182552353f378347182dbaeee1c8516aa236")
    retire(BASE/"Settings.sh", "5f17d5638a9485737ba2712321cece4b854e09bf6b4fccd872d74baa96402387",
           "f5cbfb982545c1dc8b909c1ef1142f3462fd2c7bec41f2bd53c6e3bcb19fb746")
    retired=("Play.sh","Preview-HD.sh","Settings.sh")
    for name in retired:
        remove_alias(root/name,BASE/name)
    for name in ("steam.sh","gog.sh"):
        link(BASE,name)

    # Older languages can still contain links to the shared wrappers.
    # Only visit managed copies, never a similarly named original install.
    folders={game}
    for key in (*plus.LANGUAGES,"gog"):
        folder=BASE/"versions"/key/"Game"
        marker=GOG_MARKER if key=="gog" else MARKER
        if not folder.parent.is_symlink() and not folder.is_symlink() and (folder/marker).is_file():
            folders.add(folder)
    if not plus.JUEGO.is_symlink() and (plus.JUEGO/".remastered-huellas.json").is_file():
        folders.add(plus.JUEGO)
    for folder in folders:
        if folder.is_symlink() or not folder.is_dir():
            continue
        retire(folder/"Configurar.sh", "cfd2a37bfa03d4021494c19bc248b4dd43e52298334651e2b031e2c345fbd5b2")
        retire(folder/"Probar-HD.sh", "1d73f9a759c898b746a57b686658ab0c6ef60a1f37ff0d88e4ccb5c341b32807")
        remove_alias(folder/"Settings.sh",folder/"Configurar.sh")
        remove_alias(folder/"Preview-HD.sh",folder/"Probar-HD.sh")
        for name in retired:
            remove_alias(folder/name,BASE/name)
        old=folder/"Play.sh"
        if old.is_symlink() and os.readlink(old)=="Jugar.sh":
            old.unlink()
        link(folder,"steam.sh" if (folder/MARKER).is_file() else "gog.sh")


def active_game():
    """Resolve the installed private Steam copy for the numbered mod CLI."""
    if not (BASE/"versions").is_dir():
        return plus.JUEGO
    source,info=ready(0)
    game=game_for(info)
    marker=game/MARKER
    if (not marker.is_file() or marker.is_symlink() or game.is_symlink() or
            json.loads(marker.read_text())!=info or plus.language(game)!=info["language"]):
        raise ValueError("Run steam.cmd or ./steam.sh to prepare the selected Steam language, or use --game")
    return game


@contextlib.contextmanager
def install_lock():
    """Serialize setup without requiring a POSIX module on Windows."""
    path = BASE/".install.lock"
    if path.is_symlink():
        raise ValueError(f"Unexpected link at {path}")
    with path.open("a+b") as lock:
        if WINDOWS:
            import msvcrt
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_LOCK, 1)
        else:
            import fcntl
            fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            yield
        finally:
            if WINDOWS:
                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)


def install(gog=None):
    source,info = ready() if gog is None else gog_edition(gog)
    game = game_for(info)
    if any(p.is_symlink() for p in (BASE,game.parent.parent,game.parent,game)):
        raise ValueError(f"Preserved unexpected link in {game}")
    if source and (source == BASE.resolve() or source in BASE.resolve().parents):
        raise ValueError("Move the Remastered project outside the original game directory")
    game.parent.parent.mkdir(parents=True,exist_ok=True)
    marker = game/(MARKER if gog is None else GOG_MARKER)
    with install_lock():
        if game.exists():
            if game.is_symlink() or marker.is_symlink() or not marker.is_file() or json.loads(marker.read_text())!=info:
                raise ValueError("Preserved an existing or different game build in "+str(game))
            if plus.language(game) != info["language"] or (gog is not None and digest(game/"Data/Data.sim")!=info["data"]):
                raise ValueError(f"Unexpected data in {game}")
            if source:
                ensure_audio(source,game)
        else:
            if not source or game.parent.exists() or game.parent.is_symlink():
                raise ValueError("Preserved existing folder "+str(game.parent))
            with tempfile.TemporaryDirectory(dir=game.parent.parent) as temp:
                tmp=Path(temp)/"copy"
                tmp.mkdir()
                build(source,info,tmp)
                ensure_audio(source,tmp/"Game")
                if gog is None and ready(0)!=(source,info):
                    raise ValueError("Steam changed while the game was being copied")
                tmp.rename(game.parent)
        if not WINDOWS:
            ensure_launchers(game)
    return game


def original_mode(game):
    mode="800x600"
    settings=game/"settings.txt"
    if settings.is_file():
        rows=settings.read_bytes().splitlines()
        match=re.fullmatch(rb"(640\*480|1024\*768)\*(?:16|32)",b"".join(rows[1].split())) if len(rows)>1 else None
        if match:
            mode=match[1].decode().replace("*","x")
    return mode


def run_edition(game, action, measure=False):
    """The Steam path stays independent of the GOG launcher's D7VK block."""
    if WINDOWS:
        plus.lanzar(game,original_mode(game),prueba=action=="preview")
        return 0
    args=[sys.executable,"-B",str(plus.MODS/"plus.py")]
    args+=["1920x1080"] if action=="preview" else [original_mode(game),"--jugar"]
    env=os.environ.copy()
    data=Path(env.get("XDG_DATA_HOME") or Path.home()/".local/share")
    key = "simon3d-remastered-gog" if (game/GOG_MARKER).is_file() else "simon3d-remastered"
    env["WINEPREFIX"]=str(data/key/"wine")
    env.setdefault("WINEDEBUG","-all")
    env.setdefault("WINEDLLOVERRIDES","winemenubuilder.exe,mscoree,mshtml=")
    env.pop("SIMON_BENCH_DIR",None)
    if measure:
        from performance import benchmark
        def launch(folder):
            env["SIMON_BENCH_DIR"]=folder
            return subprocess.call(args,cwd=game,env=env)
        return benchmark(game,launch)
    return subprocess.call(args,cwd=game,env=env)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command",choices=("install","play","preview","status"),default="play",nargs="?")
    parser.add_argument("--gog",nargs="?",const="",metavar="FOLDER",
                        help="Use English GOG instead of Steam. Supply the original folder on first use.")
    parser.add_argument("--install-only",action="store_true",help="Prepare a private copy without launching")
    engine=parser.add_mutually_exclusive_group()
    engine.add_argument("--proton",dest="runtime",action="store_const",const="proton")
    engine.add_argument("--wine",dest="runtime",action="store_const",const="wine")
    renderer=parser.add_mutually_exclusive_group()
    renderer.add_argument("--builtin","--classic",dest="render",action="store_const",const="builtin")
    renderer.add_argument("--d7vk",dest="render",action="store_const",const="d7vk")
    parser.add_argument("--fps",action="store_true",help="Show a small FPS counter")
    parser.add_argument("--windowed",nargs="?",const="saved",metavar="WIDTHxHEIGHT",
                        choices=("saved",*plus.RESOLUCIONES),
                        help="Play in a window for one session at the saved size or a preset such as 1920x1200")
    parser.add_argument("--fps-limit",choices=tuple(plus.FPS_CHOICES),help="Override the frame rate limit for this session")
    parser.add_argument("--benchmark",action="store_true",
                        help="Print frame timings after exiting play or preview")
    parser.add_argument("--status",action="store_true",help="Show language, runtime and renderer without launching")
    args=parser.parse_args()
    if args.install_only:
        args.command="install"
    if WINDOWS and (args.runtime or args.render or args.benchmark):
        parser.error("Windows uses native DirectDraw. Runtime, renderer and benchmark flags require Linux.")
    if args.gog is not None and args.runtime=="proton":
        parser.error("Proton selection is available for Steam only")
    if args.benchmark and (args.status or args.command not in ("play","preview")):
        parser.error("--benchmark requires play or preview")
    if args.windowed:
        if args.command not in ("play","status"):
            parser.error("--windowed requires play or status")
        os.environ["SIMON_WINDOW_OVERRIDE"]=args.windowed
    if args.runtime:
        os.environ["SIMON_RUNTIME"]=args.runtime
    if args.render:
        os.environ["SIMON_RENDERER"]=args.render
    if args.fps:
        os.environ["SIMON_FPS"]="1"
    if args.fps_limit:
        if args.command not in ("status","play","preview"):
            parser.error("--fps-limit requires play, preview or status")
        os.environ["SIMON_LIMIT_OVERRIDE"]=args.fps_limit
    if args.status or args.command=="status":
        source,info=ready(0) if args.gog is None else gog_edition(args.gog)
        game=game_for(info)
        installed=(game/(MARKER if args.gog is None else GOG_MARKER)).is_file()
        result={**info,"path":str(game),"installed":installed}
        if installed:
            cfg=plus.session_config(game)
            resolution,fullscreen,notice=plus.display_mode(cfg,original_mode(game),args.command=="preview")
            if notice:
                result["display_notice"]=notice
            if WINDOWS:
                result.update(runtime="Windows",renderer="DirectDraw (native)")
            elif args.gog is not None:
                from steam_runtime import renderer_name
                result.update(runtime="Wine",renderer=renderer_name(game,False))
            else:
                from steam_runtime import describe
                result.update(describe(game,cfg["frame_limiter"]))
            result.update(fullscreen=fullscreen,resolution=resolution)
            result["fps_limit"]=(cfg["fps_limit"] or "unlimited") if cfg["frame_limiter"] else None
        print(json.dumps(result,indent=2))
        return 0
    game=install(args.gog)
    label = "Steam" if args.gog is None else "GOG"
    if args.command=="install":
        print(plus.TITULO,"·",label,"·",plus.language(game),"·",game)
        return 0
    print(plus.TITULO,"·",label,"·",plus.language(game),flush=True)
    return run_edition(game,args.command,args.benchmark)


if __name__=="__main__":
    try: sys.exit(main())
    except (OSError,ValueError,KeyError) as error: sys.exit(f"{plus.TITULO} · {error}")
