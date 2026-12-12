"""Download and verify the two Noto CJK fonts used by this project."""
import hashlib
import sys
from pathlib import Path
from tempfile import NamedTemporaryFile
from urllib.request import urlopen

REV = "f8d157532fbfaeda587e826d4cd5b21a49186f7c"
BASE = f"https://raw.githubusercontent.com/notofonts/noto-cjk/{REV}"
ROOT = Path(__file__).resolve().parent / "fonts"
FONTS = [
    ("sans.otf", "Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf",
     "2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b"),
    ("serif.otf", "Serif/OTF/SimplifiedChinese/NotoSerifCJKsc-Bold.otf",
     "8af07d4b6c2e82bcc72a30e066eaf295f11b9424f4aad2eaa9fe0e9c3b38fc73"),
]


def install(name, source, expected):
    target = ROOT / name
    if target.exists():
        if hashlib.sha256(target.read_bytes()).hexdigest() != expected:
            raise ValueError(f"{target} SHA-256 mismatch. Move it aside and retry.")
        print(f"Verified {name}")
        return

    print(f"Downloading {name}...", flush=True)
    digest = hashlib.sha256()
    with NamedTemporaryFile(dir=ROOT, delete=False) as tmp:
        path = Path(tmp.name)
    try:
        with urlopen(f"{BASE}/{source}", timeout=60) as response, path.open("wb") as out:
            while chunk := response.read(1024 * 1024):
                digest.update(chunk)
                out.write(chunk)
        if digest.hexdigest() != expected:
            raise ValueError(f"{name} download failed SHA-256 verification")
        path.replace(target)
        print(f"Installed {name}")
    finally:
        path.unlink(missing_ok=True)


if __name__ == "__main__":
    try:
        ROOT.mkdir(exist_ok=True)
        for spec in FONTS:
            install(*spec)
    except (OSError, ValueError) as error:
        sys.exit(f"Font setup failed: {error}")
