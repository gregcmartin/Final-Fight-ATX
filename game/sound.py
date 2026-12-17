"""Render the supplied World sound bank locally, then pack YM2610-A samples."""

import array
import os
import re
import struct
import subprocess as sp
import wave
from pathlib import Path

root = Path.cwd()
roms = Path(os.environ.get("ROM_DIR", "roms")).resolve()
work = root / "build/world/audio"
work.mkdir(exist_ok=True, parents=True)
songs = {
    0x40: 49,
    **{i: 21 for i in range(0x41, 0x4A)},
    0x4C: 15,
    0x50: 9,
    0x51: 11,
    0x52: 12,
    0x53: 12,
    0x54: 11,
    0x55: 16,
    0x57: 9,
    0x58: 9,
}
commands = {i: 2.5 for i in [*range(64), *range(0x5D, 0x65)]}
commands.update(songs)
sequence = {c: round(t * 59.64) for c, t in commands.items()}
schedule = "".join(f"{c} {t}\n" for c, t in sequence.items())


def run(*args, **kwargs):
    sp.run(args, cwd=work, check=True, **kwargs)


if (
    not (work / "sound.raw").is_file()
    or (work / "commands.txt").read_text() != schedule
    or any(
        (work / "sound.raw").stat().st_mtime < p.stat().st_mtime
        for p in [root / "game/sound.lua", roms / "ffight.zip"]
    )
):
    (work / "commands.txt").write_text(schedule)
    with (work / "capture.log").open("w") as log:
        run(
            "mame",
            "ffight",
            "-rompath",
            str(roms),
            "-noreadconfig",
            "-video",
            "none",
            "-sound",
            "none",
            "-nothrottle",
            "-skip_gameinfo",
            "-seconds_to_run",
            str(7 + sum(t + 32 for t in sequence.values()) // 59),
            "-wavwrite",
            "source.wav",
            "-window",
            "-autoboot_delay",
            "1",
            "-autoboot_script",
            str(root / "game/sound.lua"),
            stdout=log,
            stderr=sp.STDOUT,
        )
    run(
        "ffmpeg",
        "-loglevel",
        "error",
        "-y",
        "-i",
        "source.wav",
        "-ac",
        "1",
        "-ar",
        "18518",
        "-f",
        "s16le",
        "sound.raw",
    )
log = (work / "capture.log").read_text()
times = {int(c): float(t) for c, t in re.findall(r"CMD (\d+) ([.0-9]+)", log)}
assert times.keys() == commands.keys()
allpcm = array.array("h", (work / "sound.raw").read_bytes())
clips = {}
for c, t in times.items():
    start = round(t * 18518)
    samples = allpcm[start : start + int(commands[c] * 18518)]
    while len(samples) > 512 and max(map(abs, samples[-512:])) < 24:
        del samples[-512:]
    if max(map(abs, samples)) < 24:
        continue
    if c in songs:
        for i in range(min(3800, len(samples))):
            samples[-1 - i] = samples[-1 - i] * i // 3800
    with wave.open(str(work / "clip.wav"), "wb") as w:
        w.setparams((1, 2, 18518, 0, "NONE", "not compressed"))
        w.writeframes(samples.tobytes())
    run("adpcmtool.py", "-a", "-e", "-o", "clip.adp", "clip.wav", stdout=sp.DEVNULL)
    clips[c] = (work / "clip.adp").read_bytes()
# A sample must stay within one 1 MiB address window.
rom = bytearray(4 << 20)
table = bytearray(128 * 4)
ends = [i << 20 for i in range(4)]
durations = [0] * 128
for c, data in sorted(clips.items(), key=lambda item: -len(item[1])):
    assert len(data) % 256 == 0
    i = next(i for i in range(4) if ends[i] + len(data) <= (i + 1) << 20)
    a = ends[i]
    ends[i] = b = a + len(data)
    rom[a:b] = data
    struct.pack_into("<HH", table, 4 * c, a >> 8, (b - 1) >> 8)
    if c in songs:
        durations[c] = round(len(data) * 2 * 59.185 / 18518)
print(
    "YM2610",
    len(clips),
    "commands,",
    sum(map(len, clips.values())),
    "bytes,",
    len(songs),
    "music cues",
)
(work / "table.bin").write_bytes(table)
(work / "v.bin").write_bytes(rom)
(work / "duration.bin").write_bytes(struct.pack(">128H", *durations))
