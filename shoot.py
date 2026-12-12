import os, subprocess as sp, time, sys, concurrent.futures as cf

cuts = [
    0,
    0,
    4,
    9,
    12,
    16,
    20,
    24,
    29,
    32,
    36,
    40,
    44,
    48,
    53,
    56,
    60,
    64,
    68,
    72,
    76,
    80,
    85,
    88,
    92,
    96,
    100,
    104,
    108,
    112,
    115,
    120,
]
size = int(os.getenv("SIZE", "1920"))


crf = int(os.getenv("CRF", "15"))
if not 0 <= crf <= 51:
    raise ValueError("CRF must be 0..51")


def shot(n):
    start = time.time()
    path = f"work/{n:02d}.mp4"
    print("Start", path, flush=True)
    p = sp.Popen(
        ["./render.exe" if os.name == "nt" else "./render", str(size), str(30 * cuts[n]), str(30 * cuts[n + 1]), "1"],
        stdout=sp.PIPE,
    )
    enc = sp.run(
        f"ffmpeg -v error -f rawvideo -s {size}x{size * 9 // 16} -pix_fmt rgb24 -r 30 -i - -vf scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_inp -c:v libx264 -threads 2 -preset veryfast -crf {crf} -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -y {path}".split(),
        stdin=p.stdout,
    )
    assert enc.returncode == 0 and p.wait() == 0
    print("Done", n, int(time.time() - start), "s", flush=True)


if __name__ == "__main__":
    with cf.ThreadPoolExecutor(max_workers=int(os.getenv("JOBS", "2"))) as pool:
        list(pool.map(shot, map(int, sys.argv[1:] or range(1, 31))))
