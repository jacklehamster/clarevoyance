#!/usr/bin/env python3
"""Recompress every PNG of a folder in place, without changing one pixel (smaller download).

Each picture is packed with one row filter at a time and the smallest file wins; the pixels are
compared before anything is written. About a minute for art/solstice."""
import glob, io, os, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor
from PIL import Image

WORKERS = 4
FILTERS = (0, 1, 2, 4)                  # none, left, up, Paeth
COLOUR_TYPE = {1: 0, 2: 4, 3: 2, 4: 6}        # number of channels -> PNG colour type


def filtered(raw, stride, bpp, kind):
    out, prev = bytearray(), bytes(stride)
    for at in range(0, len(raw), stride):
        row = raw[at:at + stride]
        left = bytes(bpp) + row[:-bpp]
        if kind == 0: d = row
        elif kind == 1: d = bytes((a - b) & 255 for a, b in zip(row, left))
        elif kind == 2: d = bytes((a - b) & 255 for a, b in zip(row, prev))
        else:
            d = bytearray()
            for v, a, b, c in zip(row, left, prev, bytes(bpp) + prev[:-bpp]):
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                d.append((v - (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255)
        out.append(kind); out += d; prev = row
    return bytes(out)


def packed(img, kind):
    bpp = len(img.getbands()); w, h = img.size
    z = zlib.compressobj(9, zlib.DEFLATED, 15, 9, zlib.Z_FILTERED if kind else zlib.Z_DEFAULT_STRATEGY)
    body = z.compress(filtered(img.tobytes(), w * bpp, bpp, kind)) + z.flush()
    chunk = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    head = struct.pack(">IIBBBBB", w, h, 8, COLOUR_TYPE[bpp], 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", body) + chunk(b"IEND", b"")


def shrink(path):
    old = open(path, "rb").read()
    img = Image.open(path); img.load()
    tries = [old]
    buf = io.BytesIO(); img.save(buf, format="PNG", optimize=True); tries.append(buf.getvalue())
    if img.mode in ("L", "RGB", "RGBA"): tries += [packed(img, k) for k in FILTERS]
    best = min(tries, key=len)
    if len(best) < len(old):
        new = Image.open(io.BytesIO(best))
        assert (new.mode, new.size, new.convert("RGBA").tobytes()) == (img.mode, img.size, img.convert("RGBA").tobytes()), path
        with open(path + ".tmp", "wb") as f: f.write(best)
        os.replace(path + ".tmp", path)
    return len(old), len(best)


if __name__ == "__main__":
    with ProcessPoolExecutor(WORKERS) as pool:
        sizes = list(pool.map(shrink, sorted(glob.glob(os.path.join(sys.argv[1], "*.png")))))
    print("%d -> %d bytes" % (sum(a for a, _ in sizes), sum(b for _, b in sizes)))
