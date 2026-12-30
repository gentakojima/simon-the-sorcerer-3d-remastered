#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"

# Mantener este juego separado del resto de programas de Wine.
export WINEPREFIX="${XDG_DATA_HOME:-$HOME/.local/share}/simon3d-gog/wine"
mkdir -p -- "$(dirname -- "$WINEPREFIX")"
export WINEDLLOVERRIDES="winemenubuilder.exe,mscoree,mshtml="
export WINEDEBUG="${WINEDEBUG:--all}"

# El escritorio virtual ofrece al juego su resolución original.
exec wine explorer /desktop=Simon3D,800x600 Simon3D.exe -snafu
