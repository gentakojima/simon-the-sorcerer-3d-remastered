#!/bin/sh
# Convert the square illustration to two top-down RGB textures for NiRawImageData.
set -eu
cd -- "$(dirname -- "$0")"
tmp=$(mktemp -d)
trap 'rm -f -- "$tmp/gate.rgb"; rmdir -- "$tmp"' EXIT
magick FlybyDoor.png -alpha off -filter Lanczos -resize 1024x1024 -depth 8 \
    -crop 512x1024 +repage -adjoin "rgb:$tmp/gate.rgb"
test "$(wc -c < "$tmp/gate.rgb")" -eq 3145728
install -m 644 "$tmp/gate.rgb" FlybyDoor.rgb
sha256sum FlybyDoor.rgb
