import os
import sys, subprocess as sp
from PIL import Image

W = int(sys.argv[1])
for arg in sys.argv[2:]:
    i = int(float(arg) * 30)
    b = sp.check_output([os.getenv("R","./render"), str(W), str(i), str(i + 1), "1"])
    Image.frombytes("RGB", (W, W * 9 // 16), b).save(
        "proof/" + arg + ".jpg", quality=95
    )
