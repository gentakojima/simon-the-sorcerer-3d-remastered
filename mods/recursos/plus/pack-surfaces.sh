#!/bin/sh
# Convert the painted UV maps to top-down RGB or RGBA for NiRawImageData.
set -eu
cd -- "$(dirname -- "$0")"
pack() {
    magick "$1.png" -alpha off -filter Lanczos -resize "$2!" -depth 8 "rgb:$1.rgb"
    test "$(wc -c < "$1.rgb")" -eq "$3"
    sha256sum "$1.rgb"
}
pack AltarMask 1024x1024 3145728
pack GateStone 512x1024 1572864
pack GateHedge 512x512 786432
pack RoomWall 1024x1024 3145728
pack Sanctum 1024x1024 3145728
pack Sanctum.es 1024x1024 3145728
# 109 changes just the inset on 072. Keep the same 128 rows as pack-murals.c.
magick Sanctum.es.png Sanctum.es.109.png -geometry +164+823 -compose over -composite \
    -alpha off -filter Lanczos -resize 1024x1024! -depth 8 -crop 1024x128+0+646 +repage \
    rgb:Sanctum.es.109.band.rgb
test "$(wc -c < Sanctum.es.109.band.rgb)" -eq 393216
sha256sum Sanctum.es.109.band.rgb
pack TowerSky 1024x1024 3145728
pack Jamb 512x1024 1572864
pack Lintel 1024x512 1572864
pack JambTrim 512x1024 1572864
pack Sandstone 512x1024 1572864
pack PyramidRail 1024x256 786432
pack TreeFloor 1024x1024 3145728
pack TreeCoping 1024x512 1572864
pack TreePanel 1024x512 1572864
pack TreeStair 1024x512 1572864
pack TreeBand 512x256 393216
pack JudasFront 2048x1024 6291456
pack JudasGable 512x1024 1572864
pack JudasWall 1024x1024 3145728
pack JudasRoof 1024x512 1572864
pack JudasSign 512x256 393216
pack JudasEarth 1024x1024 3145728
pack Waypost 256x1024 786432
pack VillageFront 2048x1024 6291456
magick VillageSigns.png -alpha off -crop 1x3@ +repage -filter Lanczos -resize 512x256! -depth 8 -adjoin rgb:VillageSigns.rgb
test "$(wc -c < VillageSigns.rgb)" -eq 1179648
sha256sum VillageSigns.rgb
# Split the two painted tiles in reading order for the game's separate materials.
pair() {
    magick "$1.png" -alpha off -crop 2x1@ +repage -filter Lanczos -resize "$2!" -depth 8 -adjoin "rgb:$1.rgb"
    test "$(wc -c < "$1.rgb")" -eq "$3"
    sha256sum "$1.rgb"
}
pair TreePost 512x512 1572864
pair JudasTimber 512x1024 3145728
magick JudasTimber.png -alpha off -crop 2x1@ +repage -delete 1 -filter Lanczos -resize 256x256! -depth 8 rgb:JudasSeat.rgb
test "$(wc -c < JudasSeat.rgb)" -eq 196608
sha256sum JudasSeat.rgb
pack ChurchStone 1024x1024 3145728
pack BellTower 1024x1024 3145728
pack ChurchSlate 512x512 786432
pack ChurchVent 512x1024 1572864
pack Ravine 512x1024 1572864
pack RavineLedge 512x1024 1572864
pack RavineShelf 512x512 786432
pack RavineFalls 512x512 786432
# The original flyby stores partial tiles as independent materials.
tile() {
    magick "$1.png" -alpha off -gravity "$2" -crop "$3+0+0" +repage \
        -filter Lanczos -resize "$5!" -depth 8 "rgb:$4.rgb"
    test "$(wc -c < "$4.rgb")" -eq "$6"
    sha256sum "$4.rgb"
}
tile ChurchStone West 50%x100% ChurchHalf 512x1024 1572864
tile BellTower Center 50%x100% ChurchPillar 256x512 393216
tile ChurchStone SouthWest 50%x50% ChurchPlatform 512x512 786432
tile Ravine North 100%x50% RavineTop 512x512 786432
# The blue panes transmit more light than the amber inlays. Lead, pillars
# and the stone outside the arch are opaque, including the mortar joints.
for pane in Glass GlassKnots; do
    magick "$pane.png" -alpha off -filter Lanczos -resize 1024x1024! \
        -alpha set -channel A -fx 'b>r && b>g ? 1-0.42*min(1,(b-r)*2.2)*min(1,b*1.6) : (i>344 && i<686 && j>303 && j<816 && g>0.57 && r>0.73 && b<0.44 ? 0.81 : 1)' \
        +channel -depth 8 "rgba:$pane.rgba"
    test "$(wc -c < "$pane.rgba")" -eq 4194304
    sha256sum "$pane.rgba"
done
