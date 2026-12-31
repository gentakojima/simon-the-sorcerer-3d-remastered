"""Build the camera models used by mod 100 outside the two introductions."""
from pathlib import Path
import re

import camera_tracks


def prepare(game: Path, resources, replacements):
    """Compile the installed edition. Keep scene and save file paths unchanged.

    HD models that already have a private destination get their tracks
    there. The remaining files share a small index with both readers in
    temple.h. Only list models that actually have a moving camera.
    """
    data = game/"Data"
    target = data/"CameraMoves"
    if data.is_symlink() or target.is_symlink():
        raise ValueError(f"Unexpected link at {target}")
    aliases = {key.casefold(): value for key,value in replacements.items()}
    entries = []
    for folder in sorted(data.iterdir()):
        # OpeningScene has a separate, script-selected set of cameras.
        if not re.fullmatch(r"Map|Openingflyby|OutTro|Z(?:one)?[0-9][A-Z]+",folder.name,re.I):
            continue
        if folder.is_symlink():
            raise ValueError(f"Unexpected link at {folder}")
        if not folder.is_dir():
            continue
        script = folder/(folder.name+".sim")
        if script.is_symlink():
            raise ValueError(f"Unexpected link at {script}")
        cues = script.read_bytes() if script.is_file() else None
        for model in sorted(folder.iterdir()):
            if model.suffix.lower()!=".nif" or model.stem.lower().endswith("hd"):
                continue
            if model.is_symlink():
                raise ValueError(f"Unexpected link at {model}")
            key = model.relative_to(game).as_posix()
            alias = aliases.get(key.casefold())
            source = resources[alias] if alias else model.read_bytes()
            updated = camera_tracks.smooth_all(source,cues,model=model.name)
            if updated is source:
                continue
            if alias:
                resources[alias] = updated
                continue
            if not key.isascii() or len(key)>=96 or len(entries)>=256:
                raise ValueError(f"Unsupported camera model path {model}")
            resources[f"Data/CameraMoves/{len(entries):03}.nif"] = updated
            entries.append(key.replace("/","\\")+"\n")
    target.mkdir(exist_ok=True)
    resources["Data/CameraMoves/index.txt"] = "".join(entries).encode("ascii")
