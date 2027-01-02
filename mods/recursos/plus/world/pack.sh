#!/usr/bin/env bash
# Mod 112. Only authors need ImageMagick and the fonts.
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export MAGICK_THREAD_LIMIT=1
serif=DejaVu-Serif-Condensed-Bold
bold=DejaVu-Sans-Condensed-Bold
hand=../lettering/pangolin/Pangolin-Regular.ttf
ink='#311506'
red='#b61715'
magick WorldHD.png -crop 256x256 +repage +adjoin "$work/%d.miff"
declare -A cells words
i=0
while read -r id; do
    cells[$id]="$work/$i.miff"
    ((i+=1))
done <WorldHD.txt

# Keep a compound's hyphen at the end of the first line (KROKO-LANDEPLATZ).
# For phrases, use the space nearest the middle of the translation.
pair() {
    local phrase=$1
    if [[ $phrase != *' '* && $phrase == *-* ]]; then
        printf '%s-\n%s' "${phrase%%-*}" "${phrase#*-}"
        return
    fi
    local mid=$((${#phrase}/2))
    local i
    for ((i=0; i<=mid; ++i)); do
        if [[ ${phrase:mid+i:1} == ' ' ]]; then
            printf '%s\n%s' "${phrase:0:mid+i}" "${phrase:mid+i+1}"
            return
        elif [[ ${phrase:mid-i:1} == ' ' ]]; then
            printf '%s\n%s' "${phrase:0:mid-i}" "${phrase:mid-i+1}"
            return
        fi
    done
    printf '%s' "$phrase"
}

# Fit the ink to a painted sign in the 256px cell. Slanted cards and the
# curved banner require their own baselines. All offsets are from center.
letter() {
    local text=$1 font=$2 color=$3 size=$4 angle=$5 offset=$6 edge=${7:-none} stroke=${8:-0}
    local warp=()
    if [[ $angle == arc ]]; then
        warp=(-resize 1240x196! -virtual-pixel transparent +distort Arc 115 +repage -trim +repage)
        angle=0
    fi
    magick "$sprite" \( -background none -gravity center -font "$font" -pointsize 108 \
        -fill "$color" -stroke "$edge" -strokewidth "$stroke" "label:$text" \
        -trim +repage "${warp[@]}" -resize "$size!" -rotate "$angle" +repage \) \
        -gravity center -geometry "$offset" -composite "$sprite"
}

# Montage sorts by scene number. Check ordering and keep ink inside the
# original alpha silhouette, including on the two tiny shutter notices.
while read -r id; do
    magick "${cells[$id]}" -alpha extract -threshold 50% -depth 8 gray:-
done <WorldText.txt > "$work/shapes"

read -ra languages < labels.tsv
for ((col=1;col<${#languages[@]};col++)); do
    lang=${languages[col]}
    words=()
    while IFS=$'\t' read -r key value; do
        [[ -n "$value" ]] || exit 1
        words[$key]=$value
    done < <(cut -f1,$((col+1)) labels.tsv | tail -n +2)
    sprites=()
    while read -r id; do
        sprite="$work/$id.miff"
        magick "${cells[$id]}" -set scene "${#sprites[@]}" "$sprite"
        sprites+=("$sprite")
        case $id in
            rebirthmural)
                letter "${words[$id]}" "$serif" '#301000' 195x16 0 +0+76 '#fff192' 2 ;;
            la_privatedoor)
                letter "${words[$id]}" "$hand" "$red" 75x21 -8 +2-41 "$red" 3 ;;
            la_swampprivatedoor)
                letter "${words[la_privatedoor]}" "$bold" white 47x11 0 +0-40 ;;
            la_swampbutton)
                letter "${words[$id]}" "$bold" '#ffec9c' 123x42 0 +0+2 '#700706' 6 ;;
            la_swampdoor)
                letter "$(pair "${words[$id]}")" "$bold" "$ink" 44x22 0 -54-54
                letter "${words[la_swampposter]}" "$hand" "$ink" 44x8 -19 +61-21
                letter "${words[la_swampposter_closed]}" "$bold" "$red" 45x9 -19 +65-9 ;;
            la_swampposter)
                letter "${words[$id]}" "$hand" "$ink" 169x35 -6 -2-32 "$ink" 3
                letter "$(pair "${words[la_swampposter_closed]}")" "$hand" "$red" 167x57 -4 +0+33 "$red" 4 ;;
            la_cheesecart)
                letter "$(pair "${words[$id]}")" "$bold" '#a23512' 68x48 0 -58-40 ;;
            la_cheeseware|la_warehousedoor)
                letter "${words[la_cheeseware]}" "$bold" '#ffe552' 92x22 -5 +0-59 ;;
            la_wantedposter)
                letter 09785-45043 DejaVu-Sans-Mono-Bold '#fff6db' 132x16 0 +1+29
                letter "${words[$id]}" "$serif" '#2b1003' 183x38 0 +0+74 '#2b1003' 2 ;;
            la_bogcourt)
                letter 'Bog Court' DejaVu-Serif-Condensed-Bold-Italic '#125520' 182x32 0 +0-91
                letter "${words[$id]}" "$serif" '#125520' 167x21 0 +0+87 ;;
            la_croclanding)
                letter "$(pair "${words[$id]}")" "$hand" '#ffde37' 153x85 -1 +0+2 '#ffde37' 5 ;;
            la_quicksandsign)
                letter "${words[$id]}" "$bold" '#fb4023' 126x31 -3 +0-59 '#471606' 4
                letter "${words[la_quicksandsign_sand]}" "$hand" '#ffcf58' 141x29 -3 +0-19 '#ffcf58' 5 ;;
            la_varnish)
                letter "$(pair "${words[$id]}")" "$serif" "$ink" 143x66 0 -1-12
                letter "${words[la_varnish_quick]}" "$hand" "$red" 132x23 -7 +0+44 "$red" 3 ;;
            la_vinegar)
                letter "${words[$id]}" "$serif" "$red" 152x41 0 +0+0 ;;
            la_accupsign)
                letter "${words[$id]}" "$bold" '#ffe617' 80x22 -4 +0-75 '#701837' 3
                letter "${words[la_accupsign_back]}" "$hand" '#fff5fa' 80x18 0 -7-15 white 2
                letter "${words[la_accupsign_smoke]}" "$hand" '#99ff9b' 82x18 4 -14+38 '#99ff9b' 2 ;;
            la_balltoss)
                letter "${words[$id]}" "$bold" '#ffe348' 99x17 0 +0+92 '#691234' 1 ;;
            la_candyfloss)
                letter "${words[$id]}" "$hand" '#731241' 102x15 0 +0-47 '#fffafa' 2 ;;
            la_fleas)
                letter "$(pair "${words[$id]}")" "$bold" '#ffffbc' 75x33 -21 -46-71 '#104e56' 1 ;;
            la_targetgame)
                letter "${words[$id]}" "$hand" '#084884' 145x17 0 +0-16 '#084884' 3
                letter "${words[$id]}" "$hand" '#084884' 161x21 0 +0+92 '#084884' 3 ;;
            la_roulette)
                letter "${words[$id]}" "$bold" "$red" 178x61 arc +0-66 ;;
            la_strengthtif)
                letter "${words[$id]}" "$bold" '#ffef66' 139x12 0 +0+94 '#671000' 2 ;;
            *) echo "Missing layout for $id" >&2; exit 1 ;;
        esac
    done <WorldText.txt
    magick montage "${sprites[@]}" -background none -tile 6x4 -geometry +0+0 \
        -strip "png32:$work/$lang.png"
    magick "$work/$lang.png" -crop 256x256 +repage -alpha extract -threshold 50% \
        -depth 8 gray:- > "$work/result"
    cmp -n "$(wc -c < "$work/shapes")" "$work/shapes" "$work/result"
    cp "$work/$lang.png" "WorldText.$lang.png"
done
