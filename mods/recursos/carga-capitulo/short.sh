#!/bin/sh
# 048. Keep the final two attacks of the local recording at the original pitch.
set -eu
cd -- "$(dirname -- "$0")"
source_file=${2:-../../../originales/003_carga_silenciosa/Music/loading.mp3}
if [ ! -f "$source_file" ] && [ "$#" -lt 2 ]; then
    source_file="../../../Simon the Sorcerer 3D/Music/loading.mp3"
fi
printf '%s  %s\n' f904e19f983f3e298ecd7ed98db4a3987dbf5dbdbd2778573ea6b3848c2fa673 "$source_file" | sha256sum -c - >&2
ffmpeg -v error -n -i "$source_file" \
    -af 'atrim=start=5.318:end=6.575,asetpts=PTS-STARTPTS,afade=t=in:d=0.014,afade=t=out:st=0.697:d=0.560:curve=hsin' \
    -ar 44100 -ac 2 -c:a libmp3lame -b:a 128k -write_xing 0 -id3v2_version 0 -map_metadata -1 \
    "${1:-short-new.mp3}"
sha256sum "${1:-short-new.mp3}"
