#!/bin/sh
# 101. Developer rebuild from the installed original, never from lowerHD.
set -eu
source_model=$(realpath -- "${1:?Supply the path to Data/Zone2Forest/Z2LOWERLAND.NIF}")
cd -- "$(dirname -- "$0")"/meadow
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
PYTHONPATH=../../.. python3 -B mesh.py "$source_model" "$work"
magick Meadow.png -crop 2x1@ +repage -shave 5x5 -filter Lanczos -resize 768x768! \
    -alpha off -depth 8 -adjoin "rgb:$work/paint"
magick Turf.png -filter Lanczos -resize 768x768! -alpha off -depth 8 rgb:- >> "$work/paint"
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror bake.c -lm -o "$work/bake"
cat "$work/paint" "$work/terrain" | "$work/bake" > "$work/tiles"
test "$(wc -c < "$work/tiles")" -eq 18874368
head -c 12582912 "$work/tiles" > "$work/Meadow.rgb"
tail -c 6291456 "$work/tiles" > "$work/Lawn.rgb"
mv -f -- "$work/Meadow.uv" "$work/Meadow.rgb" "$work/Lawn.rgb" .
sha256sum Meadow.uv Meadow.rgb Lawn.rgb
