"""Stream copy the original 30 camera takes, AAC stereo, audit decoded frames."""

from pathlib import Path
from subprocess import check_output, run
import json, sys
from PIL import Image
from shoot import cuts


def check(path):
    data = json.loads(
        check_output(
            [
                "ffprobe",
                "-v",
                "error",
                "-show_streams",
                "-show_format",
                "-of",
                "json",
                path,
            ]
        )
    )
    v = data["streams"][0]
    return (
        int(v["nb_frames"]),
        v["width"],
        v["height"],
        v["r_frame_rate"],
        float(data["format"]["duration"]),
    )


def assemble():
    parts = []
    for i in range(1, 31):
        path = Path("work/%02d.mp4" % i)
        frames, w, h, rate, d = check(path)
        assert frames == 30 * (cuts[i + 1] - cuts[i]) and rate == "30/1", path
        parts.append(f"file '{path.name}'")
    Path("work/cuts.txt").write_text("\n".join(parts) + "\n")
    target = "work/master.mp4"
    run(
        [
            "ffmpeg",
            "-nostdin",
            "-loglevel",
            "error",
            "-f",
            "concat",
            "-safe",
            "0",
            "-i",
            "work/cuts.txt",
            "-i",
            "work/full.wav",
            "-map",
            "0:v:0",
            "-map",
            "1:a:0",
            "-c:v",
            "copy",
            "-c:a",
            "aac",
            "-b:a",
            "288k",
            "-movflags",
            "+faststart",
            "-metadata",
            "title=杭州 · 一城江湖",
            "-metadata",
            "comment=原创程序动画 | 原创配乐《潮生》",
            "-y",
            target,
        ],
        check=True,
    )
    print(check(target), flush=True)
    Path(target).replace("out/Hangzhou.mp4")


def audit(encode_small=False):
    import subprocess as sp
    import numpy as np

    cmd = "ffmpeg -v error -xerror -threads 3 -i out/Hangzhou.mp4".split()
    if encode_small:
        cmd += (
            "-map 0:v:0 -map 0:a:0 -vf scale=1280:720:flags=bicubic "
            "-c:v libx264 -preset veryfast -threads 3 -crf 22 -pix_fmt yuv420p -c:a copy "
            "-movflags +faststart -y work/preview.mp4"
        ).split()
    cmd += "-map 0:v:0 -vf scale=384:216:flags=fast_bilinear -pix_fmt rgb24 -f rawvideo -".split()
    p = sp.Popen(
        cmd,
        stdout=sp.PIPE,
    )
    grid = Image.new("RGB", (384 * 5, 216 * 6))
    frames = 0
    rows = []
    prev = None
    while True:
        b = p.stdout.read(384 * 216 * 3)
        if not b:
            break
        assert len(b) == 384 * 216 * 3
        a = np.frombuffer(b, dtype=np.uint8).reshape(216, 384, 3)
        if prev is None:
            prev = a
        val = a[::3, ::3].astype("f").mean(axis=2)
        rows.append(
            [
                frames,
                val.mean(),
                val.std(),
                np.abs(a[::3, ::3].astype("f") - prev[::3, ::3]).mean(),
            ]
        )
        i = np.searchsorted(cuts[1:], frames / 30, side="right")
        if frames == int(30 * (cuts[i] + 0.52 * (cuts[i + 1] - cuts[i]))):
            grid.paste(Image.fromarray(a), ((i - 1) % 5 * 384, (i - 1) // 5 * 216))
        frames += 1
        prev = a
    assert p.wait() == 0 and frames == 3600
    if encode_small:
        print(check("work/preview.mp4"), flush=True)
        Path("work/preview.mp4").replace("out/Hangzhou-720p.mp4")
    grid.save("out/Storyboard.jpg", quality=94)
    out = np.array(rows)
    np.savetxt("work/audit.tsv", out, fmt="%.3f", delimiter="\t")
    for i in range(1, 31):
        seg = out[cuts[i] * 30 + 1 : cuts[i + 1] * 30]
        print(
            "%02d : min luma %3.1f  min SD %3.1f  max step %3.1f @ %d   mean step %.2f"
            % (
                i,
                seg[:, 1].min(),
                seg[:, 2].min(),
                seg[:, 3].max(),
                seg[np.argmax(seg[:, 3]), 0],
                seg[:, 3].mean(),
            )
        )


def small():
    run(
        "ffmpeg -v error -threads 3 -i out/Hangzhou.mp4 -vf scale=1280:720:flags=bicubic -c:v libx264 -preset veryfast -threads 3 -crf 22 -pix_fmt yuv420p -c:a copy -movflags +faststart -y out/Hangzhou-720p.mp4".split(),
        check=True,
    )
    print(check("out/Hangzhou-720p.mp4"), flush=True)


if __name__ == "__main__":
    for arg in sys.argv[1:] or ["assemble", "deliver"]:
        {
            "assemble": assemble,
            "audit": audit,
            "small": small,
            "deliver": lambda: audit(True),
        }[arg]()
