"""Adapt the program's two-byte, sign-extended work-RAM pointers on the 68000.

TRAP 9 leaves every original code address intact. Dispatch by return PC and
execute the replaced MOVEA.W, preserving flags through RTE. User-stack pops
must use USP while in the trap handler.
"""

from collections import defaultdict
from pathlib import Path


def generate(w):
    p = (w / "code.bin").read_bytes()
    # Numeric offsets only. Read each instruction from the user's verified set.
    sites = Path(__file__).with_name("word-sites.txt").read_text().split()
    addresses = {int(a, 16) for a in sites}
    if len(addresses) != 156 or len(sites) != len(addresses):
        raise ValueError("Invalid World relocation table")
    groups = defaultdict(list)
    for pos in sorted(addresses):
        op = int.from_bytes(p[pos : pos + 2], "big")
        assert op & 0xF1C0 == 0x3040, hex(pos)
        groups[(pos + 2) & 16383].append(pos)
    lines = [
        ".text",
        ".global word_pointer",
        "word_pointer:",
        "movem.l %d0/%a0,-(%sp)",
        "move.w 12(%sp),%d0",
        "andi.w #16383,%d0",
        "add.w %d0,%d0",
        "lea near_table,%a0",
        "movea.l (%a0,%d0.w),%a0",
        "jmp (%a0)",
    ]
    for key, lst in groups.items():
        lines += [f"group{key}:"]
        for i, addr in enumerate(lst):
            op = int.from_bytes(p[addr : addr + 2], "big")
            mode = (op >> 3) & 7
            reg = f"%a{(op >> 9) & 7}"
            if i < len(lst) - 1:
                lines += [f"cmpi.l #{addr + 2},10(%sp)", "bne 2f"]
            lines += ["movem.l (%sp)+,%d0/%a0"]
            if mode == 5 or mode == 6:
                lines += [
                    "addq.l #2,2(%sp)",
                    ".word 0x"
                    + p[addr : addr + 2].hex()
                    + ",0x"
                    + p[addr + 2 : addr + 4].hex(),
                ]
            elif op & 63 == 31:
                lines += [
                    "move.l %usp," + reg,
                    "addq.l #2," + reg,
                    "move.l " + reg + ",%usp",
                    "movea.w -2(" + reg + ")," + reg,
                ]
            else:
                assert mode < 5
                lines += [".word 0x" + p[addr : addr + 2].hex()]
            lines += [
                "cmpa.w #0," + reg,
                "bpl.s 1f",
                "adda.l #0x110000," + reg,
                "1: rte",
                "2:",
            ]
    lines += [".section .rodata", ".balign 2", "near_table:"]
    for i in sorted(groups):
        lines += [f".org near_table+{2 * i}", f".long group{i}"]
    (w / "pointer.s").write_text("\n".join(lines) + "\n")
    return addresses
