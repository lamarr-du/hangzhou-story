#!/usr/bin/env bash
# A short build and four sample images. Keep existing work, subtitles and masters intact.
set -euo pipefail
cd "$(dirname "$0")"
for tool in g++ python3 ffmpeg ffprobe
do
  command -v "$tool" >/dev/null || { echo "缺少 $tool" >&2; exit 1; }
done
python3 - <<'PY'
import subprocess, sys
if sys.version_info < (3, 10):
    raise SystemExit("请使用 Python 3.10 或更高版本。")
import numpy, scipy, PIL
print("Python", sys.version.split()[0], "Pillow", PIL.__version__, "NumPy", numpy.__version__, "SciPy", scipy.__version__)
encoders=subprocess.check_output(["ffmpeg","-v","error","-encoders"],text=True)
for codec in ("libx264","aac"):
    if not any(len(row.split())>=2 and row.split()[1]==codec for row in encoders.splitlines()):
        raise SystemExit("FFmpeg 缺少编码器 "+codec)
PY
bash build
base="$PWD"
mkdir -p proof
run=$(mktemp -d "$base/proof/check-XXXXXX")
cd "$run"
mkdir -p proof
python3 "$base/titles.py" 960
R="$base/render" python3 "$base/test.py" 960 10.2 16.75 27.2 66.8
ffmpeg -nostdin -v error -framerate 1 -pattern_type glob -i 'proof/*.jpg' -c:v libx264 -pix_fmt yuv420p -movflags +faststart check.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames -of csv=p=0 check.mp4
echo "编译和试渲完成。四张 960 × 540 样图及无声静帧预览保存在 $run"
