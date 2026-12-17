#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./tools/paths.sh
root="$PWD"
mkdir -p build/world/menus
cd build/world/menus
for i in 0 1; do
  TWO="$i" mame ffight -rompath "$ROM_DIR" -noreadconfig -video none -sound none \
     -nothrottle -skip_gameinfo -seconds_to_run 19 -snapshot_directory "$PWD" \
     -snapview internal -snapsize 384x224 -window -autoboot_delay 1 \
     -autoboot_script "$root/game/menus.lua" >"source-$i.log" 2>&1
  grep 'Captured' "source-$i.log"
done
