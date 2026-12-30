#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
export WINEPREFIX="${XDG_DATA_HOME:-$HOME/.local/share}/simon3d-gog/wine"
export WINEDLLOVERRIDES='ddraw=n,b;winemenubuilder.exe,mscoree,mshtml='
export WINEDEBUG="${WINEDEBUG:--all}"
export DXVK_CONFIG="${DXVK_CONFIG:-d3d9.presentInterval = 0; d3d9.maxFrameRate = 60}"
export D7VK_LOG_LEVEL="${D7VK_LOG_LEVEL:-error}"
exec python3 -B ../mods/plus.py 1920x1080
