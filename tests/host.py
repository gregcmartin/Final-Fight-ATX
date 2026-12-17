"""Validate the compiled street, port metadata and missing-input behavior on the host."""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
build = root / "build"
data = (build / "map.bin").read_bytes()
assert len(data) == 768 * 14 * 4
assert len((build / "palettes.bin").read_bytes()) == 144 * 32
seen = set()
animated = 0
for tile, attr in struct.iter_unpack(">HH", data):
    assert 16 <= attr >> 8 < 160 and (attr & 255) in (0, 4)
    count = 4 if attr & 4 else 1
    animated += int(count == 4)
    assert tile % count == 0 and 0 < tile <= 0x3FF0 - count
    for i in range(tile, tile + count):
        assert i not in seen
        seen.add(i)
assert len(seen) == 14304 and animated == 1184
chips = [(build / name).read_bytes() for name in ("c1.bin", "c2.bin")]
assert all(len(c) == 1 << 20 for c in chips)
signals = [
    b"".join(c[64 * i : 64 * i + 64] for c in chips) for i in range(0x3FF0, 0x3FFF)
]
assert len(set(signals)) == 15 and all(any(s) for s in signals)
sites = [int(a, 16) for a in (root / "game/word-sites.txt").read_text().split()]
assert len(sites) == 156 and sites == sorted(set(sites))
assert all(x % 2 == 0 and 0x444 <= x < 0x80000 for x in sites)
with tempfile.TemporaryDirectory() as empty:
    probe = subprocess.run(
        [sys.executable, str(root / "game/inputs.py")],
        cwd=empty,
        check=False,
        env={**os.environ, "ROM_DIR": empty},
        text=True,
        capture_output=True,
    )
    assert probe.returncode != 0 and "ffight.zip" in probe.stderr
    assert not list(Path(empty).rglob("*.bin"))
print("Host checks passed for scenery, signals, relocation sites and missing ROMs.")
