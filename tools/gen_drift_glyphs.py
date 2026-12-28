#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Nola Drift
# The Low Way screen's Drift Glyphs (firmware/src/lowway.c): assets/nola-drift/web/glyph-*.svg, her own signs, as 8-bit alpha
# images of W x H px. tools/gen_ghoulbox_art.py packs them with the boot art.
#   gen_drift_glyphs.py SHEET.png     all of them, large
import re
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

W = H = 36
SS = 8
DIR = Path(__file__).resolve().parent.parent / "assets/nola-drift/web"


def outlines(d):
    """the path's closed outlines (M, C, L, Z, absolute) as points"""
    out, cur = [], []
    for cmd, arg in re.findall(r"([MCLZ])([^MCLZ]*)", d):
        v = [float(x) for x in re.findall(r"-?[\d.]+", arg)]
        p = list(zip(v[::2], v[1::2]))
        if cmd == "M":
            cur = p[:]
            out.append(cur)
        elif cmd == "L":
            cur += p
        elif cmd == "C":
            for i in range(0, len(p), 3):
                a, (b, c, e) = cur[-1], p[i:i + 3]
                for k in range(1, 9):
                    t = k / 8
                    s = 1 - t
                    cur.append(tuple(s**3 * a[j] + 3 * s * s * t * b[j] + 3 * s * t * t * c[j] + t**3 * e[j] for j in (0, 1)))
    return out


def glyph(path):
    svg = path.read_text()
    im = Image.new("1", (W * SS, H * SS), 0)
    for o in outlines(re.search(r' d="([^"]*)"', svg).group(1)):          # even-odd: the outlines xored
        one = Image.new("1", im.size, 0)
        ImageDraw.Draw(one).polygon([(x * W * SS / 100, y * H * SS / 100) for x, y in o], fill=1)
        im = ImageChops.logical_xor(im, one)
    return im.convert("L").resize((W, H), Image.BOX)


def glyphs():
    return [glyph(p) for p in sorted(DIR.glob("glyph-*.svg"))]


if __name__ == "__main__":
    g = glyphs()
    sheet = Image.new("L", (len(g) * 160, 160), 0)
    for i, im in enumerate(g):
        sheet.paste(im.resize((144, 144)), (i * 160 + 8, 8))
    sheet.save(sys.argv[1])
