#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
. ./tools/paths.sh
test -s "$bios" || { echo "Set GONEO_BIOS to a Neo Geo BIOS ZIP" >&2; exit 1; }
export SIXTH_DIR="$PWD"
SIXTH_EXPECTED=
if [ -n "${AE_DIR:-}" ]; then
    AE_DIR=$(cd "$AE_DIR" && pwd)
    export AE_DIR
    SIXTH_EXPECTED=$(python3 tests/reference.py)
fi
export SIXTH_EXPECTED
mkdir -p build/frames
m68k-neogeo-elf-nm build/sixth.elf > build/symbols.txt
python3 - "$repo" <<'PY'
import json, sys
from pathlib import Path
test = Path('tests/sixth_test.go').resolve()
virtual = Path(sys.argv[1]).resolve() / 'internal/neogeo' / test.name
Path('build/test-overlay.json').write_text(json.dumps({'Replace':{str(virtual):str(test)}}))
PY
cd "$repo"
go test -count=1 -overlay="$SIXTH_DIR/build/test-overlay.json" ./internal/neogeo \
    -run '^TestSixthStreet$' -v -args -cart "$SIXTH_DIR/dist/puzzledp.zip" \
    -bios "$bios" -shots "$SIXTH_DIR/build/frames"
