"""Launch the private edition with Steam's own Proton and Linux runtime."""
import os
from pathlib import Path
import re

APP = "1417950"


def steam_home():
    custom = os.getenv("SIMON_STEAM_HOME")
    if custom:
        return Path(custom).expanduser().resolve()
    for folder in (".local/share/Steam", ".steam/steam",
                   ".var/app/com.valvesoftware.Steam/data/Steam", "snap/steam/common/.local/share/Steam"):
        path = Path.home()/folder
        if (path/"steamapps").is_dir():
            return path.resolve()
    return None


def tools_for(library, home):
    """Reuse the tool Steam last used for this title, never its prefix."""
    libraries = list(dict.fromkeys((library, home/"steamapps")))
    vdf = home/"steamapps/libraryfolders.vdf"
    if vdf.is_file():
        for path in re.findall(r'"path"\s+"([^"]+)"', vdf.read_text()):
            apps = Path(path.replace("\\\\","\\"))/"steamapps"
            if apps not in libraries:
                libraries.append(apps)
    roots = []
    for apps in libraries:
        config = apps/"compatdata"/APP/"config_info"
        if config.is_file():
            for line in config.read_text(errors="replace").splitlines():
                if line.rstrip("/").endswith("/files/share/fonts"):
                    roots.append(Path(line).parents[2])
    for apps in libraries:
        roots.append(apps/"common/Proton - Experimental")
        roots.extend(sorted((apps/"common").glob("Proton [0-9]*"),
                            key=lambda p:tuple(map(int,re.findall(r"\d+",p.name))),reverse=True))
    for root in dict.fromkeys(roots):
        exe, spec = root/"proton", root/"toolmanifest.vdf"
        if not spec.is_file() or not exe.is_file() or not os.access(exe, os.X_OK):
            continue
        required = re.search(r'"require_tool_appid"\s+"(\d+)"',spec.read_text())
        if not required:
            continue
        for apps in libraries:
            acf = apps/f"appmanifest_{required[1]}.acf"
            if not acf.is_file():
                continue
            data = acf.read_text()
            directory = re.search(r'"installdir"\s+"([^"/\\]+)"', data,re.I)
            if not directory or not re.search(r'"StateFlags"\s+"4"',data,re.I):
                continue
            runtime = apps/"common"/directory[1]/"_v2-entry-point"
            if runtime.is_file() and os.access(runtime,os.X_OK):
                return exe,runtime
    return None


def renderer_name(game,proton):
    """Report the selected renderer without changing the environment."""
    requested=os.environ.get("SIMON_RENDERER","auto")
    if requested not in ("auto","builtin","d7vk"):
        raise ValueError("SIMON_RENDERER must be auto, builtin or d7vk")
    use_d7vk=requested=="d7vk" or (requested=="auto" and not proton and (game/"ddraw.dll").is_file())
    if use_d7vk and not (game/"ddraw.dll").is_file():
        raise ValueError("Mod 002 is required for --d7vk")
    return "D7VK" if use_d7vk else "DirectDraw (built-in)"


def renderer(game,proton):
    name=renderer_name(game,proton)
    use_d7vk=name=="D7VK"
    if use_d7vk:
        os.environ.setdefault("D7VK_LOG_LEVEL","error")
        cfg=os.environ.get("DXVK_CONFIG","")
        if not re.search(r"(?:^|[;\n])\s*d3d9\.",cfg):
            limit=0 if os.getenv("SIMON_FRAME_LIMITER")=="1" else 60
            os.environ["DXVK_CONFIG"]=f"d3d9.presentInterval = 0; d3d9.maxFrameRate = {limit}"+("; "+cfg if cfg else "")
    overrides=os.environ.get("WINEDLLOVERRIDES","").split(";")
    others=[x for x in overrides if x and x.split("=")[0].strip().lower() not in ("ddraw","ddraw.dll")]
    os.environ["WINEDLLOVERRIDES"]=";".join(["ddraw=n,b" if use_d7vk else "ddraw=b",*others])
    return name


