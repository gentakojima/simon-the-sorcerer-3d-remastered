#!/bin/sh
# Developer tool only. The game reads the packed RGB and RGBA files directly.
set -eu
cd -- "$(dirname -- "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror wrap.c -o "$work/wrap"
for sheet in Farmland Woodland Orchard; do
    magick "$sheet.png" -crop 2x2@ +repage -shave 5x5 +repage +adjoin "$work/$sheet%d.png"
done

# One eighth of each dimension is extra paint for the seamless overlap.
tile() {
    src=$1 name=$2 w=$3 h=$4 repeat=$5
    shift 5
    magick "$src" "$@" -alpha off -filter Lanczos -resize "$((w+w/8))x$((h+repeat*h/8))!" \
        -depth 8 "rgb:$work/input"
    "$work/wrap" "$w" "$h" "$repeat" < "$work/input" > "$work/$name.rgb"
}
forest="$work/Woodland"
farm="$work/Farmland"
orchard="$work/Orchard"
tile Bank.png Bank 512 1024 0
tile "${forest}0.png" Bark 256 512 1
tile "${forest}0.png" Chestnut 256 512 1 -flop -modulate 124,90
tile "${forest}0.png" Shade 256 512 1 -modulate 66,90
tile "${forest}1.png" Hedge 512 512 1 -modulate 108,94
tile "${forest}2.png" HedgeShade 512 512 1 -modulate 93,94
tile "${forest}2.png" Crown 512 512 1
tile "${forest}2.png" CrownLight 512 512 1 -modulate 122,102,97
tile "${forest}2.png" CrownShade 512 512 1 -modulate 63,93
tile "${forest}2.png" CrownBlue 256 256 1 -modulate 95,95,108
tile "${forest}3.png" Earth 512 512 1 -modulate 88,86
tile "${forest}3.png" Damp 512 512 1 -modulate 64,72
tile "${forest}3.png" Gravel 512 512 1 -modulate 110,38
# Lake and river mud keep the grass lip at the top, opposite the banks
# of the sunken lane. Bind the low vertical faces to the stonier swatch.
magick "${forest}3.png" "${farm}2.png" \
    \( "${farm}2.png" -colorspace Gray -evaluate multiply 0.3 \
        \( +clone -sparse-color Barycentric '0,0 white 0,58 black' \) \
        -compose Plus -composite -level 45%,65% \) \
    -compose Over -composite "$work/lip.png"
tile "$work/lip.png" BankEdge 512 512 0 -modulate 85,84
tile Bank.png LowCliff 256 512 1 -crop 887x1620+0+0 +repage -modulate 91,69
tile "${farm}0.png" Wheat 512 512 1 -modulate 94,86
tile "${farm}1.png" Furrows 512 512 1 -modulate 87,80
tile "${farm}2.png" Grass 512 512 1 -modulate 97,89,108
tile "${farm}2.png" Bright 512 512 1 -modulate 108,105,114
tile "${farm}3.png" Flowers 512 512 1 -modulate 95,90,105
tile ../meadow/Turf.png Lawn 512 512 1 -modulate 95,94,105
tile "${orchard}0.png" Peaches 512 512 1 -modulate 96,97
# The small crown carries a single peach close to the middle.
magick "${orchard}0.png" -crop 66x66+245+27 +repage -resize 46x46! \
    \( +clone -channel R -separate +channel -level 42%,66% -morphology Close Disk:3 \) \
    -alpha off -compose CopyOpacity -composite "$work/fruit.png"
magick "${forest}1.png" -resize '288x288!' -modulate 122,98 "$work/fruit.png" \
    -geometry +130+119 -compose Over -composite "$work/peach.png"
tile "$work/peach.png" Peach 256 256 1
tile "${orchard}2.png" Stalks 512 512 0 -modulate 92,88
magick "${orchard}3.png" -resize '256x256!' -depth 8 "rgb:$work/Stump.rgb"

# Match the original aspect ratio of the long flowering hedgerow. The
# central swatch has blossoms. At either end the same leaves continue.
magick "${orchard}1.png" -crop 180x548+207+2 +repage -rotate 90 "$work/bloom.png"
tile "$work/bloom.png" Bloom 1024 256 1

# Crimson wildflowers share their meadow with the yellow ones.
magick "${farm}3.png" -channel R -separate +channel -level 42%,66% "$work/buds.png"
magick "${farm}3.png" \( +clone -modulate 99,120,59 \) "$work/buds.png" -composite "$work/red.png"
tile "$work/red.png" Poppies 512 512 1 -modulate 94,94,105

# Put the cut ends of snapped branches on the correct side of the trunk.
for side in Left Right; do
    case $side in
        Left) x=43 y=170 ;;
        Right) x=111 y=131 ;;
    esac
    magick "${orchard}3.png" -resize '100x100!' \
        \( +clone -colorspace Gray -level 28%,40% -morphology Close Disk:6 \) \
        -alpha off -compose CopyOpacity -composite "$work/end.png"
    magick -size 256x512 -depth 8 "rgb:$work/Bark.rgb" "$work/end.png" -geometry "+$x+$y" \
        -compose Over -composite -depth 8 "rgb:$work/Cut$side.rgb"
done

# Keep foliage at the original trunk and ground contact positions.
# The tapers are sampled with alpha on to avoid black outlines.
sprite() {
    name=$1 w=$2 h=$3
    shift 3
    magick "$@" -filter Lanczos -resize "${w}x${h}!" -depth 8 "rgba:$work/$name.rgba"
}
sprite Bush 512 512 Bush.png -crop 1254x1180+0+0 +repage -modulate 90,91
sprite Grove 1024 512 Grove.png -modulate 85,96,103
sprite Slender 256 512 Trees.png -crop 621x1254+0+0 +repage -resize '245x481!' \
    -background none -gravity North -extent 256x512+0-60 -modulate 83,94,104
sprite Round 256 512 Trees.png -crop 627x1254+627+0 +repage -modulate 88,96,104
sprite Reeds 512 512 Plants.png -crop 602x597+0+0 +repage -modulate 82,92,107
sprite Floating 512 512 Plants.png -crop 608x612+608+0 +repage -modulate 79,86
sprite Herbs 512 512 Plants.png -crop 608x628+0+630 +repage -modulate 88,100
sprite HerbBed 512 512 Plants.png -crop 608x636+608+630 +repage -modulate 78,100
mv -- "$work"/*.rgb "$work"/*.rgba .
