"""潮生 / Undertow. An original score in D, 60 bars at 120 BPM.
All pressure waves made locally. No samples, MIDI, or external impulses.
"""

import numpy as np
from scipy import signal as sg
from scipy.io import wavfile
from functools import lru_cache
from pathlib import Path

Path("out").mkdir(exist_ok=True)
Path("work").mkdir(exist_ok=True)
R = 48000
N = R * 120
rnd = np.random.default_rng(59372)
ru = rnd.uniform
twopi = np.pi * 2


def seconds(d):
    return np.arange(int(d * R), dtype=np.float32) / R


def freq(p):
    return 440 * 2 ** ((p - 69) / 12)


def db(v):
    return 10 ** (v / 20)


def env(t, x, y):
    return np.interp(t, x, y).astype("f")


def noise(n, lo, hi, order=2):
    a = sg.sosfilt(
        sg.butter(order, [lo, hi], fs=R, btype="bandpass", output="sos"),
        rnd.standard_normal(n, dtype="f"),
    )
    return (a / (np.std(a) + 1e-7)).astype("f")


dry, wet, fx = [np.zeros((N, 2), "f") for i in range(3)]


def put(s, y, g=1, p=0, rev=0.24, eff=False):
    a = int(s * R)
    b = min(N, a + len(y))
    if a < 0 or b <= a:
        return
    for c, z in enumerate([-1, 1]):
        x = y[: b - a] * (g * np.sqrt(0.5 + 0.46 * z * p))
        if eff:
            fx[a:b, c] += x
        else:
            dry[a:b, c] += x
            wet[a:b, c] += x * rev


@lru_cache(None)
def table(kind, p, k):
    # Bandlimited, vowel / body resonances per section.
    f = freq(p)
    x = twopi * np.arange(8192) / 8192
    a = np.zeros(len(x))
    for h in range(1, min(52, int(14700 / f))):
        u = f * h

        def bump(r, b):
            return np.exp(-(((u - r) / b) ** 2))

        if kind == "horn":
            w = (
                (0.48 + 1.61 * bump(473, 235) + 0.74 * bump(940, 320))
                * np.exp(-u / 3250)
                / h**0.81
            )
        if kind == "strings":
            w = (
                (
                    0.88
                    + bump(540, 188)
                    + 0.49 * bump(1400, 548)
                    + 0.76 * bump(2700, 680)
                )
                * np.exp(-u / 6200)
                / h**0.99
            )
        if kind == "ah":
            w = (
                0.21
                + 3.9 * bump(705, 142)
                + 2.2 * bump(1115, 189)
                + 0.49 * bump(2540, 275)
            ) / h**0.92
        if kind == "cello":
            w = (
                (1 + 0.87 * bump(380, 204) + 0.34 * bump(1300, 248))
                * np.exp(-u / 2200)
                / h**1.08
            )
        if kind == "soft":
            w = np.exp(-u / 1280) / h**1.23
        a += np.sin(h * x + ru(-1.1, 1.1)) * w
    return (a / (np.std(a) + 1e-7)).astype("f")


def section(s, p, d, g, kind="strings", pan=0, atk=0.24, tail=0.48, sw=0, voices=5):
    t = seconds(d + tail)
    a = min(atk, d * 0.44)
    shape = (
        env(t, [0, a, d * 0.64, d, d + tail], [0, 0.89 - sw * 0.39, 1, 0.72, 0]) ** 1.48
    )
    for i in range(voices):
        drift = ru(0.988, 1.012) if kind == "ah" else ru(0.994, 1.0065)
        ph = ru(0, twopi)
        cycles = (
            freq(p)
            * drift
            * (
                t
                + ru(0.000049, 0.000185) * np.sin(ru(26, 37) * t + ph)
                + 0.00037 * np.sin(ru(3.8, 6) * t + ph)
            )
        )
        idx = (cycles * 8192 + ru(0, 8192)).astype("i") & 8191
        y = table(kind, p, i % 2)[idx] * shape * (0.924 + 0.076 * np.sin(t * 5 + ph))
        put(
            s + ru(0, 0.033),
            y,
            g / np.sqrt(voices),
            np.clip(pan + ru(-0.47, 0.47), -0.96, 0.96),
            0.45 if kind == "ah" else 0.32,
        )


