"""Compare four synchronous shots with the first cut. Supply its project directory."""

from pathlib import Path
import sys
import subprocess as sp

root = Path(sys.argv[1]).resolve()
shoots = [(3, 9, 3), (5, 16, 4), (7, 24, 5), (17, 64, 4)]
inputs = []
for n, folder in enumerate([root, Path.cwd()]):
    paths = [(folder / "work" / f"{i:02}.mp4") for i, _, _ in shoots]
    assert all(p.is_file() for p in paths)
    listing = f"work/reel{n}.txt"
    Path(listing).write_text("".join(f"file '{p}'\n" for p in paths))
    inputs.extend(["-threads", "2", "-f", "concat", "-safe", "0", "-i", listing])
font = "/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc"
video = ";".join(
    f"[{i}:v]scale=960:540:flags=lanczos,setsar=1[half{i}]" for i in range(2)
)
video += ";[half0][half1]hstack=inputs=2,pad=1920:616:0:76:color=0x0b292a,"
for x, label, c in [
    (40, "杭州  /  原片", "d2dbcf"),
    (1000, "杭州  /  修订版", "f4d8a3"),
]:
    video += f"drawtext=fontfile={font}:text='{label}':fontsize=32:x={x}:y=20:fontcolor=0x{c},"
video += "drawbox=x=959:y=0:w=2:h=616:c=0xcdb585@0.62:t=fill,format=yuv420p[out]"
audio = "[2:a]asplit=4[p0][p1][p2][p3];"
for j, (_, a, d) in enumerate(shoots):
    audio += f"[p{j}]atrim={a}:{a + d},asetpts=PTS-STARTPTS,afade=t=in:d=0.045,afade=t=out:st={d - 0.094}:d=0.094[a{j}];"
audio += "[a0][a1][a2][a3]concat=n=4:v=0:a=1[sound]"
f = "out/Compare.mp4"
sp.run(
    [
        "ffmpeg",
        "-v",
        "error",
        "-xerror",
        "-filter_complex_threads",
        "2",
        *inputs,
        "-i",
        "work/full.wav",
        "-filter_complex",
        video + ";" + audio,
        "-map",
        "[out]",
        "-map",
        "[sound]",
        "-c:v",
        "libx264",
        "-crf",
        "19",
        "-preset",
        "veryfast",
        "-threads",
        "2",
        "-c:a",
        "aac",
        "-b:a",
        "224k",
        "-movflags",
        "+faststart",
        "-y",
        f,
    ],
    check=True,
)
sp.run(
    [
        "ffmpeg",
        "-v",
        "error",
        "-threads",
        "2",
        "-i",
        f,
        "-vf",
        "select='eq(n,35)+eq(n,111)+eq(n,288)+eq(n,442)',scale=1536:-2:flags=lanczos,tile=1x4",
        "-frames:v",
        "1",
        "-q:v",
        "2",
        "-y",
        "out/Compare.jpg",
    ],
    check=True,
)
