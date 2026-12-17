"""Keep the ngdevkit BIOS handshake and replace only its music sequencer."""

from pathlib import Path

w = Path("build/world")
m = bytearray(Path("build/m1.bin").read_bytes())
assert m[0x14A:0x159].hex() == "cd7301cd5b0ccd4609cdd828c34a01", (
    "Check ngdevkit nullsound offsets"
)
assert m[0x159:0x160].hex() == "d93a41f83ce63f"
driver = (w / "sound.bin.z80").read_bytes()
m[0x14A:0x14D] = bytes.fromhex("c30040")
m[0x4000:0x5000] = driver[0x4000:0x5000]
m[0x5000:0x5200] = (w / "audio/table.bin").read_bytes()
assert len(m) == 131072
(w / "m1.bin").write_bytes(m)
