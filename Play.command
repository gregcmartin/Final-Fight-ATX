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
[[ -s dist/tophuntr.zip ]] || make game-cart
profile="$PWD/build/fight-profile"
mkdir -p "$profile"
print "Final Fight   /   Austin Sixth Street   /   Neo Geo"
print "5 inserts a credit. Press 1 to start or add two credits and press 2 for co-op."
print "P1   Arrows to move, Z to attack, X to jump, Z + X for the special."
print "P2   I J K L to move, Q to attack, W to jump."
print "The emulator lists the cartridge by its compatible Top Hunter layout."
HOME="$profile" exec "$emu" -bios "$bios" -region euro -resume=false -scale 4 -upscale 1 "$@" "$PWD/dist/tophuntr.zip"
