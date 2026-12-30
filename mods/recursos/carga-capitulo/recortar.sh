#!/bin/sh
# Genera otra copia de la edición corta desde la grabación original de GOG.
set -eu
cd -- "$(dirname -- "$0")"
origen="../../../originales/003_carga_silenciosa/Music/loading.mp3"
if [ ! -f "$origen" ]; then
    origen="../../../Simon the Sorcerer 3D/Music/loading.mp3"
fi
printf '%s  %s\n' f904e19f983f3e298ecd7ed98db4a3987dbf5dbdbd2778573ea6b3848c2fa673 "$origen" | sha256sum -c - >&2
ffmpeg -v error -n -i "$origen" -filter_complex \
    "[0:a]asplit=2[ini][fin];[ini]atrim=start=0.035:end=1.145,asetpts=PTS-STARTPTS,afade=t=in:d=0.012[a];[fin]atrim=start=6.770:end=8.180,asetpts=PTS-STARTPTS,afade=t=out:st=1.09:d=0.32[b];[a][b]acrossfade=d=0.14:c1=qsin:c2=qsin,volume=-0.7dB" \
    -ar 44100 -ac 2 -c:a libmp3lame -b:a 128k -write_xing 0 -id3v2_version 0 -map_metadata -1 \
    "${1:-capitulo-nuevo.mp3}"
sha256sum "${1:-capitulo-nuevo.mp3}"
