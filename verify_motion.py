"""Sample the same 3D meshes and check the motion invariants used in the film."""

import subprocess as sp
from pathlib import Path
import os
from shoot import cuts


def metrics(n):
    env = dict(os.environ, METRICS="1")
    args = ["./render", "96", str(30 * cuts[n]), str(30 * cuts[n + 1]), "1"]
    result = sp.run(
        args, check=True, env=env, stdout=sp.DEVNULL, stderr=sp.PIPE, text=True
    )
    data = [line.split() for line in result.stderr.splitlines() if line.strip()]
    if n != 7:
        assert [int(row[1]) for row in data] == list(
            range(cuts[n] * 30, cuts[n + 1] * 30)
        )
    return data


def check():
    a, b, c = map(metrics, (5, 7, 17))
    skin = min(float(row[3]) for row in a)
    cloth = min(float(row[5]) for row in a)
    assert skin > 0.079 and cloth > 0.087
    assert len(b) == 1 and int(b[0][2]) == 151
    assert all(float(row[3]) >= 0.9999 for row in c if float(row[5]) > 0)
    assert max(float(row[7]) for row in c) < 1e-5
    clamp = next(int(row[1]) for row in c if float(row[3]) >= 0.9999)
    lift = next(int(row[1]) for row in c if float(row[5]) > 0)
    assert clamp < lift
    print(
        f"Tea  | {len(a)} frames, skin {skin:.4f}, cloth {cloth:.4f} minimum vertical clearance"
    )
    print("Lake | " + " ".join(b[0]))
    print(
        f"Food | {len(c)} frames, clamp at {clamp}, lift at {lift}, side gap error < 0.00001"
    )
    print("Distances use each scene's own coordinate units.")


if __name__ == "__main__":
    check()
