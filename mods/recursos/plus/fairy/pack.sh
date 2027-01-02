#!/bin/sh
# 111. Keep the face animation in FairAnimFrame order. The model and the
# forest guide read the same costume textures in fairy.nif image order.
set -eu
cd -- "$(dirname -- "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
magick Expressions.png -crop 4x4@ +repage -resize 256x256! -depth 8 "$work/f%02d.png"
magick Costume.png -crop 4x3@ +repage -shave 2x2 -resize 256x256! -depth 8 "$work/c%02d.png"
# Stock LoadImage expects indexed, bottom-up Windows bitmaps.
for i in $(seq 0 15); do
    f=$(printf %02d "$i")
    magick "$work/f$f.png" -alpha off +dither -colors 256 -type palette \
        -compress none -depth 8 "BMP3:$work/$f.bmp"
    test "$(wc -c < "$work/$f.bmp")" -eq 66614
done
cat "$work"/*.bmp > "$work/Faces.bmpseq"
magick "$work/c11.png" "$work/c02.png" "$work/c04.png" "$work/c03.png" \
    "$work/c08.png" "$work/c05.png" "$work/c06.png" "$work/c07.png" "$work/f00.png" \
    -alpha off -depth 8 -adjoin "rgb:$work/Costume.rgb"
# Isolate the painted golden rim, wing veins and the feathered pentagon
# from their violet backing. The dress fills its entire mesh.
for cell in 09 01 10; do
    case "$cell" in
        09) mask='(max(r,g)-0.30)*4.0' ;;
        01) mask='(g-0.27)*3.1' ;;
        10) mask='(g-0.24)*1.34' ;;
    esac
    magick "$work/c$cell.png" -alpha set -channel A -fx "$mask" +channel \
        -depth 8 "rgba:$work/$cell.rgba"
done
magick "$work/c00.png" -alpha opaque -depth 8 "rgba:$work/00.rgba"
cat "$work/09.rgba" "$work/01.rgba" "$work/10.rgba" "$work/00.rgba" > "$work/WingsAndMagic.rgba"
test "$(wc -c < "$work/Costume.rgb")" -eq 1769472
test "$(wc -c < "$work/WingsAndMagic.rgba")" -eq 1048576
for file in Costume.rgb WingsAndMagic.rgba Faces.bmpseq; do
    cp "$work/$file" "$file"
    sha256sum "$file"
done
