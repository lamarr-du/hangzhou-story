"""Pack a reproducible source release. No compiled binaries or footage required."""

from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

files = [
    "README.md",
    "分镜表.md",
    "build",
    "make-film",
    "requirements.txt",
    "sample.sh",
    "film.cpp",
    "scenes.h",
    "end.h",
    "legend.h",
    "titles.py",
    "locations.txt",
    "score.py",
    "shoot.py",
    "test.py",
    "finish.py",
    "pack.py",
]
Path("out").mkdir(exist_ok=True)
with ZipFile(
    "out/Hangzhou-Code.zip", "w", compression=ZIP_DEFLATED, compresslevel=9
) as z:
    for name in files:
        z.write(name, "Hangzhou/" + name)
