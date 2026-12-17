"""Validate and read only the World edition files needed by the local build."""

import os
from pathlib import Path
from zipfile import ZipFile

work = Path("build/world")
work.mkdir(exist_ok=True, parents=True)
source = Path(os.environ.get("ROM_DIR", "roms")) / "ffight.zip"
if not source.is_file():
    raise SystemExit(
        "Supply your own World set at roms/ffight.zip or set ROM_DIR. "
        "Use make test for the standalone scenery viewer."
    )


def store(name, data):
    target = work / name
    if not target.exists() or target.read_bytes() != data:
        target.write_bytes(data)


with ZipFile(source) as z:

    def read(name, crc):
        try:
            member = z.getinfo(name)
        except KeyError:
            raise SystemExit("Missing World ROM member: " + name)
        if member.CRC != crc or member.file_size > 0x80000:
            raise SystemExit("Unexpected World revision: " + name)
        return z.read(name)

    code = bytearray(0x100000)
    for i, (name, crc) in enumerate(
        [
            ("ff_36.11f", 0xF9A5CE83),
            ("ff_42.11h", 0x65F11215),
            ("ff_37.12f", 0xE1033784),
            ("ffe_43.12h", 0x995E968A),
        ]
    ):
        a = i // 2 * 0x40000
        code[a + i % 2 : a + 0x40000 : 2] = read(name, crc)
    high = read("ff-32m.8h", 0xC747696E)
    code[0x80000::2], code[0x80001::2] = high[1::2], high[::2]

    gfx = bytearray(0x200000)
    for i, (name, crc) in enumerate(
        [
            ("ff-5m.7a", 0x9C284108),
            ("ff-7m.9a", 0xA7584DFB),
            ("ff-1m.3a", 0x0B605E44),
            ("ff-3m.5a", 0x52291CD2),
        ]
    ):
        g = read(name, crc)
        gfx[2 * i :: 8], gfx[2 * i + 1 :: 8] = g[::2], g[1::2]

    oki = read("ff_18.11c", 0x375C66E7) + read("ff_19.12c", 0x1EF137F9)
    sound = read("ff_09.12b", 0xB8367EB5)
assert code[0x400:0x406].hex() == "4e734bf88000"
store("gfx.bin", gfx)
store("oki.bin", oki)
store("sound.bin", sound)
store("code.bin", code)
print("Final Fight World program, graphics and sound verified.")
