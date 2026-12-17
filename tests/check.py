"""Check cartridge containers, map bounds, animation flags and AE scene table."""

import os
import re
from pathlib import Path
from struct import iter_unpack, unpack_from
from zipfile import ZipFile

neo = Path("dist/Austin-Sixth-Scenery.neo").read_bytes()
assert neo[:4] == b"NEO\x01"
sizes = unpack_from("<6I", neo, 4)
assert sizes == (524288, 131072, 131072, 524288, 0, 2097152)
assert len(neo) == sum(sizes) + 4096
offset = 4096
with ZipFile("dist/puzzledp.zip") as cart:
    assert len(cart.namelist()) == 6
    for section, size in zip(("p1", "s1", "m1", "v1"), sizes):
        assert cart.read(f"202-{section}.{section}") == neo[offset : offset + size]
        offset += size
    assert cart.read("202-c1.c1") == neo[offset::2]
    assert cart.read("202-c2.c2") == neo[offset + 1 :: 2]
p = bytearray(neo[4096 : 4096 + sizes[0]])
p[::2], p[1::2] = p[1::2], p[::2]
assert p[0x100:0x107] == b"NEO-GEO"
assert unpack_from(">HI", p, 0x108) == (0x6A54, len(p))
assert unpack_from("<I", neo, 40) == (0x6A54,)
for base in unpack_from(">3I", p, 0x116):
    assert p[base : base + 16] == b"AUSTIN SIXTH    "
data = Path("build/map.bin").read_bytes()
palettes = Path("build/palettes.bin").read_bytes()
assert len(data) == 16 * 48 * 14 * 4 and data in p
assert len(palettes) == 144 * 32 and palettes in p
seen = set()
for tile, attr in iter_unpack(">HH", data):
    assert 16 <= attr >> 8 < 160 and (attr & 255) in (0, 4)
    count = 4 if attr & 4 else 1
    assert tile % count == 0 and tile > 0 and tile + count <= 0x3FF0
    for member in range(tile, tile + count):
        assert member not in seen
        seen.add(member)
assert len(seen) == 14304
signals = [
    neo[offset + 128 * i : offset + 128 * (i + 1)] for i in range(0x3FF0, 0x3FFF)
]
assert all(any(tile) for tile in signals) and len(set(signals)) == 15
if os.environ.get("AE_DIR"):
    root = Path(os.environ["AE_DIR"])
    players = b"".join(
        root.joinpath(f"palettes/pal_{name}_sprite.bin").read_bytes()
        for name in ("guy", "cody", "haggar")
    )
    assert len(players) == 3 * 7 * 32 and players in p
    for row in iter_unpack(">16H", players):
        assert row[-1] == 0xFF and all(pen >> 12 == 15 for pen in row[:-1])
    source = root.joinpath("ffight_ae_introdemos_hijacks.asm").read_text()
    names = re.findall(r"^introdemo_playxy_(\w+)_\d+:", source, re.MULTILINE)
    assert [names.count(n) for n in dict.fromkeys(names)] == [3, 4, 3, 2, 1, 3, 1, 1]
    print("Verified external AE scene table and palettes")
print(
    f"{len(seen)} street tiles, {len(signals)} signal tiles, all palettes and six ROM payloads verified"
)
