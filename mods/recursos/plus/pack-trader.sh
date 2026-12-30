#!/bin/sh
# Rebuild the packed textures and localized bands without the game.
set -eu
cd -- "$(dirname -- "$0")"/trader
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
flags=$(pkg-config --cflags --libs cairo-ft freetype2)
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror pack.c $flags -lm -o "$work/pack"
"$work/pack" "$work"
for file in "$work"/*.rgb "$work"/*.rgba; do
    mv -f -- "$file" .
done
