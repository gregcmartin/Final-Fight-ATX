#!/bin/zsh
# Keep NVRAM and auto-resume isolated from games sharing this socket layout.
set -eu
cd "${0:A:h}"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
. ./tools/paths.sh
emu="${GONEO:-$(command -v goneo || print "$repo/goneo")}"
if [[ ! -x "$emu" || ! -f "$bios" ]]; then
    print -u2 "Set GONEO to your goneo executable and GONEO_BIOS to your neogeo.zip."
    exit 1
fi
[[ -s dist/puzzledp.zip ]] || make cart
profile="$PWD/build/tour-profile"
mkdir -p "$profile"
print "Austin Sixth Street  /  Neo Geo scenery test"
print "Left/right pan   Up/down hold for bonus views"
print "Z auto   X hold for fast   C next block   V Lamar"
print "The emulator displays the name of the compatible cartridge layout."
HOME="$profile" exec "$emu" -bios "$bios" -region euro -resume=false -scale 4 -upscale 1 "$@" "$PWD/dist/puzzledp.zip"
