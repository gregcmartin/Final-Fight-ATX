#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
dir=build/world/frames
VIDEO=1 SCENE='' FIGHTER='' ./game/run.sh >build/world/recording.log 2>&1 || { tail -10 build/world/recording.log; exit 1; }
rate=$(sed -n 's/.*Hz=\([0-9]*\)$/\1/p' build/world/recording.log)
ffmpeg -loglevel error -y -f rawvideo -pixel_format rgba -video_size 320x224 -framerate 59.185 \
   -i "$dir/video.rgba" -f s16le -ar "$rate" -ac 2 -i "$dir/sound.s16" \
   -vf scale=960:672:flags=neighbor -pix_fmt yuv420p -c:v libx264 -crf 15 -preset veryfast \
   -c:a aac -ar 48000 -b:a 160k -movflags +faststart -shortest build/world/play.mp4
mv build/world/play.mp4 dist/Final-Fight-Sixth.mp4
unlink "$dir/video.rgba"
unlink "$dir/sound.s16"
