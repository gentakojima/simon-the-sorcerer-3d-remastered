#!/bin/sh
set -eu
cd -- "$(dirname -- "$0")"
packer=$(mktemp)
trap 'rm -f -- "$packer"' EXIT
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror pack-signs.c -lcairo -o "$packer"
"$packer"
sha256sum Ways.*.rgb Welcome.*.rgb Wayboard.rgb
