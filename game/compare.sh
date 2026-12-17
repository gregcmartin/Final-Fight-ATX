#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./tools/paths.sh
root=$PWD
dir="$root/build/world/compare"
mkdir -p "$dir"
cd "$dir"
test -s "$bios" || { echo "Set GONEO_BIOS to your Neo Geo BIOS ZIP" >&2; exit 1; }
roms=$(mktemp -d "$dir/roms.XXXXXX")
ln -s "$bios" "$roms/neogeo.zip"
trap 'unlink "$roms/neogeo.zip"; rmdir "$roms"' EXIT
for i in 0 1 2; do
: >"cps$i.csv"
: >"neo$i.csv"
for set in ffight tophuntr; do
   if [ "$set" = ffight ]; then
      set -- -rompath "$ROM_DIR" -autoboot_delay 1
   else
      set -- -rompath "$root/dist;$roms" -bios euro -autoboot_delay 6
   fi
   CHOICE=$i mame "$set" "$@" -noreadconfig -video none -sound none -nothrottle -skip_gameinfo \
       -seconds_to_run 36 -window -autoboot_script "$root/game/compare.lua" > "$set$i.log" 2>&1 &
done
wait
done
python3 "$root/game/compare.py"
