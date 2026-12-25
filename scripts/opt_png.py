#!/usr/bin/env python3
"""Recompress every PNG of a folder in place, without changing one pixel (smaller download)."""
import glob, os, sys
from PIL import Image

before = after = 0
for path in sorted(glob.glob(os.path.join(sys.argv[1], "*.png"))):
    img = Image.open(path)
    img.load()
    tmp = path + ".tmp"
    img.save(tmp, format="PNG", optimize=True)
    check = Image.open(tmp)
    assert (check.mode, check.size, check.tobytes()) == (img.mode, img.size, img.tobytes()), path
    before += os.path.getsize(path)
    if os.path.getsize(tmp) < os.path.getsize(path):
        os.replace(tmp, path)
    else:
        os.remove(tmp)
    after += os.path.getsize(path)
print("%d -> %d bytes" % (before, after))
