#!/bin/sh
# Developer rebuild. Use only the original wear patterns from the installation.
set -eu
zone=$(realpath -- "${1:?Supply the installed game Data directory}/Zone2Forest")
cd -- "$(dirname -- "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
PYTHONPATH=../../.. python3 -B - "$zone" > "$work/paths" <<'PY'
from hashlib import sha256
from pathlib import Path
import sys
import model_images

zone = Path(sys.argv[1])
for filename, records in (
        ("Z2SUB2TEMPLEGROUNDS.nif", (
            (10, "43970d1637a1acc0a1f202d5ea503aef583b065813048268212899b2e568351e"),
            (111, "9e5ead26fda6ea7fba5f7439c033c18194cee121d0804a4e480fe7fbd80db84e"),
            (130, "68cce5796ac08f74f6cd2ccc24cad6459976e1ef44ab17d464e080ee85330f69"),
            (236, "1f6ab0ab2780be0a9b5f0c7bef47914cb5b5629333bcc9d399196a42b450e17e"),
            (327, "1ebc36bed9d5b37f866155da5a719d694c8bf004b5817f9d805f581d44318a64"),
            (29, "36f1695ed564206d0b629cd2ebedbb36a6d8a5deb132ea75a9d13d8622c4e2f5"))),
        ("Z2LOWERLAND.NIF", (
            (98, "57af6ec3ae5975f674c5433ecfcc53d7c9f182e1023960a6ef959bc8a91a972a"),))):
    source = (zone/filename).read_bytes()
    images = list(model_images.images(source))
    for index, digest in records:
        im = images[index]
        rgb = source[im.start+12:im.end]
        if sha256(rgb).hexdigest() != digest:
            raise ValueError(f"Unrecognized texture {index} in {filename}")
        sys.stdout.buffer.write(rgb)
PY
magick ../meadow/Meadow.png -crop 2x1@ +repage -shave 5x5 -filter Lanczos \
    -resize 576x576! -alpha off -depth 8 -adjoin "rgb:$work/paint"
magick ../meadow/Turf.png -filter Lanczos -resize 576x576! -alpha off -depth 8 rgb:- >> "$work/paint"
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror paths.c -lm -o "$work/bake"
cat "$work/paint" "$work/paths" | (cd "$work" && ./bake)
mv -- "$work"/*.rgb .
sha256sum Path*.rgb Island.rgb
