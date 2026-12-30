#!/bin/sh
set -eu
cd -- "$(dirname -- "$(readlink -f -- "$0")")"
exec python3 -B ../mods/steam.py settings "$@"
