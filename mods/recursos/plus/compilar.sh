#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
build=$(mktemp -d)
trap 'rm -f -- "$build/strings.inc" "$build/spanish.inc"; rmdir -- "$build"' EXIT
python3 -B ../../localization.py > "$build/strings.inc"
python3 -B ../../spanish.py > "$build/spanish.inc"
sed 's/No se pudo iniciar/Could not start/g;s/Simon3D\.exe/SimonPlus.exe/g' ../mando/SimonMando.c | \
    "${CC:-i686-w64-mingw32-gcc-posix}" -std=c11 -Os -Wall -Wextra -Werror \
    -I../mando -DREMASTERED -mwindows -s -Wl,--no-insert-timestamp -x c - -lxinput1_4 -o SimonPadPlus.exe
"${CC:-i686-w64-mingw32-gcc-posix}" -I"$build" -std=c11 -O2 -static-libgcc -Wall -Wextra -Werror -shared -s \
    -Wl,--kill-at,--no-insert-timestamp adapter.c adapter.def -lddraw -ldxguid -lgdi32 \
    -luser32 -lcomctl32 -lmsimg32 -lwindowscodecs -lole32 -luuid -lxinput1_4 -lm -o s3dfx.dll
sha256sum SimonPadPlus.exe s3dfx.dll