def selected_runtime():
    library = None
    choice = os.environ.get("SIMON_RUNTIME","auto")
    if choice not in ("auto","wine","proton"):
        raise ValueError("SIMON_RUNTIME must be auto, proton or wine")
    home = steam_home()
    tools = None
    if choice!="wine" and home:
        from steam import manifest
        try:
            library=manifest().parent
        except ValueError:
            library=home/"steamapps"
        tools=tools_for(library,home)
    if not tools and choice=="proton":
        raise ValueError("Proton or its Steam Linux Runtime is not installed")
    return home,library,tools


def use_wow64(proton, name, frame_limiter):
    """Keep 32-bit Simon on the host's 64-bit Mesa path when available.

    On the tested Intel laptop some i386 Gallium allocations place an
    atomic counter across a cache line. Each split lock then costs about
    10 ms. Proton's own WoW64 mode avoids that driver path. Never modify
    Steam, Wine registry settings or the kernel's split-lock policy.
    """
    if os.uname().machine != "x86_64":
        return False
    if "PROTON_USE_WOW64" in os.environ:
        return os.environ["PROTON_USE_WOW64"]=="1"
    if not frame_limiter or name=="D7VK":
        return False
    try:
        with proton.open("rb") as launcher:
            return b"PROTON_USE_WOW64" in launcher.read(512*1024)
    except OSError:
        return False


def describe(game, frame_limiter=False):
    """Use exactly the same runtime choice as command(), without launching."""
    _,_,tools=selected_runtime()
    name=renderer_name(game,bool(tools))
    result=dict(runtime=tools[0].parent.name if tools else "Wine",
                steam_linux_runtime=tools[1].parent.name if tools else None,renderer=name)
    if tools and frame_limiter:
        result["proton_wow64"]=use_wow64(tools[0],name,frame_limiter)
    return result


def command(game,args):
    if (game/".gog-edition.json").is_file():
        if os.getenv("WINEPREFIX"):
            Path(os.environ["WINEPREFIX"]).parent.mkdir(parents=True,exist_ok=True)
        print("GOG · Wine ·",renderer(game,False),flush=True)
        return args
    if not (game/".steam-edition.json").is_file():
        return args
    home,library,tools=selected_runtime()
    if not tools:
        if os.getenv("WINEPREFIX"):
            Path(os.environ["WINEPREFIX"]).parent.mkdir(parents=True,exist_ok=True)
        print("Steam · Wine ·",renderer(game,False),flush=True)
        return args
    proton,runtime=tools
    data=Path(os.environ.get("XDG_DATA_HOME") or Path.home()/".local/share")
    compat=(data/"simon3d-remastered/proton").resolve()
    compat.mkdir(mode=0o700,parents=True,exist_ok=True)
    os.environ.pop("WINEPREFIX",None)
    os.environ.update(SteamAppId=APP,SteamGameId=APP,
        STEAM_COMPAT_CLIENT_INSTALL_PATH=str(home),
        STEAM_COMPAT_INSTALL_PATH=str(game.resolve()),
        STEAM_COMPAT_DATA_PATH=str(compat),
        STEAM_COMPAT_TOOL_PATHS=os.pathsep.join(map(str,(proton.parent,runtime.parent))),
        STEAM_COMPAT_LIBRARY_PATHS=str(library.parent))
    name=renderer(game,True)
    if use_wow64(proton,name,os.environ.get("SIMON_FRAME_LIMITER")=="1"):
        os.environ.setdefault("PROTON_USE_WOW64","1")
        name+=" · WoW64"
    print("Steam ·",proton.parent.name,"·",runtime.parent.name,"·",name,flush=True)
    return [str(runtime),"--verb=waitforexitandrun","--",str(proton),"waitforexitandrun",*args[1:]]
