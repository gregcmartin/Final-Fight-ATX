#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "$PWD/build/capture.XXXXXX")
pipe="$tmp/video"
mkfifo "$pipe"
trap 'if [ -f "$tmp/route.mp4" ]; then unlink "$tmp/route.mp4"; fi; unlink "$pipe"; rmdir "$tmp"' EXIT
ffmpeg -loglevel error -y -f rawvideo -pixel_format rgba -video_size 320x224 \
    -framerate 59.185 -i "$pipe" -an \
    -vf 'tpad=start_mode=clone:start_duration=1:stop_mode=clone:stop_duration=2,scale=960:672:flags=neighbor' \
    -pix_fmt yuv420p -vcodec libx264 -preset veryfast -crf 15 -movflags +faststart \
    "$tmp/route.mp4" &
encoder=$!
# Keep the pipe connected even if the test aborts before opening its video file.
# This is a FIFO. FD 3 holds it open until the emulator closes its writer.
# shellcheck disable=SC2094
SIXTH_VIDEO="$pipe" ./tests/goneo.sh 3>"$pipe" >build/capture.log 2>&1 || {
    wait "$encoder" || true
    tail -10 build/capture.log
    exit 1
}
wait "$encoder"
mv "$tmp/route.mp4" dist/Austin-Sixth-Scenery.mp4
