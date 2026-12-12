#!/usr/bin/env bash
mkdir -p proof
set -eo pipefail
bash build
(./render 960 42 210 1; ./render 960 746 824 1; ./render 960 2638 2746 1; ./render 960 3360 3450 1) | ffmpeg -v error -f rawvideo -s 960x540 -pix_fmt rgb24 -r 30 -i - -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p -movflags faststart -y proof/motion.mp4
ffmpeg -v error -i proof/motion.mp4 -vf "fps=1,scale=384:-2,tile=3x5" -frames:v 1 -q:v 2 -y proof/motion.jpg
