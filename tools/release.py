"""Build a source-only ZIP from reviewed Git index entries, including before commit."""

import argparse
import hashlib
import re
import subprocess
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEXT = {
    ".clang-format",
    ".gitattributes",
    ".gitignore",
    ".github/workflows/source.yml",
    "Makefile",
    "LICENSE",
    "README.md",
    "THIRD_PARTY.md",
    "CONTRIBUTING.md",
    "SECURITY.md",
    "Play.command",
    "Play Scenery.command",
    "art/prompts.txt",
    "art/SHA256SUMS",
    "game/word-sites.txt",
}
SOURCE = re.compile(
    r"(?:src|game|tools|tests)/[A-Za-z0-9_-]+\.(?:sh|py|cpp|c|h|S|s|go|lua)"
)
IMAGES = {"docs/route.png"} | {
    f"art/{stem}.png" for stem in ("avenues", "congress", "east", "market", "west")
}
REQUIRED = (
    TEXT
    | IMAGES
    | {"game/build.py", "src/scenery.c", "tools/release.py", "tests/host.py"}
)


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def staged_files():
    # Ignore the worktree, including any changes made after staging.
    files = {}
    for entry in git("ls-files", "--stage", "-z").split(b"\0"):
        if not entry:
            continue
        record, path = entry.decode("utf-8").split("\t", 1)
        mode, oid, stage = record.split()
        if stage != "0" or mode not in {"100644", "100755"}:
            raise SystemExit(f"Unmerged or non-regular entry: {path!r}")
        if path not in TEXT | IMAGES and not SOURCE.fullmatch(path):
            raise SystemExit(f"Unexpected source release path: {path!r}")
        data = git("cat-file", "blob", oid)
        if path in IMAGES:
            if not data.startswith(b"\x89PNG\r\n\x1a\n"):
                raise SystemExit(f"Invalid PNG: {path}")
        else:
            try:
                text = data.decode("utf-8")
            except UnicodeDecodeError:
                raise SystemExit(f"Expected UTF-8 source: {path}") from None
            if "\0" in text or re.search(
                r"/(?:Users|home)/[^/\s]+/|-----BEGIN [A-Z ]*PRIVATE KEY-----", text
            ):
                raise SystemExit(f"Binary data, local path or private key in {path}")
        files[path] = (int(mode, 8), data)
    missing = REQUIRED - files.keys()
    if missing:
        raise SystemExit("Missing staged files: " + ", ".join(sorted(missing)))
    expected = "".join(
        f"{hashlib.sha256(files[path][1]).hexdigest()}  {path}\n"
        for path in sorted(IMAGES)
    )
    if files["art/SHA256SUMS"][1] != expected.encode():
        raise SystemExit("Staged artwork does not match art/SHA256SUMS")
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check", action="store_true", help="inspect staged files without packaging"
    )
    args = parser.parse_args()
    files = staged_files()
    print(f"Checked {len(files)} staged source files.")
    if args.check:
        return
    out = ROOT / "release"
    out.mkdir(exist_ok=True)
    archive = out / "finalfightatx-source.zip"
    with zipfile.ZipFile(archive, "w") as package:
        for path, (mode, data) in sorted(files.items()):
            info = zipfile.ZipInfo("finalfightatx/" + path)
            info.create_system = 3
            info.external_attr = mode << 16
            package.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED)
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    (out / "SHA256SUMS").write_text(f"{digest}  {archive.name}\n")
    print(f"{digest}  release/{archive.name}")


if __name__ == "__main__":
    main()
