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
pack Shoes 512
# simhat02 crosses the U seam at the back and samples past V=1 at the brim.
# Join the red margins on both axes, stopping before the top star. Keep four
# matching texels on each side so the first two mip levels also join cleanly.
hat_wrap='
    offset = i < w/2 ? max(0,i-3) : min(0,i-w+4);
    abs(offset) >= 3 ? u :
        (u.p{w-7,j}*(3-offset) + u.p{6,j}*(3+offset))/6'
magick SimonRobe.png -crop 50%x50%+0+0 +repage -alpha off -filter Lanczos -resize 512x512! \
    -fx "$hat_wrap" -transpose -fx "$hat_wrap" -transpose -depth 8 rgb:SimonHat.rgb
test "$(wc -c < SimonHat.rgb)" -eq 786432
# The jeans sheet also contains a panel of the robe. Reuse the printed
# fabric up to the first gold row, leaving the hem, face and jeans intact.
magick SimonJeans.png -alpha off -filter Lanczos -resize 1024x1024! \
    \( -size 512x512 -depth 8 rgb:SimonHat.rgb -filter Lanczos -resize 512x481! \) \
    -gravity NorthWest -geometry +0+0 -compose Over -composite -depth 8 rgb:SimonJeans.rgb
test "$(wc -c < SimonJeans.rgb)" -eq 3145728
sha256sum Simon*.rgb
