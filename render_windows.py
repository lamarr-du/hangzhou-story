"""Build and render the 1080p master in an isolated working directory."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("crf", type=int, nargs="?", default=15)
    parser.add_argument("--jobs", type=int, default=min(10, max(1, (os.cpu_count() or 2) // 2)))
    args = parser.parse_args()
    if not 0 <= args.crf <= 51 or args.jobs < 1:
        parser.error("Expected CRF 0..51 and jobs >= 1")
    stage = root / "work" / f"windows-crf{args.crf}"
    (stage / "out").mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, CRF=str(args.crf), JOBS=str(args.jobs), SIZE="1920",
               OPENBLAS_NUM_THREADS="1", PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1")

    def run(*cmd):
        subprocess.run(cmd, cwd=stage, env=env, check=True)

    run("cmd.exe", "/d", "/c", "call", root / "build_windows.cmd")
    run(sys.executable, root / "titles.py", "1920")
    run(sys.executable, root / "shoot.py")
    run(sys.executable, root / "score.py")
    run(sys.executable, root / "finish.py", "assemble", "audit")
    target = root / f"Hangzhou-1080p-CRF{args.crf}.mp4"
    (stage / "out" / "Hangzhou.mp4").replace(target)
    print(target)


if __name__ == "__main__":
    main()