def flute(s, p, d, g, pan=-0.23, grace=0):
    t = seconds(d + 0.16)
    pitch = freq(p)
    ph = ru(0, twopi)
    v = (
        1
        + 0.0065 * np.sin(t * 31.3 + ph) * (1 - np.exp(-t * 5))
        - 0.025 * np.exp(-t * 52)
    )
    if grace:
        v *= 1 + (2 ** (grace / 12) - 1) * env(t, [0, 0.057, 0.098], [1, 0.96, 0])
    x = np.cumsum(v.astype("d")) * (twopi * pitch / R)
    a = (
        env(
            t,
            [0, min(d * 0.31, 0.112), 0.58 * d, d * 0.953, d + 0.16],
            [0, 0.83, 1, 0.74, 0],
        )
        ** 1.34
    )
    y = (
        np.sin(x)
        + 0.19 * np.sin(2 * x + 0.21)
        + 0.052 * np.sin(3 * x + 0.3)
        + 0.042 * np.sin(4 * x)
    )
    y += noise(len(t), 900, 5300) * (0.046 + 0.13 * np.exp(-23 * t))
    put(s, y * a, g, pan, 0.53)


def pluck(s, p, g, d=1.6, pan=0.24, bend=0):
    t = seconds(d)
    a = np.zeros_like(t)
    f = freq(p)
    cycle = f * (t + 0.00032 * np.sin(31 * t) * t + 0.00032 * (1 - np.exp(-t * 60)))
    if bend:
        cycle += f * 0.044 * np.maximum(0, t - 0.158)
    for i in range(1, 10):
        a += (
            np.sin(twopi * cycle * i * np.sqrt(1.0 + 0.00012 * i * i) + 0.17 * i)
            * np.exp(-(2 + i * 0.94) * t / d)
            * (np.sin(i * 0.57) / (i**1.03))
        )
    a += noise(len(a), 890, 8740) * np.exp(-t * 128) * 0.067
    put(s, a * env(t, [0, 0.002, d * 0.76, d], [0, 1, 1, 0]), g * 1.54, pan, 0.5)


def taiko(s, g=1, bass=True, pan=0.06):
    t = seconds(2.5)
    f = ru(44, 50) if bass else ru(79, 96)
    a = f * t + 0.62 * (1 - np.exp(-43 * t)) + 0.19 * (1 - np.exp(-101 * t))
    w = (
        np.sin(twopi * a) * np.exp(-t * 4.33)
        + 0.59 * np.sin(twopi * a * 1.53) * np.exp(-t * 7.47)
        + 0.32 * np.sin(twopi * a * 2.24) * np.exp(-t * 12)
    )
    w += 0.45 * noise(len(t), 98, 500) * np.exp(-t * 15) + 0.16 * noise(
        len(t), 600, 6700
    ) * np.exp(-t * 59)
    put(s, w * (1 - np.exp(-t * 490)), g, pan, 0.239)


def wash(s, d, g, lo, hi, peak=0.62, eff=False, pan=0):
    t = seconds(d)
    for c in [-1, 1]:
        a = (
            noise(len(t), lo, hi)
            * np.sin(np.pi * 0.5 * env(t, [0, d * peak, d], [0, 1, 0])) ** 2
        )
        put(s, a, g * 0.77, pan + c * 0.71, 0.34, eff)


def bass(s, p, d, g):
    t = seconds(d + 0.21)
    a = env(t, [0, 0.058, d * 0.8, d, d + 0.21], [0, 1, 0.91, 0.59, 0])
    ph = t * twopi * freq(p)
    put(s, a * (np.sin(ph) + 0.26 * np.sin(ph * 2) + 0.14 * np.sin(ph * 3)), g, 0, 0.09)


def bell(s, p, g):
    t = seconds(4.7)
    w = np.zeros_like(t)
    for h, l in [(1, 1), (2.015, 0.27), (2.989, 0.17), (4.21, 0.08), (6.83, 0.025)]:
        w += np.sin(t * twopi * freq(p) * h) * np.exp(-t * (1 + h * 0.37)) * l
    put(s, w * (1 - np.exp(-t * 49)), g, 0.48, 0.56)


