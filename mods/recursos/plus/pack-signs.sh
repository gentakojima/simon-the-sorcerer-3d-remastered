#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
packer=$(mktemp)
trap 'rm -f -- "$packer"' EXIT
flags=$(pkg-config --cflags --libs cairo-ft freetype2)
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror pack-signs.c $flags -o "$packer"
"$packer"
sha256sum Ways.*.rgb Welcome.*.rgb Contest.*.rgb Wayboard.rgb
