#!/bin/sh
set -eu
root=$(dirname -- "$(readlink -f -- "$0")")
# Keep existing development saves in their original GOG copy.
legacy="$root/Simon the Sorcerer 3D"
if [ "$#" -eq 0 ] && [ ! -e "$root/Simon the Sorcerer 3D Remastered/versions/gog/Game" ] &&
   [ -f "$legacy/.remastered-huellas.json" ] && [ -x "$legacy/Jugar.sh" ]; then
    exec "$legacy/Jugar.sh"
fi
exec python3 -B "$root/mods/steam.py" play --gog "$@"
