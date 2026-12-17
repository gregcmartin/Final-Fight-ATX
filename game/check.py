"""Cross-check every cartridge region against the emulator socket archive."""

import hashlib
import struct
import zipfile
from pathlib import Path

out = Path("dist")
neo = out / "Final-Fight-Sixth.neo"
archive = out / "tophuntr.zip"
image = neo.read_bytes()
magic, p, s, m, v, v2, c, year, genre, preview, ngh = struct.unpack_from(
    "<4s10I", image
)
assert magic == b"NEO\1" and ngh == 0x6A55
mib = 1 << 20
assert (p, s, m, v, v2, c) == (2 * mib, mib // 8, mib // 8, 4 * mib, 0, 8 * mib)
assert len(image) == 4096 + p + s + m + v + c
with zipfile.ZipFile(archive) as z:
    parts = {k.split(".")[0][4:]: z.read(k) for k in z.namelist()}
assert len(parts) == 16
code = parts["p1"] + parts["p2"]
assert code[0x100:0x108].hex() == "454e2d4f4547004f", code[0x100:0x108].hex()
assert image[4096:-c] == code + parts["s1"] + parts["m1"] + b"".join(
    parts[f"v{i}"] for i in range(1, 5)
)
for i in range(2):
    assert image[-c + i :: 2] == b"".join(parts[f"c{j}"] for j in range(i + 1, 9, 2))
(out / "GAME-SHA256SUMS").write_text(
    "".join(
        hashlib.sha256(f.read_bytes()).hexdigest() + "  " + f.name + "\n"
        for f in (neo, archive)
    )
)
print("Cartridge header and all 16 ROMs match.")
