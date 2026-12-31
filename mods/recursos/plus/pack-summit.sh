#!/bin/sh
# Mod 095. Convert the painted panels to NetImmerse RGB and RGBA frames.
set -eu
cd -- "$(dirname -- "$0")"/summit

pack() {
    dest=$1
    width=$2
    height=$3
    count=$4
    shift 4
    magick "$@" -alpha off -filter Lanczos -resize "${width}x${height}!" \
        -depth 8 -adjoin "rgb:$dest.rgb"
    test "$(wc -c < "$dest.rgb")" -eq "$((width*height*count*3))"
    sha256sum "$dest.rgb"
}

for sheet in ArcadeColumns ArcadeDoor; do
    pack "$sheet" 512 1024 2 "art/$sheet.png" -crop 2x1@ +repage
done
# The beam and the soffit run at right angles on the model.
pack ArcadeBeam 1024 256 1 art/ArcadeBeams.png -crop 1x2@ +repage -delete 1
pack ArcadeCeiling 256 1024 1 art/ArcadeBeams.png -crop 1x2@ +repage -delete 0 -rotate -90
for sheet in ArcadeFrieze PyramidLedges; do
    pack "$sheet" 1024 512 2 "art/$sheet.png" -crop 1x2@ +repage
done
for sheet in PyramidFace SummitPaving SummitLanding; do
    pack "$sheet" 1024 1024 1 "art/$sheet.png"
done
for sheet in SummitBell ScopeLens; do
    pack "$sheet" 512 512 1 "art/$sheet.png"
done
for sheet in BellCarving ScopeMetal; do
    pack "$sheet" 512 512 2 "art/$sheet.png" -crop 2x1@ +repage
done
pack SummitTimber 256 512 2 art/SummitTimber.png -crop 2x1@ +repage
pack Lever 128 256 1 art/ShaftLever.png -crop 1x2@ +repage -delete 1 -rotate -90
pack Socket 256 128 1 art/ShaftLever.png -crop 1x2@ +repage -delete 0
magick art/ShaftGrille.png -filter Lanczos -resize 256x512! -depth 8 rgba:ShaftGrille.rgba
test "$(wc -c < ShaftGrille.rgba)" -eq 524288
sha256sum ShaftGrille.rgba

pack RingerRobe 256 512 3 art/RingerRobe.png -crop 3x1@ +repage
pack RingerTrim 256 256 4 art/RingerTrim.png -crop 2x2@ +repage
pack RingerDetails 256 128 4 art/RingerDetails.png -crop 2x2@ +repage
pack MalletHead 512 512 2 art/RingerMallet.png -crop 2x2@ +repage -delete 2,3
pack MalletGrip 256 512 1 art/RingerMallet.png -crop 1x2@ +repage -delete 0 -rotate 90

# Eleven expressions occupy sixteen image records. Anchor the folds of
# the hat and the cheeks to one painting through the entire animation.
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
for pose in Face Blink; do
    magick "art/Ringer$pose.png" -alpha off -filter Lanczos -resize 512x256! "$work/$pose.png"
done
for lid in half closed; do
    bottom=143
    if test "$lid" = half; then bottom=113; fi
    magick "$work/Face.png" "$work/Blink.png" \
        \( -size 512x256 xc:black -fill white -draw "rectangle 153,84 359,$bottom" -blur 0x2 \) \
        -compose Over -composite "$work/$lid.png"
done

mouth() {
    # Crop around the lip line, feather the skin at the perimeter and fit
    # the original speech pose without moving the nose or the eyes.
    radius=$(($4/3 + 4))
    magick "$work/$1.png" \
        \( "$work/$2.png" -crop 224x128+144+128 +repage -filter Lanczos \
           -resize "$(($3*224/128))x$(($4*128/76))!" -gravity center \
           -background '#dc9270' -extent 512x384 -gravity North -crop 512x256+0+0 +repage \) \
        \( -size 512x256 xc:black -fill white \
           -draw "rectangle 200,$((192-radius)) 312,$((192+radius))" -blur 0x3 \) \
        -compose Over -composite -alpha off -depth 8 rgb:-
}

still() {
    magick "$work/$1.png" -depth 8 rgb:-
}

{
    still Face
    mouth Face Blink 128 25
    mouth Face Blink 124 44
    still half
    still closed
    mouth Face Blink 120 34
    mouth half Blink 128 44
    mouth closed Blink 128 76
    mouth closed Face 110 64
    mouth closed Face 94 68
    mouth closed Blink 90 23
} > "$work/RingerFace.rgb"
test "$(wc -c < "$work/RingerFace.rgb")" -eq "$((512*256*3*11))"
mv "$work/RingerFace.rgb" .
sha256sum RingerFace.rgb
