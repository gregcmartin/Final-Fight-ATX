# shellcheck shell=sh
# Source from the project root. Make paths absolute before changing directories.
ROM_DIR=${ROM_DIR:-roms}
case "$ROM_DIR" in /*) ;; *) ROM_DIR="$PWD/$ROM_DIR" ;; esac
bios=${GONEO_BIOS:-$ROM_DIR/neogeo.zip}
case "$bios" in /*) ;; *) bios="$PWD/$bios" ;; esac
repo=${GONEO_DIR:-$PWD/../goneogeo}
case "$repo" in /*) ;; *) repo="$PWD/$repo" ;; esac
export ROM_DIR
