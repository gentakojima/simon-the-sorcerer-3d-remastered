#!/bin/sh
# Pack the generated atlas in the uncompressed, four-plane SGI format
# consumed by the engine's existing HUD texture loader.
set -eu
cd -- "$(dirname -- "$0")"
mkdir -p Hud
frame() {
    magick Hud.png -crop "558x532+$2+42" +repage -resize '512x512!' \
        -depth 8 -compress None "sgi:Hud/$1.rgba"
}
frame groatsbox 17
frame lookatbox 608
frame inhandbox 1200
digit=0
for center in 107 277 445 623 798 975 1154 1330 1500 1673; do
    magick Hud.png -crop "160x182+$((center-80))+663" +repage \
        -gravity center -background none -extent 182x182 -resize 128x128 \
        -depth 8 -compress None "sgi:Hud/num$digit.rgba"
    digit=$((digit+1))
done
