#!/bin/sh
# Build the six chapter cards for each language from the Remastered artwork.
# Build dependencies only: a C compiler, Cairo headers and DejaVu fonts.
set -eu
cd -- "$(dirname -- "$0")"
packer=$(mktemp)
trap 'rm -f -- "$packer"' EXIT
"${HOSTCC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror pack-chapter.c -lcairo -o "$packer"
"$packer" "$@"
