#!/bin/sh
# Exercise a second 68000/video implementation in an isolated MAME profile.
set -eu
cd "$(dirname "$0")/.."
. ./tools/paths.sh
test -s "$bios" || { echo "Set GONEO_BIOS to a Neo Geo BIOS ZIP" >&2; exit 1; }
root="$PWD"
out="$root/build/mame-route"
mkdir -p "$out/snap"
roms=$(mktemp -d "$out/roms.XXXXXX")
trap 'unlink "$roms/neogeo.zip"; rmdir "$roms"' EXIT
ln -s "$bios" "$roms/neogeo.zip"
m68k-neogeo-elf-nm build/sixth.elf > "$out/symbols.txt"
cd "$out"
mame puzzledp -noreadconfig -rompath "$root/dist;$roms" -bios euro \
    -video none -sound none -nothrottle -skip_gameinfo -seconds_to_run 60 \
    -snapshot_directory "$out/snap" -snapview internal -snapsize 320x224 \
    -window -autoboot_delay 6 -autoboot_script "$root/tests/route.lua" > route.log 2>&1 || {
    tail -15 route.log
    exit 1
}
grep 'MAME route passed' route.log || { tail -15 route.log; exit 1; }
