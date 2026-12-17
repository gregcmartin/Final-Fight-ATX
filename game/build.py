"""Build a second program bank, keeping the World executable at its original addresses."""

import struct
import subprocess as sp
import zipfile
from pathlib import Path

from ptr import generate

w = Path("build/world")
out = Path("dist")
out.mkdir(exist_ok=True)
pointers = generate(w)
cc = "m68k-neogeo-elf-gcc"
root = Path(
    sp.check_output(["pkg-config", "--variable=libdir", "ngdevkit"], text=True).strip()
).resolve()
spec = next(root.glob("gcc/m68k-neogeo-elf/*/ngdevkit")).read_text()
ld = (root / "ngdevkit.ld").read_text()
a, b = ld.split("__rodata_start = __text_boot_end;")
b = b.replace(">ROM1 ", ">ROM2 ").replace(
    "__bss_start_in_ram = (rom_backup_data_address == ORIGIN(RAM)) ? (rom_backup_data_address + rom_backup_data_size + 3) /4 * 4 : ORIGIN(RAM);",
    "__bss_start_in_ram = 0x101800;",
)
(w / "game.ld").write_text(a + "__rodata_start = 0x200000;" + b)
(w / "specs").write_text(spec.replace("ngdevkit.ld%s", "build/world/game.ld"))
sp.run(
    [
        cc,
        "-m68000",
        "-O3",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-Isrc",
        "-I" + str(root.parent / "include"),
        "game/world.c",
        "game/car.c",
        "game/hud.c",
        "game/menu.c",
        "game/start.S",
        "build/world/pointer.s",
        "src/scenery.c",
        "src/route.c",
        "src/objects.c",
        "-Wl,--defsym=rom_NGH_ID=0x6a55,--defsym=rom_eye_catcher_mode=2",
        "-B" + str(root) + "/",
        "-L" + str(root),
        "-specs",
        "build/world/specs",
        "-lngdevkit",
        "-o",
        str(w / "game.elf"),
    ],
    check=True,
)
sp.run(
    [
        "m68k-neogeo-elf-objcopy",
        "-O",
        "binary",
        str(w / "game.elf"),
        str(w / "driver.bin"),
    ],
    check=True,
)
syms = sp.check_output(["m68k-neogeo-elf-nm", str(w / "game.elf")], text=True)
(w / "game.nm").write_text(syms)
sym = {
    x.split()[2]: int(x.split()[0], 16)
    for x in syms.splitlines()
    if len(x.split()) == 3
}
assert (
    0x101800 <= sym["__data_end_in_ram"] < 0x101C00
    if "__data_end_in_ram" in sym
    else sym["__bss_start_in_ram"] == 0x101800
)
d = (w / "driver.bin").read_bytes()
p = bytearray((w / "code.bin").read_bytes())


def put(i, value, n=4):
    p[i : i + n] = value.to_bytes(n, "big")


def get(i, n=4):
    return int.from_bytes(p[i : i + n], "big")


assert sym["__text_boot_end"] <= 0x444
traps = p[0x80:0xA4]
p[:0x444] = d[:0x444]
p[0x80:0xA4] = traps
put(0xF8, 0x108000)
put(0x10A, 0x200000)
for offset in struct.unpack_from(">3I", p, 0x116):
    p[offset : offset + 16] = b"FF SIXTH STREET "
# World RAM 0xff0000 becomes 0x100000. Keep the original low words, context
# stack offsets, trap vectors and relative code addresses.
for i in range(0x444, 0x80000, 2):
    x = get(i)
    prev = get(i - 2, 2)
    if x == 0x4A2D53A9:
        put(i, 0x4A2D9FF0)  # single hardware FIX page
    if x == 0x4BF88000:
        put(i, 0x2A7800F8)  # movea.l $f8.w,a5
    if i == 0x5D8C or (0x9646 <= i <= 0x97DA and x >> 16 == 0x41F8):
        put(i, x - 0xB8000)
    addr = (prev & 0xF1FF) in (0x41F9, 0x207C, 0x203C) or prev in (
        0x2B7C,
        0x3039,
        0x1039,
        0x1239,
        0x1B79,
        0x4A39,
    )
    if 0xFF0000 <= x <= 0xFFFFFF and (
        addr or 0x4CE <= i < 0x50E or i in (0x27CE4, 0x27CE8)
    ):
        put(i, 0x100000 + (x & 65535))
    if 0x800000 <= x < 0x800200 and (
        addr
        or prev in (0x33C1, 0x33C2, 0x33C0, 0x33C4)
        or get(i - 4, 2) in (0x33ED, 0x33FC, 0x13ED, 0x13FC)
    ):
        put(i, 0x101C00 + (x & 511))
    if addr:
        if x in (0x900000, 0x904000):
            put(i, 0x102000 + (x >> 3 & 0x800))
        # Intermission and continue wipe effects address two full video pages.
        # Leave those targets on the unused bus, outside the HUD RAM window.
        if (
            0x908000 <= x < 0x90A000
            and not 0x5D060 <= i <= 0x5D412
            and i not in (0x5E132, 0x5E15C, 0x5EB02)
        ):
            put(i, x - 0x908000 + 0x10DC00)
    if addr or 0x221C2 <= i <= 0x22240:
        if 0x914000 <= x < 0x914400:
            put(i, x - 0x914000 + 0x10D800)
        if 0x914400 <= x < 0x915000:
            put(i, x - 0x914400 + 0x107400)
