"""Bind the supplied AE 68000 routines to a compact Neo Geo work area.

The secondary camera and AI hooks continue in the supplied disassembly.
Resolve only their local branches and fail if a target is missing.
"""

import os
import re
from pathlib import Path

root = Path(os.environ["AE_DIR"]).resolve()
palettes = b"".join(
    (root / "palettes" / f"pal_{name}_sprite.bin").read_bytes()
    for name in ("guy", "cody", "haggar")
)
assert len(palettes) == 3 * 7 * 32
Path("build/ae-palettes.bin").write_bytes(palettes)


def module(name):
    return (root / f"ffight_ae_{name}_hijacks.asm").read_text()


listing = (root / "docs/ffight_disassembly.log").read_text().splitlines()


def continuation(start, end):
    code = {}
    for line in listing:
        row = re.fullmatch(r"([0-9a-fA-F]{6})\s+(.+)", line)
        if row and start <= int(row[1], 16) <= end:
            code[int(row[1], 16)] = row[2].partition(";")[0].strip()
    assert min(code) == start and code.get(end) == "rts"
    for addr, op in code.items():
        target = re.fullmatch(r"(bhi|bcs|bcc|blt|bra|beq|bne|bpl)\s+\$([0-9a-f]+)", op)
        if target:
            dest = int(target[2], 16)
            assert dest in code
            op = f"{target[1]} local_{dest:x}"
        assert not re.match(r"(b\w+|jsr|jmp)\s+\$", op)
        op = op.replace("($568,A5)", "(p1_main_mem,A5)").replace(
            "($628,A5)", "(p2_main_mem,A5)"
        )
        yield f"local_{addr:x}:"
        yield "    " + op


def emit(code):
    for line in code.splitlines():
        line = line.partition(";")[0].strip()
        if not line:
            continue
        line = line.replace("$7FF8", "768").replace("$7FFA", "770")
        line = re.sub(r"\$([0-9A-Fa-f]+)", r"0x\1", line)
        line = re.sub(r"\((\w+),\s*([Aa][0-6]|[Pp][Cc])\)", r"\1(\2)", line)
        line = re.sub(
            r"\b([ad][0-7]|pc)\b",
            lambda m: "%" + m[0].lower(),
            line,
            flags=re.IGNORECASE,
        )
        line = re.sub(r"^cmp\.b\s+#", "cmpi.b #", line)
        line = re.sub(
            r"^dc\.([bwl])\s+",
            lambda m: {"b": ".byte ", "w": ".word ", "l": ".long "}[m[1]],
            line,
        )
        line = re.sub(r"^(addi|addq)\s+", r"\1.w ", line)
        print(line if line.endswith(":") else "    " + line)


def wrapper(name, entry):
    # A5 = compact work area, A6 = camera or actor. Save callee-owned regs.
    print(f"""    .globl {name}
{name}:
    movem.l %d2-%d5/%a3/%a5-%a6,-(%sp)
    movea.l 32(%sp),%a5
    movea.l 36(%sp),%a6
    bsr {entry}
    movem.l (%sp)+,%d2-%d5/%a3/%a5-%a6
    rts""")


print("""    .text
    .balign 2
    .equ p1_main_mem,0xc0
    .equ p2_main_mem,0x180
    .equ p3_main_mem,0x240""")
wrapper("ae_scroll", "hijack_playerscroll_0")
wrapper("ae_scroll_both", "hijack_playerscroll_2")
scroll = module("scroll")
assert scroll.count("jmp $062128") == 1
emit(scroll.replace("jmp $062128", "bra local_62128"))
emit("\n".join(continuation(0x62128, 0x621D2)))

for leader in (1, 2, 3):
    wrapper(f"ae_intro_{leader}", f"xintrodemo_playerassign_leader{leader}p")
wrapper("ae_middle", "xmiddledemos_playerassign")
wrapper("ae_outro", "xoutrodemos_playerassign")
emit(module("introdemos"))
emit(module("middledemos").split("xvscroll_type1_2_2_4_2_playervpos:")[0])
emit(module("outrodemos"))

print("""    .globl ae_player_count
ae_player_count:
    move.l 4(%sp),%d0
    bsr get_player_count_D0
    move.l %d1,%d0
    rts""")
ai = module("ai_targeting")
emit(
    ai[
        ai.index("get_player_count_D0:") : ai.index(
            "hijack_minor_enemy_group_targeting_check_common:"
        )
    ]
)

# Preserve the original one-hot 1/2/4 target result and the -1 sentinel.
wrapper("ae_target", "hijack_ai_targeting")
target = ai[: ai.index("hijack_minor_enemy_targeting:")]
target = re.sub(
    r"\$0(280d6|280CC|280C2|280BC)", lambda m: "local_" + m[1].lower(), target
)
assert target.count("local_") == 6
emit(target)
third = (root / "ffight_ae_ai_targeting.asm").read_text()
emit(third[third.index("ai_target_player_3:") : third.index("org $027BF6")])
emit("\n".join(continuation(0x280BC, 0x280F4)))

# Pass the selected player's color byte directly, in place of global CPS RAM.
select = module("charsel")
colors = select[
    select.index("hijack_charsel_charcolor_inc:") : select.index(
        "HIJACK_CHARSEL_CHARCOLOR_TESTRESERVE"
    )
]
colors, count = re.subn(
    r"movea.l\s+#playerpalette_selection_current_1p,A0\s+add.w\s+d7,a0",
    "movea.l 4(%sp),A0",
    colors,
)
assert count == 2
for suffix in ("inc", "dec"):
    print(
        f"    .globl ae_color_{suffix}\n    .set ae_color_{suffix},hijack_charsel_charcolor_{suffix}"
    )
emit(colors)

# Drop the jump back to the CPS-1 score screen. D0 still holds the winner mask.
print("""    .equ p1_bonus_score_start,0
    .equ p2_bonus_score_start,4
    .equ p3_bonus_score_start,8
    .globl ae_bonus_winners
ae_bonus_winners:
    move.l %a5,-(%sp)
    movea.l 8(%sp),%a5""")
score = module("score")
emit(
    score[
        score.index("hijack_determine_bonus_stage_winner:") : score.index(
            "move.b D0, ($14,A4)"
        )
    ]
)
print("    movea.l (%sp)+,%a5\n    rts")
emit(
    score[
        score.index("determine_highest_bonus_score:") : score.index(
            "bonus_draw_winner_text:"
        )
    ]
)
