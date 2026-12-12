#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
ffmpeg -nostdin -v error -threads 2 -i out/Hangzhou-720p.mp4 -c:v libx264 -threads 3 -preset veryfast -b:v 1010k -maxrate 1400k -bufsize 2000k -pix_fmt yuv420p -c:a aac -b:a 128k -movflags +faststart -y out/Hangzhou-small.mp4
python3 - <<'PY'
from zipfile import ZipFile
with ZipFile("out/Hangzhou-small.zip","w") as out:
    out.write("out/Hangzhou-small.mp4","Hangzhou-v2-small.mp4")
PY
