"""Package our program, graphics and silent sound driver for NeoSD and goneo."""

import hashlib
import struct
import zipfile
from pathlib import Path

build = Path("build")
out = Path("dist")
out.mkdir(exist_ok=True)
sizes = (0x80000, 0x20000, 0x20000, 0x80000, 0x100000, 0x100000)
program = (build / "p1.bin").read_bytes()
assert program[0x100:0x107] == b"NEO-GEO"
ngh = int.from_bytes(program[0x108:0x10A], "big")
assert ngh == 0x6A54
p = bytearray(program.ljust(sizes[0], b"\xff"))
# ngdevkit defaults to a full MiB. Report the actual physical P1 size.
struct.pack_into(">I", p, 0x10A, len(p))
for offset in struct.unpack_from(">3I", p, 0x116):
    assert 0 < offset <= len(program) - 16
    p[offset : offset + 16] = b"AUSTIN SIXTH".ljust(16)
p[::2], p[1::2] = p[1::2], p[::2]
s = bytes(sizes[1])  # leave the FIX plane clear
m = (build / "m1.bin").read_bytes()
v = bytes(sizes[3])
c1, c2 = [(build / f"c{i}.bin").read_bytes() for i in (1, 2)]
roms = p, s, m, v, c1, c2
assert tuple(map(len, roms)) == sizes
c = bytearray(len(c1) + len(c2))
c[::2], c[1::2] = c1, c2
header = struct.pack(
    "<4s10I33s17s",
    b"NEO\x01",
    len(p),
    len(s),
    len(m),
    len(v),
    0,
    len(c),
    2026,
    0,
    0,
    ngh,
    b"Austin Sixth - Scenery",
    b"Homebrew",
)
neo = out / "Austin-Sixth-Scenery.neo"
neo.write_bytes(header.ljust(4096, b"\0") + p + s + m + v + c)
# This driver has the same six socket sizes. No commercial ROM data is used.
archive = out / "puzzledp.zip"
with zipfile.ZipFile(archive, "w") as z:
    for name, data in zip(("p1", "s1", "m1", "v1", "c1", "c2"), roms):
        info = zipfile.ZipInfo(f"202-{name}.{name}", (2026, 1, 1, 0, 0, 0))
        z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED)
with (out / "SHA256SUMS").open("w") as manifest:
    for f in (neo, archive):
        print(
            hashlib.sha256(f.read_bytes()).hexdigest(), f.name, sep="  ", file=manifest
        )
        print(f, f.stat().st_size)
