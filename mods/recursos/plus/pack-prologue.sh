#!/bin/sh
# 097–099. Rebuild the packed textures without a game installation.
set -eu
cd -- "$(dirname -- "$0")"/prologue
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
flags=$(pkg-config --cflags --libs cairo-ft freetype2 zlib)
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror crawl.c $flags -lm -o "$work/crawl"
"$work/crawl" "$work" "${CRAWL_FONT:-/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf}"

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

# The camera starts inside a crop just 25% of the width of the painting.
# Give that patch its own fine star field and feather it into the shadows.
magick art/Portrait.png -resize 2048x2048! \
    \( art/Stars.png -filter Lanczos -resize 705x522! -gravity southwest \
       -background black -extent 2048x2048 -gravity northwest \) \
    \( -size 2048x2048 xc:black -fill white \
       -draw 'polygon 0,1680 128,1588 590,1562 662,1732 667,2047 0,2047' -blur 0x24 \) \
    -compose over -composite -depth 8 "rgb:$work/Portrait.rgb"
test "$(wc -c < "$work/Portrait.rgb")" -eq 12582912
pack Frame 256 256 1 art/Gilt.png -crop 3x2@ +repage -delete 0,1,3-5 -shave 5x5
pack Gilt 512 512 5 art/Gilt.png -crop 3x2@ +repage -delete 2 -shave 2x2
pack Drapery 1024 1024 1 art/Drapery.png
magick art/Pennant.png -filter Lanczos -resize 512x1024! -channel A -level 15%,85% \
    +channel -depth 8 "rgba:$work/Pennant.rgba"
test "$(wc -c < "$work/Pennant.rgba")" -eq 2097152
pack Wax 256 256 3 art/Wax.png -crop 2x2@ +repage -delete 3 -shave 6x6
pack Taper 256 512 1 art/Wax.png -crop 2x2@ +repage -delete 0-2 -shave 5x5
pack Tower 512 512 3 art/Tower.png -crop 2x2@ +repage -delete 3 -shave 3x3
pack Rim 512 256 1 art/Tower.png -crop 2x2@ +repage -delete 0-2 -shave 3x3
pack Cupboard 512 512 4 art/Cupboard.png -crop 2x2@ +repage -shave 3x3
pack SordidShell 1024 1024 1 art/SordidShell.png
pack SordidPlate 512 512 2 art/SordidPlate.png -crop 2x1@ +repage
pack RuntCoat 256 512 3 art/RuntCoat.png -crop 4x1@ +repage -delete 3 -shave 2x2
pack RuntSleeve 256 256 2 art/RuntCoat.png -crop 4x2@ +repage -delete 0-2,4-6 -shave 3x3
pack RuntDetails 256 256 4 art/RuntDetails.png -crop 2x2@ +repage -shave 3x3
pack Apprentice 256 256 9 art/Apprentice.png -crop 3x3@ +repage -shave 4x4
pack Vests 256 512 3 art/Vests.png -crop 4x1@ +repage -delete 3 -shave 3x3
pack Hat 256 256 2 art/Vests.png -crop 4x2@ +repage -delete 0-2,4-6 -shave 3x3
for atlas in Steel PriestTrim SageDress; do
    pack "$atlas" 256 256 6 "art/$atlas.png" -crop 3x2@ +repage -shave 2x2
done
for atlas in Workshop Rigging SageSleeves AdventurerDetails Bracers; do
    pack "$atlas" 256 512 4 "art/$atlas.png" -crop 4x1@ +repage -shave 3x3
done
for atlas in SageGear Adventurer; do
    pack "$atlas" 256 256 4 "art/$atlas.png" -crop 2x2@ +repage -shave 3x3
done
pack Gear 256 256 9 art/Gear.png -crop 3x3@ +repage -shave 4x4
pack TempleTrim 256 512 3 art/TempleTrim.png -crop 3x1@ +repage -shave 3x2
pack Hatch 1024 1024 1 art/Hatch.png

# Expressive eyes and mouth, fixed UV outlines. Runt fills most of the
# viewport in the workshop. The other four faces share the smaller format.
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror expressions.c -lm -o "$work/faces"
magick art/Runt.png -resize 1024x512! -alpha off -depth 8 "rgb:$work/poses"
magick art/RuntTalk.png -crop 1x2@ +repage -resize 1024x512! -alpha off \
    -depth 8 -adjoin rgb:- >> "$work/poses"
"$work/faces" RuntFace < "$work/poses" > "$work/RuntFace.rgb"
for actor in Priest Adept Sage Companion; do
    magick "art/$actor.png" -crop 1x2@ +repage -resize 512x256! -alpha off \
        -depth 8 -adjoin "rgb:$work/poses"
    "$work/faces" "$actor" < "$work/poses" > "$work/$actor.rgb"
done

# Keep the original eleven frames per loop. The twelfth reference pose
# closes the animation sheet and is never played twice by NetImmerse.
magick art/Flicker.png -crop 4x3@ +repage -delete 11 -channel A -level 4%,98% \
    +channel -filter Lanczos -resize 128x128! -background none -gravity northwest \
    -extent 128x128-4-12 -depth 8 -adjoin "rgba:$work/Flicker.rgba"
test "$(wc -c < "$work/Flicker.rgba")" -eq 720896
{
    for y in 13 262 514 767; do
        cols=3
        if test "$y" = 767; then cols=2; fi
        magick art/Bonfire.png -crop "$((512*cols))x246+0+$y" +repage \
            -crop 512x246 +repage -channel A -level 5%,96% +channel \
            -filter Lanczos -resize 512x256! -depth 8 -adjoin rgba:-
    done
} > "$work/Bonfire.rgba"
test "$(wc -c < "$work/Bonfire.rgba")" -eq 5767168

for file in "$work"/*.rgb "$work"/*.rgba "$work"/*.a8z; do
    mv -f -- "$file" .
done
