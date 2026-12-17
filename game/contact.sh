#!/bin/sh
# Direct captures. The last frame is the endpoint probe in the accelerated run.
set -eu
cd "$(dirname "$0")/.."
set --
for name in ng300 ng705 haggarng1800 ng2100 teamng2100 600ng1800 202ng1800 400ng1950 route-end; do
    set -- "$@" -i "build/world/frames/$name.png"
done
ffmpeg -loglevel error -y "$@" -filter_complex \
    'xstack=inputs=9:layout=0_0|324_0|648_0|0_228|324_228|648_228|0_456|324_456|648_456:fill=0x070d17' \
    -frames:v 1 -update 1 dist/Final-Fight-Sixth.png
