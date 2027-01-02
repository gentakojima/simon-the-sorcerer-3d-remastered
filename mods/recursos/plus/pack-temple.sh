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
    if [ "$dest" = TempleTorches ]; then
        # Light the same carving at all three levels. Coordinates use the
        # original 64 x 128 grid. The glow narrows towards the pendant,
        # leaving the masonry below row 69 unchanged in every frame.
        set -- "$@" -evaluate multiply 0.85 -duplicate 2 -append -fx '
            phase = floor(3*j/h);
            dx = abs((i+.5)*64/w-32);
            dy = (j+.5)*384/h-128*phase;
            spread = min(18-.07*dy,min(27-.28*dy,49-.70*dy));
            mask = clamp((spread-dx)/3+.5)*clamp((70-dy)/2);
            shine = phase==0 ? .17+.0045*dy+.09*max(0,3-abs(34-dy))+.02*max(0,dy-52)
                             : phase==1 ? .15 : 0;
            u+(u+.035)*mask*shine'
    fi
    # Stack the panels in material order. For horizontal repeats, measure
    # the painted margin on each side in output pixels. Leave the continuous
    # mortar joints in the original stonework and all separate panels alone.
    case "$dest" in
        TempleDado)     edges='lhs = floor(4*j/h)==2 ? 3 : 7; rhs = lhs;' ;;
        TempleBands)    edges='lhs = j<h/4 ? 6 : (j<3*h/4 ? 4 : 0); rhs = 2*lhs;' ;;
        TempleChambers) edges='lhs = 5; rhs = 7;' ;;
        TempleTrim)     edges='lhs = j<h/2 ? 5 : 0; rhs = j<h/2 ? 6 : 0;' ;;
        TempleFrieze)   edges='lhs = j>=2*h/3 ? 4 : 0; rhs = j>=2*h/3 ? 6 : 0;' ;;
        TempleLintels)  edges='lhs = j>=3*h/4 ? 2 : 0; rhs = lhs;' ;;
        TemplePlinths)  edges='lhs = j<h/4 ? 5 : 0; rhs = lhs;' ;;
        TempleCorners)  edges='lhs = floor(4*j/h)%2==0 ? 3 : 0; rhs = lhs;' ;;
        TempleTorches)  edges='lhs = 5; rhs = lhs;' ;;
        TempleBrazier)  edges='lhs = j<h/2 ? 5 : 0; rhs = lhs;' ;;
        *) edges='' ;;
    esac
    if [ -n "$edges" ]; then
        set -- "$@" -append -fx "$edges
            offset = i < w/2 ? i : i-w;
            (offset < -rhs || offset >= lhs) ? u :
                (u.p{w-rhs-1,j}*(lhs-offset) +
                 u.p{lhs,j}*(rhs+1+offset))/(lhs+rhs+1)"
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
pack TempleColumnCap 512 512 1 TempleTorchTrim.png -crop 2x1@ +repage -delete 1
pack TempleBrazier 512 256 2 TempleTorchTrim.png -crop 2x1@ +repage -delete 0 \
    -crop 1x2@ +repage
pack TempleTorches 512 1024 3 TempleTorches.png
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
