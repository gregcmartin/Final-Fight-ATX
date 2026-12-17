"""Compute expected values independently from the source data, not the cart."""

import os
import re
import struct
from pathlib import Path

root = Path(os.environ["AE_DIR"])
intro = (root / "ffight_ae_introdemos_hijacks.asm").read_text()
outro = (root / "ffight_ae_outrodemos_hijacks.asm").read_text()
coords = re.findall(
    r"^introdemo_playxy_(\w+)_(\d+):\s+dc.l\s+([^\n]+)", intro, re.MULTILINE
)
exits = {
    name: [int(s, 16) for s in re.findall(r"\$(\w+)", data)]
    for name, data in re.findall(
        r"^tbl_xoutrodemos_playerassign_lvl_(\w+):\s+dc.b\s+([^\n]+)",
        outro,
        re.MULTILINE,
    )
}
assert len(coords) == 18 and len(exits) == 8


def order(slot, active):
    # In each AE table the first follower is one position before the leader.
    return [(slot - n) % 3 for n in range(3) if (slot - n) % 3 in active]


def expected():
    for name, sub, row in coords:
        points = [
            struct.unpack(">hh", bytes.fromhex(pair))
            for pair in re.findall(r"\$([0-9A-Fa-f]{8})", row)
        ]
        assert len(points) == 3
        for leader in range(3):
            for mask in range(1, 8):
                active = [i for i in range(3) if mask & (1 << i)]
                yield len(active)
                for i in active:
                    role = order(leader, active).index(i)
                    dx, dy = points[role]
                    yield role
                    yield 512 + dx
                    yield 256 + dy
                for preferred in (2, exits[name][int(sub)]):
                    first = order(preferred, active)[0]
                    for i in range(3):
                        yield (0 if i == first else 255) if i in active else 127


digest = 0x36414500
for value in expected():
    digest = (((digest << 5) | (digest >> 27)) ^ value) & 0xFFFFFFFF
print(f"{digest:08x}")
