#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
"${CC:-i686-w64-mingw32-gcc-posix}" -std=c11 -Os -Wall -Wextra -Werror \
    -mwindows -s -Wl,--no-insert-timestamp SimonMando.c -lxinput1_4 -o SimonMando.exe
sha256sum SimonMando.exe
