#!/bin/sh
# Arrange 12 actual framebuffer captures in reading order, with no retouching.
set -eu
cd "$(dirname "$0")/.."
mkdir -p docs
set --
for name in lamar 00-444 01-232 03-444 04-232 06-444 08-600 09-232 11-444 13-444 14-232 i35; do
    set -- "$@" -i "build/frames/$name.png"
done
ffmpeg -loglevel error -y "$@" -filter_complex 'xstack=inputs=12:layout=0_0|322_0|644_0|0_226|322_226|644_226|0_452|322_452|644_452|0_678|322_678|644_678:fill=0x100e1c' -frames:v 1 docs/route.png
