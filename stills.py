"""Render the four key scenes from the 3D source at UHD without text masks."""

import subprocess as sp
from pathlib import Path
from zipfile import ZipFile
from tempfile import TemporaryDirectory
from PIL import Image

frames = [
    (9.94, "03-Su-Causeway"),
    (16.75, "05-Longjing"),
    (27.20, "07-Qiandao"),
    (66.83, "17-Pianerchuan"),
]
out = Path("out")
out.mkdir(exist_ok=True)
with (
    TemporaryDirectory() as directory,
    ZipFile(out / "Hangzhou-Stills-4K.zip", "w") as archive,
):
    dest = Path(directory)
    for time, name in frames:
        frame = round(30 * time)
        buf = sp.check_output(
            [str(Path("render").resolve()), "3840", str(frame), str(frame + 1), "1"],
            cwd=dest,
        )
        im = Image.frombytes("RGB", (3840, 2160), buf)
        full = dest / (name + ".jpg")
        im.save(full, quality=95, subsampling=0)
        archive.write(full, full.name)
        print(name, frame, full.stat().st_size)
