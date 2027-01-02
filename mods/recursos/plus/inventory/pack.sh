#!/usr/bin/env bash
# Mod 108. Typeset only the language-dependent items. Runtime builds
# need neither the authoring fonts nor ImageMagick.
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export MAGICK_THREAD_LIMIT=1
magick InventoryHD.png -crop 256x256 +repage +adjoin "$work/%d.miff"
declare -A cells
i=0
while read -r id; do
    cells[$id]="$work/$i.miff"
    ((i+=1))
done <InventoryHD.txt

# Montage can reorder cells by the source image's scene number. Compare
# the finished silhouettes in index order before publishing each sheet.
: > "$work/shapes"
while read -r id; do
    magick "${cells[$id]}" -alpha extract -threshold 50% -depth 8 gray:- >> "$work/shapes"
done <InventoryText.txt

# Each inscription has a fixed bounding box in the 256px illustration.
# Render at high resolution, then fit the ink rather than the font metrics.
serif=DejaVu-Serif-Condensed-Bold
script=DejaVu-Serif-Condensed-Bold-Italic
bold=DejaVu-Sans-Condensed-Bold
ink='#4c220f'
letter() {
    local value=$1 font=$2 color=$3 size=$4 angle=$5 offset=$6 edge=${7:-none} stroke=${8:-0}
    magick "$sprite" \( -background none -font "$font" -pointsize 140 \
        -fill "$color" -stroke "$edge" -strokewidth "$stroke" "label:$value" \
        -trim +repage -resize "$size!" -rotate "$angle" +repage \) \
        -gravity center -geometry "$offset" -composite "$sprite"
}

declare -A words
read -ra languages < labels.tsv
for ((col=1;col<${#languages[@]};col++)); do
    lang=${languages[col]}
    while read -r key value; do
        [[ -n "$value" ]] || exit 1
        words[$key]=$value
    done < <(cut -f1,$((col+1)) labels.tsv | tail -n +2)
    sprites=()
    while read -r id; do
        sprite="$work/$id.miff"
        magick "${cells[$id]}" -set scene "${#sprites[@]}" "$sprite"
        sprites+=("$sprite")
        case $id in
            Nunmag)
                letter "${words[cover]}" "$serif" '#ffdd40' 139x33 1 -4-62 '#a1200d' 5 ;;
            HighPriestLetter)
                letter "${words[greeting]}" "$script" "$ink" 126x23 -1 +0-63 ;;
            ColaOpen)
                letter "${words[cola]}" "$bold" '#ffed34' 115x43 -90 +17+28 '#710f22' 4 ;;
            ColaFull)
                letter "${words[cola]}" "$bold" '#ffed34' 123x43 -90 -3+25 '#710f22' 4 ;;
            Butter)
                letter "${words[butter]}" "$bold" '#ffe6ad' 118x26 -15 +29+18
                letter "${words[grade]}" "$script" '#ffee9f' 108x14 -14 +4-39 ;;
            GoldPiece)
                letter "${words[coin]}" "$serif" '#73320b' 117x31 0 +0+0 '#ffe47d' 3 ;;
            Magic_Handbook)
                letter "${words[book]}" "$serif" "$ink" 104x19 0 +14-54
                letter "${words[wizards]}" "$serif" "$ink" 104x20 0 +14+48 ;;
            contract)
                letter "${words[contract]}" "$serif" '#581327' 126x31 0 +0-53 ;;
            Forged_Papers)
                letter "${words[documents]}" "$bold" '#0d295b' 91x19 0 +27-32 ;;
            sordidinvite)
                letter "${words[invite]}" "$script" '#a32515' 97x15 0 +0-28
                letter "${words[fort1]}" "$serif" "$ink" 110x21 0 +0-4
                letter "${words[fort2]}" "$serif" "$ink" 106x20 0 +0+20 ;;
            Toy_Soldiers)
                letter "${words[quality]}" "$script" '#a12b0d' 55x12 0 -1+29
                letter "${words[soldiers]}" "$bold" '#a61813' 81x24 0 -1+52 ;;
            WhiskyBottle)
                letter S "$script" '#17542e' 16x18 0 +0-55
                letter S "$script" '#17542e' 23x22 0 +0+39
                letter "${words[whisky]}" "$serif" '#872010' 68x16 0 +0+62 ;;
            mucswampy_map)
                letter "${words[map]}" "$serif" '#25421e' 84x20 0 +0-56 ;;
            *) echo "Missing layout for $id" >&2; exit 1 ;;
        esac
    done <InventoryText.txt
    magick montage "${sprites[@]}" -background none -tile 5x -geometry +0+0 miff:- |
        magick miff:- -background none -gravity northwest -extent 1280x1024 \
        -strip "png32:$work/$lang.png"
    magick "$work/$lang.png" -crop 256x256 +repage -alpha extract -threshold 50% \
        -depth 8 gray:- > "$work/result"
    cmp -n "$(wc -c < "$work/shapes")" "$work/shapes" "$work/result"
    cp "$work/$lang.png" "InventoryText.$lang.png"
done
