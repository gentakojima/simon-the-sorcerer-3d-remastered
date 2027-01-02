#!/usr/bin/env bash
# 115. The installer uses the packed pixels and needs no external programs.
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export MAGICK_THREAD_LIMIT=1
# Trim atlas boundaries before resampling so adjacent tiles cannot bleed.
strip() {
    local file=$1 size=$2
    shift 2
    magick "$@" +repage -shave 2x2 -alpha off -resize "$size!" -append -depth 8 "rgb:$file.rgb"
}
strip Seat 256x512 Seat.png -crop 2x2@
strip Details 256x256 Details.png -crop 2x1@
strip Columns 512x1024 Columns.png -crop 1024x1024+0+0 +repage -crop 2x1@
strip Plinths 256x256 Columns.png -crop 1024x512+0+1024 +repage -crop 2x1@
strip Dais 512x512 Dais.png -crop 2x2@ +repage -delete 3
strip Rim 512x256 Dais.png -crop 2x2@ +repage -delete 0-2 -crop 1x2@ +repage

# The letter is close enough to read. Let the language determine the line
# breaks and use the same baselines on the cutscene and inventory models.
while IFS=$'\t' read -r lang greeting a b c d farewell author recipient; do
    font=../lettering/uncialantiqua/UncialAntiqua-Regular.ttf
    if [[ $lang = ru ]]; then font=../lettering/triodion/Triodion-Regular.ttf; fi
    if [[ $lang = pl ]]; then font=DejaVu-Serif-Condensed-Italic; fi
    ink='#331d11'
    magick -background none -fill "$ink" -font DejaVu-Serif-Condensed -pointsize 49 -interline-spacing 4 \
        -stroke "$ink" -strokewidth 0.85 -size 920x -gravity northwest \
        "caption:$a" "caption:$b" "caption:$c" "caption:$d" \
        -bordercolor none -border 0x11 -append -resize '920x1520!' "$tmp/body.miff"
    magick Paper.png -resize 1024x2048! -gravity north -fill "$ink" \
        -font "$font" -pointsize 68 -annotate +0+54 "$greeting" \
        "$tmp/body.miff" -geometry +0+186 -composite \
        -font DejaVu-Serif-Condensed-Italic -pointsize 48 -annotate +0+1735 "$farewell" \
        -font "$font" -pointsize 82 -annotate +0+1825 "$author" \
        -resize 512x1024! -depth 8 "rgb:Letter.$lang.rgb"
    # The verso is upside down in the character's hand.
    magick Paper.png -resize 1024x2048! -gravity north \
        \( -background none -fill "$ink" -font "$font" -pointsize 98 "label:$recipient" \
           -splice 0x32 -stroke "$ink" -strokewidth 4 -draw 'bezier 10,10 80,35 160,0 272,22' \
           -rotate 176 \) -geometry +0+173 -composite \
        -resize 256x512! -depth 8 "rgb:Back.$lang.rgb"
done < letters.tsv
