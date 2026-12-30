#!/bin/sh
set -eu
exec python3 -B "$(dirname -- "$(readlink -f -- "$0")")/mods/steam.py" "$@"
