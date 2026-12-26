#!/usr/bin/env python3
"""Bakes art/solstice/font.png + font.txt from STIX Two Text (SIL Open Font
License 1.1, ships with macOS) and Inter (SIL Open Font License 1.1, SANS=path of
Inter.ttf). Four faces: 0 text, 1 italic, 2 titles, 3 the other world, which is printed.
    python3 scripts/gen_solstice_font.py"""
from PIL import Image, ImageDraw, ImageFont
import os
D = "/System/Library/Fonts/Supplemental/"
CH = [chr(c) for c in range(32, 127)] + list("àâäéèêëîïôöùûüçœæÀÂÉÈÊÎÔÛÇŒÆ’‘“”«»…—–·←→↑↓×•°")
W, H = 2048, 1024
img = Image.new("L", (W, H), 0); d = ImageDraw.Draw(img); x = y = 2; rowh = 0; out = []
for face, (f, size, var) in enumerate([("STIXTwoText.ttf", 54, "Medium"), ("STIXTwoText-Italic.ttf", 54, "Medium Italic"), ("STIXTwoText.ttf", 104, "Regular"), (os.environ["SANS"], 54, "Medium")]):
    ft = ImageFont.truetype(f if "/" in f else D + f, size); ft.set_variation_by_name(var)
    out.append("face %d %d" % (face, size)); chars = CH if face != 2 else [c for c in CH if c.isalpha() or c in " ’'—-·.,:0123456789"]
    rowh = 0; x = 2; y += 2
    for c in chars:
        b = ft.getbbox(c, anchor="ls"); w, h = b[2] - b[0] + 4, b[3] - b[1] + 4
        if x + w > W: x = 2; y += rowh + 2; rowh = 0
        d.text((x - b[0] + 2, y - b[1] + 2), c, font=ft, fill=255, anchor="ls")
        out.append("%d %d %d %d %d %d %d %.2f" % (ord(c), x, y, w, h, b[0] - 2, b[1] - 2, ft.getlength(c))); x += w + 2; rowh = max(rowh, h)
    y += rowh
assert y < H, y
img.save("art/solstice/font.png"); open("art/solstice/font.txt", "w").write("\n".join(out) + "\n"); print("used", y)
