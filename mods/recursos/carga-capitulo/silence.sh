#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
# Miles reads complete MP3 frames. Twelve frames at 44.1 kHz are 313.47 ms.
ffmpeg -loglevel error -nostdin -y -f lavfi -i anullsrc=r=44100:cl=stereo \
    -c:a libmp3lame -b:a 128k -t 0.4 -write_xing 0 -id3v2_version 0 -f mp3 - |
    ffmpeg -loglevel error -nostdin -y -i - -c:a copy -frames:a 12 \
        -write_xing 0 -id3v2_version 0 -map_metadata -1 silence.mp3
