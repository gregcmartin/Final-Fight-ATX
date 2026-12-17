#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./tools/paths.sh
test -s "$bios" || { echo "Set GONEO_BIOS to your Neo Geo BIOS ZIP" >&2; exit 1; }
export GAME_DIR="$PWD"
mkdir -p build/world/frames
overlay=$(mktemp "$PWD/build/world/overlay.XXXXXX")
trap 'unlink "$overlay"' EXIT
python3 - "$repo" "$overlay" <<'PY'
import json, sys
from pathlib import Path
test=Path('game/world_test.go').resolve()
virtual=Path(sys.argv[1]).resolve()/'internal/neogeo'/test.name
Path(sys.argv[2]).write_text(json.dumps({'Replace':{str(virtual):str(test)}}))
PY
if [ -n "${TRANSITIONS:-}" ]; then
    STREET_X=$(awk '$3=="street_x" {print $1}' build/world/game.nm)
    export STREET_X
fi
cd "$repo"
go test -count=1 -overlay="$overlay" ./internal/neogeo -run '^TestWorld$' -v -args -cart "$GAME_DIR/dist/tophuntr.zip" -bios "$bios" -shots "$GAME_DIR/build/world/frames"