# Root, soft string voicing, zither register. Voice leading stays close.
ch = {
    "D": (38, [50, 57, 62, 66], [62, 66, 69, 74, 78, 81]),
    "B": (35, [47, 54, 62, 66], [59, 62, 66, 69, 74, 78]),
    "G": (31, [43, 55, 59, 62], [55, 59, 62, 67, 71, 74]),
    "A": (33, [45, 52, 61, 64], [57, 61, 64, 69, 73, 76]),
    "E": (40, [52, 55, 59, 64], [59, 64, 67, 71, 76, 79]),
    "F": (30, [42, 54, 57, 61], [57, 61, 66, 69, 73, 78]),
    "S": (33, [45, 52, 62, 64], [57, 62, 64, 69, 74, 76]),
}
bars = [
    "-",
    "D",
    "D",
    "D",
    "B",
    "G",
    "D",
    "A",
    "B",
    "G",
    "E",
    "S",
    "D",
    "A",
    "B",
    "G",
    "D",
    "A",
    "G",
    "S",
    "B",
    "B",
    "G",
    "E",
    "D",
    "A",
    "B",
    "G",
    "D",
    "F",
    "G",
    "A",
    "B",
    "D",
    "G",
    "D",
    "E",
    "B",
    "G",
    "S",
    "B",
    "G",
    "D",
    "A",
    "B",
    "G",
    "E",
    "A",
    "D",
    "A",
    "B",
    "G",
    "D",
    "A",
    "G",
    "S",
    "D",
    "D",
    "D",
    "D",
]
for bar, c in enumerate(bars):
    if c == "-":
        continue
    start = bar * 2
    root, notes, pattern = ch[c]
    big = bar in range(12, 20) or bar in range(40, 57)
    tide = 40 <= bar < 48
    force = np.interp(
        bar,
        [1, 5, 10, 11, 12, 18, 20, 25, 34, 39, 40, 47, 48, 54, 56, 57, 59],
        [
            0.27,
            0.46,
            0.62,
            0.87,
            1.24,
            0.93,
            0.34,
            0.54,
            0.46,
            0.92,
            1.37,
            1.46,
            1.28,
            1.44,
            1.38,
            0.56,
            0.22,
        ],
    )
    length = 1.44 if bar == 39 else 1.995
    if bar < 59:
        for i, p in enumerate(notes):
            section(
                start,
                p,
                length,
                0.077 * force,
                "cello"
                if i < 1
                else "strings"
                if big or bar in range(33, 40)
                else "soft",
                [-0.15, 0.42, -0.54, 0.11][i],
                0.32 if not big else 0.145,
                0.57,
                0.66,
            )
        bass(start, root, length, force * 0.182)
    if big:
        section(
            start,
            notes[0] + 12,
            length,
            0.073 * force,
            "horn",
            0.13,
            0.17,
            0.46,
            0.32,
            4,
        )
        if bar >= 40 or bar in [12, 13, 16, 18]:
            for i, p in enumerate(notes[1:]):
                section(
                    start,
                    p + 12,
                    length,
                    force * 0.041,
                    "ah",
                    [-0.33, 0.48, 0.2][i],
                    0.31,
                    0.64,
                    0.7,
                )
    if bar in range(10, 20) or 35 <= bar < 56:
        for j, x in enumerate([0, 0.25, 0.5, 0.75, 1, 1.25, 1.5, 1.75]):
            if bar == 39 and x > 1.24:
                continue
            p = [
                notes[0],
                notes[1],
                notes[2],
                notes[1],
                notes[0],
                notes[1],
                notes[3],
                notes[1],
            ][j]
            section(
                start + x,
                p,
                0.112,
                [0.117, 0.051, 0.081, 0.057, 0.092, 0.045, 0.087, 0.052][j] * force,
                "cello",
                -0.33,
                0.024,
                0.159,
                0.08,
                3,
            )
            if bar >= 48 and j % 2 == 0:
                pluck(start + x, pattern[j // 2 + 1] + 12, 0.112, 1, 0.44)
    if 5 <= bar <= 10 or 23 <= bar <= 33:
        pat = ([0, 2, 3, 4, 2], [1, 2, 3, 5, 4], [0, 1, 2, 3, 1])[bar % 3]
        for j, (x, k) in enumerate(zip([0, 0.491, 0.758, 1.015, 1.516], pat)):
            pluck(
                start + x,
                pattern[k],
                (0.127 if j != 0 else 0.221),
                1.86,
                0.25 if j % 2 else -0.17,
                bar % 3 == 2 and j == 3,
            )
    if 20 <= bar < 23:
        taiko(start, 0.48 if bar == 20 else 0.29)
    if big or 36 <= bar < 40 or bar == 11:
        taiko(start, 0.64 * force)
        for x, l in (
            [(0.76, 0.31), (1, 0.5), (1.5, 0.37), (1.747, 0.21)]
            if bar % 2
            else [(1, 0.34), (1.5, 0.24)]
        ):
            if bar == 39 and x > 1.35:
                continue
            taiko(start + x, l * force, x == 1, 0.41 if x != 1 else 0.04)
        if bar >= 40 and bar < 56:
            for i in range(4):
                wash(
                    start + i * 0.5, 0.31, 0.033 if i % 2 else 0.045, 4700, 13000, 0.04
                )
print("orchestra", flush=True)
# Two related statements of the main theme. Short grace notes into sustained tones.
for s, p, d, orn in [
    (4, 69, 1.27, -3),
    (5.49, 74, 0.39, -2),
    (6, 76, 0.69, 0),
    (6.76, 78, 1.11, 2),
    (8.05, 76, 0.66, 0),
    (8.79, 74, 0.94, 2),
    (10, 71, 0.72, 0),
    (10.78, 69, 1.14, 2),
    (12, 66, 0.68, 0),
    (12.78, 69, 0.4, 0),
    (13.27, 74, 0.58, -2),
    (14, 76, 1.32, 2),
    (16, 78, 1.28, 3),
    (17.5, 76, 0.37, 0),
    (18, 74, 1.69, 2),
    (20, 71, 0.77, 0),
    (21, 76, 0.76, -2),
    (22, 74, 0.62, 0),
    (22.75, 76, 0.9, 0),
    (40.55, 54, 1.24, -2),
    (42, 59, 1.57, 0),
    (44, 62, 1.21, -3),
    (45.53, 59, 0.41, 0),
    (46, 64, 0.84, 2),
    (47, 66, 0.67, 0),
    (48, 74, 0.7, 2),
    (48.74, 78, 0.73, 0),
    (49.5, 76, 0.35, 0),
    (50, 73, 1.48, 3),
    (52.06, 71, 0.64, -2),
    (52.8, 69, 0.35, 0),
    (53.29, 66, 0.52, 0),
    (54, 67, 1.51, 2),
    (56.01, 69, 0.58, -3),
    (56.74, 74, 1.06, 2),
    (58, 73, 1.28, 0),
    (59.47, 69, 0.36, 0),
    (60, 71, 0.8, 3),
    (61, 74, 0.7, 0),
    (62, 76, 1.4, -2),
    (64, 78, 1.36, 3),
    (65.48, 76, 0.31, 0),
    (66, 74, 1.71, 2),
    (68, 71, 1.24, -2),
    (69.46, 67, 0.41, 0),
    (70, 66, 1.69, 3),
    (72.1, 64, 0.72, 0),
    (73, 66, 0.69, 0),
    (74.2, 71, 1.47, -2),
    (115, 69, 0.54, 0),
    (115.74, 74, 1.2, 2),
    (117.21, 62, 1.83, 0),
]:
    flute(s, p, d, 0.19 if s < 40 or s > 114 else 0.163, grace=orn)
for s, p in [
    (2.07, 86),
    (9, 81),
    (16, 78),
    (24, 86),
    (29, 81),
    (36, 79),
    (40, 59),
    (44, 83),
    (48, 81),
    (56, 78),
    (60, 79),
    (68, 86),
    (72, 79),
    (96, 86),
    (104, 90),
    (112, 86),
    (117.17, 74),
]:
    bell(s, p, 0.139)
for s in [
    3.39,
    11.38,
    19.4,
    23.39,
    35.43,
    47.38,
    55.4,
    63.41,
    77.45,
    95.41,
    103.4,
    111.4,
    114.35,
]:
    for i, p in enumerate([54, 57, 62, 66, 69, 74, 76, 81]):
        pluck(s + i * 0.071, p, 0.106 + i * 0.008, 1.58, 0.44 - i * 0.15)
theme = [
    (0, 74, 1.41),
    (1.5, 76, 0.45),
    (2, 81, 1.17),
    (3.25, 76, 0.58),
    (4, 78, 1.43),
    (5.5, 74, 0.38),
    (6, 71, 1.79),
    (8, 69, 0.87),
    (9, 74, 0.73),
    (9.75, 78, 0.23),
    (10, 76, 1.33),
    (11.5, 73, 0.41),
    (12, 71, 1.23),
    (13.5, 74, 0.42),
    (14, 76, 1.79),
]
storm = [
    (0, 71, 0.73),
    (0.75, 74, 0.71),
    (1.5, 78, 0.36),
    (2, 79, 1.21),
    (3.25, 78, 0.48),
    (4, 74, 1.1),
    (5.25, 69, 0.51),
    (6, 76, 1.83),
    (8, 83, 1.46),
    (9.5, 81, 0.35),
    (10, 79, 0.95),
    (11, 74, 0.81),
    (12, 76, 0.94),
    (13, 79, 0.8),
    (14, 81, 1.84),
]
for start, seq in [(24, theme), (80, storm), (96, theme), (112, [(0, 74, 2.53)])]:
    for x, p, d in seq:
        s = start + x
        section(s, p - 12, d, 0.194, "horn", 0.12, 0.095, 0.39, 0.22, 6)
        section(s + 0.012, p, d, 0.146, "strings", -0.29, 0.137, 0.45, 0.23, 7)
        if start >= 80:
            section(s + 0.031, p, d, 0.079, "horn", 0.31, 0.098, 0.38, 0.04, 4)
        if d > 1.2 and start != 112:
            section(
                s + 0.12, p + 12, d - 0.13, 0.051, "strings", -0.19, 0.26, 0.5, 0.32, 4
            )
for s in [20, 24, 32, 40, 48, 68, 76, 80, 85, 88, 92, 96, 100, 104, 108, 112]:
    strong = s in (24, 80, 88, 96, 112)
    a = 1 if strong else 0.58
    if s != 80:
        wash(s - 1.33, 1.36, 0.092 * a, 680, 8300, 0.975)
    wash(s, 3.45, 0.11 * a, 3300, 13500, 0.014)
    if strong:
        taiko(s, 0.72)
        t = seconds(3.5)
        put(
            s,
            np.sin(twopi * (34 * t + 1.92 * (1 - np.exp(-10 * t)))) * np.exp(-2.37 * t),
            0.48,
        )
for s in [23, 38, 75, 77, 78, 86.96, 94.97, 103, 111]:
    for j in range(7):
        taiko(s + 0.125 * j, 0.12 + j * 0.055, False, ru(-0.62, 0.62))
print("themes", flush=True)


# Synthesized hall with early side reflections and a damped diffuse tail
def room():
    for k in range(2):
        t = seconds(4.3)
        ir = (
            noise(len(t), 160, 8100) * np.exp(-t * 3.04)
            + noise(len(t), 90, 2800) * np.exp(-t * 1.86)
        ) * env(t, [0, 0.025, 0.105, 4.3], [0, 0, 1, 1])
        ir = ir / np.linalg.norm(ir) * 0.966
        for sec, wt in [
            (0.035, 0.4),
            (0.056, -0.19),
            (0.087, 0.26),
            (0.153, 0.19),
            (0.184, -0.13),
        ]:
            ir[int(R * (sec + ru(0, 0.011)))] += wt
        dry[:, k] += sg.oaconvolve((wet[:, k] * 0.77 + wet[:, 1 - k] * 0.38), ir)[:N]


room()
# A half-second breath before the first breaking wave
dry *= env(
    seconds(120),
    [0, 79.33, 79.55, 79.993, 80.012, 118.1, 119.86],
    [1, 1, 0.008, 0.008, 1, 1, 0],
)[:, None]
print("hall", flush=True)


def drop(s, scale=0.3):
    for i in range(4):
        t = seconds(0.81)
        f = ru(524, 963) * (1 + i * 0.28)
        y = (
            np.sin(twopi * f * t * (1 + 0.56 * t))
            * np.exp(-t * (18 + i * 6))
            * np.minimum(1, t * 850)
        )
        put(s + i * 0.053, y, scale / (1 + i), 0.16, eff=True)
    wash(s, 0.66, scale * 0.23, 740, 3110, 0.038, True)


def waves(s, d, g):
    for i in range(2):
        t = seconds(d)
        p = np.sin(2.35 * t + 0.87 * i + 0.64 * np.sin(t * 3.4))
        g1 = noise(len(t), 47, 340) * 0.94 + noise(len(t), 455, 5330) * (
            0.16 + p * 0.052
        )
        g1 *= env(t, [0, d * 0.096, d * 0.78, d], [0, 1, 1, 0]) * (0.83 + 0.13 * p)
        put(s, g1, g, -0.84 + i * 1.68, eff=True)


waves(0, 2.04, 0.166)
drop(2, 0.38)
waves(3.1, 10, 0.024)
waves(25, 12.39, 0.019)
waves(48, 8, 0.016)
waves(69, 9.5, 0.033)
waves(75, 4.57, 0.078)
waves(79.99, 16.84, 0.097)
waves(88, 4.33, 0.107)
waves(115, 5, 0.018)
drop(116.23, 0.176)
for s in [4.81, 7.35, 10.5, 12.6, 19.3, 21.5, 29.8, 42.1, 69.2, 76.5]:
    for i in range(3):
        t = seconds(0.17)
        f = ru(1950, 2700)
        put(
            s + i * 0.231,
            np.sin(twopi * f * (t + 0.014 * np.sin(25 * t)))
            * np.sin(t * np.pi / 0.17) ** 2,
            0.0105,
            ru(-0.8, 0.8),
            eff=True,
        )
for s in (
    9,
    11.6,
    19.39,
    23.33,
    31.62,
    39.3,
    47.5,
    55.5,
    59.5,
    71.6,
    79.01,
    84.6,
    87.6,
    91.35,
    95.3,
    99.4,
    103.5,
    107.55,
    111.6,
    114.3,
):
    wash(s, 0.79, 0.067, 134, 1920, 0.55, True)
for j in range(13):
    wash(16 + j * 0.287, 0.54, 0.026, 1033, 9330, 0.27, True)
for s in [49.3, 52.4, 54.33, 69.7, 72.6]:
    wash(s, 1.52, 0.026, 350, 3600, 0.48, True)
wash(59.92, 4.27, 0.031, 2600, 13430, 0.38, True)
for j in range(115):
    t = seconds(0.028)
    put(
        60 + ru(0, 3.94),
        noise(len(t), 1800, 8200) * np.exp(-t * 144),
        ru(0.009, 0.05),
        ru(-0.86, 0.86),
        eff=True,
    )


def master(src, path):
    x = sg.sosfilt(
        sg.butter(2, 29, "highpass", fs=R, output="sos"), src, axis=0
    ).astype("f")
    rms = np.sqrt((x.reshape(-1, 2400, 2) ** 2).mean(axis=(1, 2)))
    p = np.convolve(rms, np.hanning(27) / 13, mode="same")
    # Moderate wideband compression, preserving the transients
    gain = 0.329 / np.maximum(0.182, p) ** 0.64
    for k in range(2):
        x[:, k] *= np.interp(np.arange(N), np.arange(len(p)) * 2400 + 1200, gain)
    x = 0.946 * np.tanh(x * 1.15)
    x *= db(
        env(
            seconds(120),
            [
                0,
                3,
                9,
                17,
                21,
                24,
                36,
                40,
                45,
                48,
                55,
                65,
                70,
                77,
                80,
                88,
                100,
                112,
                114,
                117,
                120,
            ],
            [
                -3,
                -5.7,
                -5.25,
                -4.3,
                -3.4,
                -1.65,
                -2,
                -5.8,
                -5.5,
                -4,
                -4.2,
                -4.85,
                -5.6,
                -3.5,
                -0.9,
                -0.74,
                -1.23,
                -1.09,
                -3.75,
                -5.7,
                -8,
            ],
        )
    )[:, None]
    print(
        path,
        "rms",
        20 * np.log10(np.sqrt((x * x).mean())),
        "peak",
        np.max(abs(x)),
        flush=True,
    )
    wavfile.write(path, R, np.rint(x * 32767).astype("int16"))


master(dry, "out/Undertow.wav")
master(dry + fx, "work/full.wav")
