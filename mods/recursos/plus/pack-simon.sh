#!/bin/sh
# Build the animation frames and costume maps for mods 065-066.
set -eu
cd -- "$(dirname -- "$0")"
packer=$(mktemp)
trap 'rm -f -- "$packer"' EXIT
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror pack-simon.c -lcairo -lm -o "$packer"
"$packer"
test "$(wc -c < SimonFaces.rgb)" -eq 8257536
pack() {
    magick "Simon$1.png" -alpha off -filter Lanczos -resize "$2x$2!" -depth 8 "rgb:Simon$1.rgb"
    test "$(wc -c < "Simon$1.rgb")" -eq "$((3*$2*$2))"
}
pack Ear 256
pack Hair 512
pack Robe 1024
pack Jeans 1024
pack Shoes 512
magick SimonRobe.png -crop 50%x50%+0+0 +repage -alpha off -filter Lanczos -resize 512x512! -depth 8 rgb:SimonHat.rgb
test "$(wc -c < SimonHat.rgb)" -eq 786432
sha256sum Simon*.rgb
