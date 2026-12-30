#!/bin/sh
# 088 and 089. Cut each atlas in reading order. Individual NIF materials
# use power-of-two dimensions, and several strips repeat twice on a sheet.
set -eu
cd -- "$(dirname -- "$0")"

pack() {
    dest=$1
    width=$2
    height=$3
    count=$4
    shift 4
    set -- "$@" -alpha off -filter Lanczos -resize "${width}x${height}!"
    if [ "$dest" = TempleDado ]; then
        # Stack the four squares. Interpolate across each horizontal wrap
        # from the first clean columns, keeping the painted mortar in place.
        # The third panel's fine fret comes closer to the edge than the rest.
        set -- "$@" -append -fx '
            margin = floor(j/w)==2 ? 3 : 7;
            offset = i < w/2 ? i : i-w;
            (offset < -margin || offset >= margin) ? u :
                (u.p{w-margin-1,j}*(margin-offset) +
                 u.p{margin,j}*(margin+1+offset))/(2*margin+1)'
    fi
    magick "$@" -depth 8 -adjoin "rgb:$dest.rgb"
    test "$(wc -c < "$dest.rgb")" -eq "$((width*height*count*3))"
    sha256sum "$dest.rgb"
}

pack RebirthFloor 1024 1024 1 RebirthFloor.png
for sheet in TempleWalk TempleDado TempleTrim TempleRamp TempleDetails TempleCorners TempleSlabs \
             FlybyCaps FlybyStones FlybyCircle; do
    pack "$sheet" 512 512 4 "$sheet.png" -crop 2x2@ +repage
done
for sheet in TempleBands TempleChambers TemplePassages TempleJambs; do
    pack "$sheet" 512 1024 4 "$sheet.png" -crop 4x1@ +repage
done
for sheet in TempleSides TempleDoors; do
    pack "$sheet" 256 512 4 "$sheet.png" -crop 4x1@ +repage
done
for sheet in TempleLintels TemplePlinths TempleBeams; do
    pack "$sheet" 512 256 4 "$sheet.png" -crop 2x2@ +repage
done
pack TempleBlueWalk 512 512 2 TempleBlueWalk.png -crop 2x2@ +repage -delete 0,3
pack TempleBlueStrip 512 256 1 TempleBlueWalk.png -crop 50%x25%+0+0 +repage
pack TempleInlays 512 512 2 TempleInlays.png -crop 2x2@ +repage -delete 2,3
pack TemplePaths 512 256 2 TempleInlays.png -crop 2x2@ +repage -delete 0,1 \
    -crop 100%x50%+0+0 +repage
pack TempleMosaics 1024 1024 2 TempleMosaics.png -crop 2x1@ +repage
pack TempleFrieze 256 1024 3 TempleFrieze.png -crop 4x1@ +repage -delete 3
pack TempleColumn 512 1024 1 TempleFrieze.png -crop 4x1@ +repage -delete 0-2
pack TempleEye 1024 512 1 TempleDeath.png -crop 1x2@ +repage -delete 1
pack TempleDeath 1024 512 1 TempleDeath.png -crop 1x2@ +repage -delete 0
pack TempleWisdom 1024 1024 1 TempleWisdom.png
pack TempleFaith 1024 1024 1 TempleFaith.png

pack FlybyPillars 512 1024 2 FlybyPillars.png -crop 2x1@ +repage
pack FlybyLintels 1024 512 2 FlybyLintels.png -crop 1x2@ +repage
# The plinth below the warrior uses the plain section of the circle's rim.
pack FlybyPlinth 512 512 1 FlybyCircle.png -gravity SouthEast -crop 50%x50%+0+0 \
    +repage -gravity Center -crop 100%x54%+0+0 +repage

# Letter only the small inset panels. Keep one copy of each painted wall.
packer=$(mktemp)
trap 'rm -f -- "$packer"' EXIT
flags=$(pkg-config --cflags --libs cairo)
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror pack-murals.c $flags -o "$packer"
"$packer"
sha256sum *.band.rgb
