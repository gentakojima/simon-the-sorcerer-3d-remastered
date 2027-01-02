"""104. Replace selected nature materials in the models the game actually loads."""
import csv
import hashlib

import acre_banks
import meadow_edges
import model_images

ZONES = {"Z2LOWERLAND.NIF":"L", "Z2UPPERLAND.NIF":"U", "Z2SUB2TEMPLEGROUNDS.nif":"T"}


def align(data, model):
    # Must run before repacking the original embedded pixels. Mod 101 has
    # already appended its private lawn and meadow and is handled separately.
    zone = ZONES[model]
    data = meadow_edges.align_ground(data,zone)
    if zone == "L":
        return acre_banks.align_shrub(acre_banks.align_banks(data))
    if zone == "U":
        return acre_banks.align_upper_edge(data)
    return acre_banks.align_path_end(data)


def materials(folder):
    # Restrict the replacement to individual records. A shared bark image
    # may also be used for a prop or a sign in a different chapter.
    groups = {}
    with (folder/"nature/Materials.tsv").open(encoding="utf-8") as table:
        for row in csv.DictReader(table,delimiter="\t"):
            key = row["model"]
            index = int(row["index"])
            entries = groups.setdefault(key,{})
            if index in entries:
                raise ValueError(f"Duplicate nature entry {key} {index}")
            entries[index] = (row["sha256"],row["tile"],int(row["width"]),int(row["height"]))
    return groups


def paint(data, records, name, pixels):
    images = list(model_images.images(data))
    changes = []
    for index,(digest,tile,w,h) in sorted(records.items()):
        if not 0 <= index < len(images):
            raise ValueError(f"Missing nature material {index} in {name}")
        image = images[index]
        if hashlib.sha256(memoryview(data)[image.start+12:image.end]).hexdigest()!=digest:
            raise ValueError(f"Unrecognized nature material {index} in {name}")
        asset = "meadow/Meadow" if tile=="Meadow" else "nature/"+tile
        changes.append((image,asset,w,h,0,1))
    return model_images.replace(data,changes,pixels)


def prepare(game, folder, resources, replacements, pixels):
    """Reuse the active aliases for the intro, forest and animated scenes.
    Other models share a small index read by both NetImmerse load paths.
    Leave file names in the scene scripts and in saved games unchanged.
    """
    target = game/"Data/NatureHD"
    if (game/"Data").is_symlink() or target.is_symlink():
        raise ValueError(f"Unexpected link at {target}")
    entries = []
    aliases = {k.casefold():v for k,v in replacements.items()}
    if "Data/OpeningStory/opening.nif" in resources:
        aliases["data/openingscene/opening.nif"] = "Data/OpeningStory/opening.nif"
    for model,records in materials(folder).items():
        key = "Data/"+model
        alias = aliases.get(key.casefold())
        if alias:
            source = resources[alias]
        else:
            path = game/key
            if path.parent.is_symlink() or path.is_symlink():
                raise ValueError(f"Unexpected link at {path}")
            if not key.isascii() or len(key)>=96 or len(entries)>=256:
                raise ValueError(f"Unsupported nature model path {model}")
            source = path.read_bytes()
            alias = f"Data/NatureHD/{len(entries):03}.nif"
            entries.append(key.replace("/","\\")+"\n")
            replacements[key] = alias
        resources[alias] = paint(source,records,model,pixels)
    target.mkdir(exist_ok=True)
    resources["Data/NatureHD/index.txt"] = "".join(entries).encode("ascii")