assert p[0x234:0x23A].hex() == "4eb900c0044a"
# The World game already services both coin slots and starts on its own IRQ.
p[0x234:0x23A] = bytes.fromhex("4e714e714e71")
put(0xC68, 0x4E714E71)  # enter the title without the regional warning
put(0x5D302, 0x4E75, 2)  # discard CPS second-page transition copy
for site in (0x1332, 0x1364, 0x13CA, 0x1400, 0x1456, 0x14D8, 0x17F2):
    assert p[site : site + 6].hex() == "301941f00000"
    put(site, 0x4EB9, 2)
    put(site + 2, sym["text_origin"])
put(0x261C, 0x4EF9, 2)
put(0x261E, sym["clear_text"])
put(0xA4, sym["word_pointer"])
for pos in pointers:
    put(pos, 0x4E49, 2)
put(0x89B8, 0x4EF9, 2)
put(0x89BA, sym["floor_tile"])
put(0x756, 0x4FED8700)  # supervisor stack above the original region
put(0x5E6, 0x4E75, 2)  # invoked by the Neo Geo interrupt wrapper
# Original video service IRQ is delivered by the cartridge driver.
p.extend(d[0x200000:].ljust(1048576, b"\xff"))
assert len(p) == 0x200000
(w / "program.bin").write_bytes(p)
p[::2], p[1::2] = p[1::2], p[::2]
s = (w / "fix.bin").read_bytes()
m = (w / "m1.bin").read_bytes()
v = (w / "audio/v.bin").read_bytes()
c1 = (
    Path("build/c1.bin").read_bytes()
    + (w / "objects1.bin").read_bytes()
    + (
        (w / "menu1.bin").read_bytes().ljust(0x40000, b"\0")
        + (w / "car1.bin").read_bytes()
    ).ljust(2097152, b"\0")
)
c2 = (
    Path("build/c2.bin").read_bytes()
    + (w / "objects2.bin").read_bytes()
    + (
        (w / "menu2.bin").read_bytes().ljust(0x40000, b"\0")
        + (w / "car2.bin").read_bytes()
    ).ljust(2097152, b"\0")
)
c = bytearray(8388608)
c[::2], c[1::2] = c1, c2
mb = 1048576
files = {"p1.p1": p[:mb], "p2.sp2": p[mb:], "s1.s1": s, "m1.m1": m}
for i in range(4):
    files[f"v{i + 1}.v{i + 1}"] = v[i * mb : (i + 1) * mb]
    for j, chip in enumerate([c1, c2]):
        k = i * 2 + j + 1
        files[f"c{k}.c{k}"] = chip[i * mb : (i + 1) * mb]
with zipfile.ZipFile(out / "tophuntr.zip", "w") as z:
    for name, data in files.items():
        z.writestr(
            zipfile.ZipInfo("046-" + name, (2026, 1, 1, 0, 0, 0)),
            data,
            compress_type=zipfile.ZIP_DEFLATED,
            compresslevel=1,
        )
header = struct.pack(
    "<4s10I33s17s",
    b"NEO\1",
    len(p),
    len(s),
    len(m),
    len(v),
    0,
    len(c),
    2026,
    0,
    0,
    0x6A55,
    b"Final Fight - Sixth Street",
    b"Local port",
)
(out / "Final-Fight-Sixth.neo").write_bytes(
    header.ljust(4096, b"\0") + p + s + m + v + c
)
