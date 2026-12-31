#!/bin/sh
# Mod 096. Pack each UV island into the game's top-down RGB or RGBA order.
set -eu
cd -- "$(dirname -- "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
flags=$(pkg-config --cflags --libs cairo-ft freetype2)
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror acre/signs.c $flags -lm -o "$work/signs"
"$work/signs" "$work"
cd acre

pack() {
    dest=$1
    width=$2
    height=$3
    count=$4
    shift 4
    magick "$@" -alpha off -filter Lanczos -resize "${width}x${height}!" \
        -depth 8 -adjoin "rgb:$work/$dest.rgb"
    test "$(wc -c < "$work/$dest.rgb")" -eq "$((width*height*count*3))"
}

cutout() {
    # Keep antialiasing at the cut edges but discard faint haze in openings.
    magick "art/$1.png" -filter Lanczos -resize "${2}x${3}!" -channel A \
        -level 18%,82% +channel -depth 8 "rgba:$work/$1.rgba"
    test "$(wc -c < "$work/$1.rgba")" -eq "$(($2*$3*4))"
}

cutout Pickets 512 512
cutout Boundary 1024 1024
cutout Bunting 512 256
cutout Crate 512 512
pack Bullseye 512 512 2 art/Bullseye.png -crop 2x1@ +repage
# One whitewashed plank runs up the entrance posts and across the sign.
pack WhitePost 256 512 1 art/Poles.png -crop 4x1@ +repage -delete 0-2 -shave 5x3
pack WhiteBoard 512 256 1 art/Poles.png -crop 4x1@ +repage -delete 0-2 -shave 5x3 -rotate 90
pack Rope 64 256 1 art/Poles.png -crop 8x1@ +repage -delete 1-7 -shave 4x3
pack Horn 128 256 1 art/Poles.png -crop 4x1@ +repage -delete 0,2,3 -shave 5x3
pack Awning 256 512 1 art/Poles.png -crop 4x1@ +repage -delete 0,1,3 -shave 5x3
pack Post 256 512 1 art/Timbers.png -crop 2x2@ +repage -delete 1-3 -shave 4x4
pack Frame 256 256 1 art/Timbers.png -crop 2x2@ +repage -delete 0,2,3 -shave 4x4
pack Stake 128 128 2 art/Timbers.png -crop 2x2@ +repage -delete 0,1 -shave 4x4
pack Seat 256 128 1 art/Judge.png -crop 2x2@ +repage -delete 1-3 -crop 1x2@ +repage -delete 1
pack Judge 256 256 3 art/Judge.png -crop 2x2@ +repage -delete 0 -shave 4x4

pack IvoryTent 512 512 4 art/IvoryTent.png -crop 2x2@ +repage -shave 4x4
pack IvoryCanvas 512 256 1 art/IvoryTent.png -crop 2x2@ +repage -delete 0,2,3 \
    -gravity center -crop 96%x50%+0+0 +repage
pack FieldTent 1024 512 2 art/FieldTent.png -crop 1x3@ +repage -delete 1 -shave 6x6
pack Vent 512 512 1 art/FieldTent.png -crop 2x3@ +repage -delete 0,1,3-5 -shave 6x6
pack Pavilion 1024 512 2 art/PavilionDoor.png \
    \( art/Pavilion.png -crop 1x2@ +repage -delete 1 -shave 5x4 \)
pack Canopy 512 512 4 \( art/Pavilion.png -crop 2x2@ +repage -delete 0,1 -shave 5x4 \) \
    \( art/PavilionRoofs.png -crop 2x1@ +repage -shave 4x4 \)
pack Canvas 512 256 1 art/Pavilion.png -crop 2x2@ +repage -delete 1-3 \
    -gravity center -crop 96%x50%+0+0 +repage
pack Valance 512 128 1 art/Pavilion.png -crop 2x2@ +repage -delete 1-3 \
    -gravity south -crop 96%x25%+0+0 +repage

pack Counter 256 256 2 art/Counter.png -crop 2x2@ +repage -delete 2,3 -reverse -shave 12x12
pack Planks 256 512 1 art/Counter.png -crop 1x2@ +repage -delete 0 -shave 12x12 -rotate -90
pack Plinth 256 512 2 art/Trophy.png -crop 4x1@ +repage -delete 2,3 -shave 4x4
pack Trophy 512 512 1 art/Trophy.png -crop 2x1@ +repage -delete 0 -shave 4x4
pack Register 256 256 2 art/Register.png -crop 2x3@ +repage -delete 4,5 \
    -swap 1,2 -append -crop 1x2@ +repage -shave 4x4
pack Ink 128 128 4 art/Register.png -crop 4x3@ +repage -delete 0-7 -shave 4x4
for file in "$work"/*.rgb "$work"/*.rgba; do
    mv -f -- "$file" .
done
sha256sum ./*.rgb ./*.rgba
