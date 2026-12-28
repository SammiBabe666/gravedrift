#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Nola Drift
# HOME > ORACLE's 22 cards (firmware/src/oracle.c): each a small emblem, drawn here (no pictures from any deck), as 8-bit
# alpha images of W x H px. tools/gen_ghoulbox_art.py packs them with the boot art.
#   gen_oracle_art.py SHEET.png     all of them, large, to look at
import math
import sys

from PIL import Image, ImageDraw

W, H, SS = 48, 66, 8


class Pen:
    def __init__(self):
        self.im = Image.new("L", (W * SS, H * SS), 0)
        self.d = ImageDraw.Draw(self.im)

    def line(self, *p, w=1.7, c=255):
        q = [(x * SS, y * SS) for x, y in p]
        self.d.line(q, fill=c, width=int(w * SS), joint="curve")
        for x, y in (q[0], q[-1]):
            r = w * SS / 2
            self.d.ellipse([x - r, y - r, x + r, y + r], fill=c)

    def poly(self, *p, c=255):
        self.d.polygon([(x * SS, y * SS) for x, y in p], fill=c)

    def disc(self, x, y, r, c=255, ry=None):
        ry = ry or r
        self.d.ellipse([(x - r) * SS, (y - ry) * SS, (x + r) * SS, (y + ry) * SS], fill=c)

    def ring(self, x, y, r, w=1.7, c=255, ry=None):
        ry = ry or r
        self.d.ellipse([(x - r) * SS, (y - ry) * SS, (x + r) * SS, (y + ry) * SS], outline=c, width=int(w * SS))

    def arc(self, x, y, r, a, b, w=1.7, c=255, ry=None):
        ry = ry or r
        n = 40
        self.line(*[(x + r * math.cos(math.radians(a + (b - a) * i / n)), y + ry * math.sin(math.radians(a + (b - a) * i / n)))
                    for i in range(n + 1)], w=w, c=c)

    def rect(self, x0, y0, x1, y1, c=255):
        self.d.rectangle([x0 * SS, y0 * SS, x1 * SS, y1 * SS], fill=c)

    def star(self, x, y, r, n=5, k=0.42, c=255, a0=-90):
        self.poly(*[(x + (r if i % 2 == 0 else r * k) * math.cos(math.radians(a0 + 180 * i / n)),
                     y + (r if i % 2 == 0 else r * k) * math.sin(math.radians(a0 + 180 * i / n))) for i in range(2 * n)], c=c)

    def moon(self, x, y, r, dx, c=255):
        self.disc(x, y, r, c)
        self.disc(x + dx, y - abs(dx) * 0.15, r * 0.86, 0)

    def ground(self, y=62):
        self.line((6, y), (42, y), w=1.4)


def inf(p, x, y, r, w=1.7):
    p.line(*[(x + r * 2 * math.cos(t) / (1 + math.sin(t) ** 2), y + r * 1.7 * math.sin(t) * math.cos(t) / (1 + math.sin(t) ** 2))
             for t in [2 * math.pi * i / 60 for i in range(61)]], w=w)


def fool(p):                                            # the bundle on its stick, the cliff's edge, a star
    p.line((8, 40), (38, 12), w=2)
    p.disc(37, 20, 6.5); p.line((37, 12), (33, 16), w=2); p.line((38, 12), (41, 15), w=2)
    p.star(12, 13, 5, 4, 0.3)
    p.poly((0, 48), (24, 48), (27, 53), (23, 58), (26, 66), (0, 66))
    p.line((32, 58), (36, 62), w=1.2); p.line((38, 52), (41, 56), w=1.2)


def magician(p):                                        # the lemniscate over a wand, cup and coin on the table
    inf(p, 24, 11, 7.5, 2)
    p.line((24, 22), (24, 46), w=2.6); p.disc(24, 21, 2.6)
    p.rect(5, 48, 43, 51); p.line((9, 51), (9, 63), w=2.2); p.line((39, 51), (39, 63), w=2.2)
    p.ring(37, 40, 5.5, 1.6); p.star(37, 40, 3.6)
    p.poly((6, 34), (16, 34), (14, 41), (8, 41)); p.line((11, 41), (11, 46), w=1.6); p.line((7, 46), (15, 46), w=1.6)


def priestess(p):                                       # two pillars, the moon between, the veil
    for x in (8, 40):
        p.rect(x - 3.5, 14, x + 3.5, 60); p.rect(x - 5.5, 9, x + 5.5, 13); p.rect(x - 5.5, 60, x + 5.5, 63)
    p.moon(24, 23, 9, 4.5)
    for i, x in enumerate((17, 21.6, 26.2, 31)):
        p.line((x, 40 + (i % 2) * 2), (x, 60 - (i % 2) * 2), w=1.2)
    p.line((14, 38), (34, 38), w=1.6)


def empress(p):                                         # the crown of stars, the heart, the wheat
    for a in range(200, 341, 28):
        p.star(24 + 16 * math.cos(math.radians(a)), 20 + 14 * math.sin(math.radians(a)), 3)
    p.disc(19.5, 27, 5.6); p.disc(28.5, 27, 5.6); p.poly((14.2, 29.5), (33.8, 29.5), (24, 41))
    for x, s in ((9, -1), (39, 1)):
        p.line((24, 63), (x, 44), w=1.4)
        for i in range(4):
            q = i / 4.5
            cx, cy = x + (24 - x) * q * 0.8, 44 + 19 * q * 0.8
            p.disc(cx - 2.2, cy - 1, 1.8, ry=2.6); p.disc(cx + 2.2, cy - 1, 1.8, ry=2.6)


def emperor(p):                                         # the crown over the orb on a stone seat
    p.poly((9, 26), (9, 10), (16.5, 18), (24, 6), (31.5, 18), (39, 10), (39, 26))
    p.rect(9, 27.5, 39, 30)
    p.disc(24, 42, 7); p.line((18, 42), (30, 42), w=1.4, c=0); p.line((24, 32), (24, 36), w=2)
    p.rect(8, 51, 40, 54); p.rect(12, 54, 36, 62, 255); p.rect(15, 56.5, 33, 62, 0)


def hierophant(p):                                      # the triple cross, two crossed keys
    p.line((24, 5), (24, 62), w=2.6)
    for y, r in ((12, 5), (19, 8.5), (26, 12)):
        p.line((24 - r, y), (24 + r, y), w=2.3)
    for s in (-1, 1):
        p.ring(24 + s * 14, 38, 4.4, 1.8)
        p.line((24 + s * 11, 41.5), (24 - s * 11, 60), w=2)
        p.line((24 - s * 8, 57.5), (24 - s * 11, 53.5), w=1.8)


def lovers(p):                                          # two rings joined, an arrow through, rays above
    for a in range(-150, -29, 24):
        p.line((24 + 9 * math.cos(math.radians(a)), 19 + 9 * math.sin(math.radians(a))),
               (24 + 15 * math.cos(math.radians(a)), 19 + 15 * math.sin(math.radians(a))), w=1.4)
    p.disc(24, 18, 4.6)
    p.ring(17, 41, 11, 2.2); p.ring(31, 41, 11, 2.2)
    p.disc(24, 41, 7.2, 0); p.disc(21.4, 39.5, 2.9); p.disc(26.6, 39.5, 2.9); p.poly((18.8, 40.8), (29.2, 40.8), (24, 47))
    p.line((14, 60), (34, 60), w=1.4)


def chariot(p):                                         # the canopy, the wheel
    p.poly((6, 20), (24, 6), (42, 20)); p.star(24, 15.4, 3.4, c=0)
    p.line((10, 20), (10, 36), w=2); p.line((38, 20), (38, 36), w=2)
    p.rect(6, 34, 42, 38)
    p.ring(24, 49, 13, 2.3); p.disc(24, 49, 3)
    for a in range(0, 180, 45):
        c, s = math.cos(math.radians(a + 22)), math.sin(math.radians(a + 22))
        p.line((24 - 12 * c, 49 - 12 * s), (24 + 12 * c, 49 + 12 * s), w=1.4)


def strength(p):                                        # the lemniscate, a lion's face
    inf(p, 24, 9, 6.5, 1.8)
    for a in range(0, 360, 24):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        p.poly((24 + 13 * c - 5 * s, 40 + 13 * s + 5 * c), (24 + 13 * c + 5 * s, 40 + 13 * s - 5 * c), (24 + 21 * c, 40 + 21 * s))
    p.disc(24, 40, 15); p.disc(24, 41, 11.5, 0); p.disc(24, 41, 10.2)
    p.disc(19.4, 37.5, 1.9, 0); p.disc(28.6, 37.5, 1.9, 0)
    p.poly((20.8, 42), (27.2, 42), (24, 45.4), c=0)
    p.line((24, 45), (20.5, 48), w=1.1, c=0); p.line((24, 45), (27.5, 48), w=1.1, c=0)


def hermit(p):                                          # the lantern, its star
    p.arc(24, 14, 7, 180, 360, 2); p.poly((13, 22), (24, 13), (35, 22)); p.rect(12, 22, 36, 25)
    p.line((15, 25), (15, 50), w=2); p.line((33, 25), (33, 50), w=2); p.rect(11, 50, 37, 54); p.rect(15, 54, 33, 57)
    p.star(24, 37.5, 8.5, 6, 0.4)
    for x, y in ((4, 30), (4, 42), (44, 30), (44, 42)):
        p.line((x, y), (x + (3 if x < 24 else -3), y + (1.5 if y < 36 else -1.5)), w=1.3)


def wheel(p):                                           # the wheel in the clouds
    p.ring(24, 32, 20, 2.2); p.ring(24, 32, 12.5, 1.6); p.disc(24, 32, 4)
    for a in range(0, 180, 45):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        p.line((24 - 19 * c, 32 - 19 * s), (24 + 19 * c, 32 + 19 * s), w=1.3)
    p.disc(24, 32, 1.6, 0)
    for x in (9, 39):
        p.disc(x, 61, 5, ry=3); p.disc(x + (4 if x < 24 else -4), 59, 3.6)
        p.star(x, 6, 3.4, 4, 0.3)


def justice(p):                                         # the scales on a sword
    p.poly((24, 3), (26.2, 9), (26.2, 50), (21.8, 50), (21.8, 9))
    p.line((15, 51), (33, 51), w=2.6); p.line((24, 51), (24, 60), w=2.6); p.disc(24, 61.5, 2.6)
    p.line((7, 16), (41, 16), w=2)
    for x, y in ((8, 34), (40, 34)):
        p.line((x, 16), (x - 6, y), w=1); p.line((x, 16), (x + 6, y), w=1)
        p.d.pieslice([(x - 7.4) * SS, (y - 6) * SS, (x + 7.4) * SS, (y + 6) * SS], 0, 180, fill=255)


def hanged(p):                                          # the beam, the figure by one foot, the halo
    p.rect(5, 6, 43, 9.5); p.rect(5, 6, 8.5, 62); p.rect(39.5, 6, 43, 62)
    p.line((24, 9), (24, 32), w=3); p.line((24, 31), (16, 23), w=2.6); p.line((16, 23), (24, 19), w=2.4)
    p.poly((19, 30), (29, 30), (28, 45), (20, 45))
    p.line((19.5, 43), (14, 36), w=2.2); p.line((28.5, 43), (34, 36), w=2.2)
    p.disc(24, 51, 4.6)
    for a in range(10, 171, 32):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        p.line((24 + 7 * c, 51 + 7 * s), (24 + 10.5 * c, 51 + 10.5 * s), w=1.2)


def death(p):                                           # the skull and the scythe
    p.line((40, 8), (30, 63), w=2.2)
    p.poly((41, 6), (30, 5), (17, 9), (6, 18), (18, 13.5), (30, 11.5), (40, 12))
    p.disc(20, 33, 13); p.rect(13, 40, 27, 50)
    for i in range(3):
        p.line((16.5 + i * 3.5, 46), (16.5 + i * 3.5, 51), w=1, c=0)
    p.disc(14.8, 34, 3.7, 0); p.disc(25.2, 34, 3.7, 0); p.poly((20, 38), (17.8, 42.5), (22.2, 42.5), c=0)
    p.ground(62)


def temperance(p):                                      # two cups, the water between
    for x, y, a in ((13, 17, 1), (35, 47, -1)):
        p.poly((x - 8, y - 9), (x + 8, y - 9), (x + 5.5, y + 2), (x - 5.5, y + 2))
        p.line((x, y + 2), (x, y + 9), w=2); p.line((x - 5, y + 10), (x + 5, y + 10), w=2)
    p.arc(20, 38, 14, -62, 4, 2.2); p.arc(17, 40, 13, -62, 0, 1.2)
    p.star(37, 12, 5, 4, 0.3); p.star(10, 50, 4, 4, 0.3)
    p.line((4, 62), (12, 60), (20, 62), (28, 60), (36, 62), (44, 60), w=1.3)


def devil(p):                                           # the horned head
    p.poly((12, 26), (5, 17), (5, 4), (11, 14), (20, 21)); p.poly((36, 26), (43, 17), (43, 4), (37, 14), (28, 21))
    p.poly((10, 22), (38, 22), (35, 40), (24, 55), (13, 40))
    p.poly((11, 28), (2, 26), (11, 35)); p.poly((37, 28), (46, 26), (37, 35))
    p.poly((15, 29), (22, 33), (16, 35), c=0); p.poly((33, 29), (26, 33), (32, 35), c=0)
    p.line((20, 43), (24, 45), (28, 43), w=1.2, c=0)
    p.star(24, 24.6, 0.1); p.poly((21, 54), (27, 54), (24, 64))


def tower(p):                                           # the tower struck
    p.poly((15, 27), (31, 27), (34, 62), (12, 62)); p.rect(12, 23, 34, 27)
    for x in (12, 18.5, 25, 31):
        p.rect(x, 19, x + 3, 23)
    p.rect(20.5, 33, 25.5, 41, 0); p.rect(17, 47, 21, 53, 0); p.rect(26, 47, 30, 53, 0)
    p.poly((40, 2), (29, 13), (34, 14), (24, 22), (38, 12.5), (33, 11.5), (44, 2))
    p.poly((8, 14), (17, 9), (21, 16), (12, 19))
    for x, y in ((6, 32), (40, 34), (7, 46), (41, 49), (5, 57)):
        p.disc(x, y, 1.6, ry=2.4)
    p.ground(63)


def star(p):                                            # the great star, seven small, the water
    p.star(24, 23, 17, 8, 0.36)
    for x, y in ((6, 8), (42, 8), (5, 26), (43, 26), (9, 41), (39, 41), (24, 46)):
        p.star(x, y, 3, 4, 0.34)
    for y in (53, 58, 63):
        p.line(*[(5 + i * 3.8, y + (1.4 if i % 2 else -0.6)) for i in range(11)], w=1.3)


def moon(p):                                            # the moon between two towers, the path
    p.moon(24, 18, 13, 6.5)
    for a in (-120, -90, -60, 120, 90, 60):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        p.line((24 + 15 * c, 18 + 15 * s), (24 + 17.4 * c, 18 + 17.4 * s), w=1.2)
    for x in (7, 41):
        p.rect(x - 4, 38, x + 4, 58); p.rect(x - 5.5, 34, x - 2.4, 38); p.rect(x + 2.4, 34, x + 5.5, 38); p.rect(x - 1.2, 34, x + 1.2, 38)
        p.rect(x - 1.2, 43, x + 1.2, 48, 0)
    p.line((24, 38), (21, 43), (26, 48), (20, 54), (27, 63), w=2)
    p.line((3, 58), (45, 58), w=1.3)


def sun(p):                                             # the sun's face
    for i in range(16):
        a = math.radians(i * 22.5)
        c, s = math.cos(a), math.sin(a)
        if i % 2 == 0:
            p.poly((24 + 13 * c - 3 * s, 28 + 13 * s + 3 * c), (24 + 13 * c + 3 * s, 28 + 13 * s - 3 * c), (24 + 23 * c, 28 + 23 * s))
        else:
            p.line((24 + 15 * c, 28 + 15 * s), (24 + 20 * c, 28 + 20 * s), w=1.4)
    p.disc(24, 28, 12.5)
    p.arc(19, 25, 2.8, 10, 170, 1.3, 0); p.arc(29, 25, 2.8, 10, 170, 1.3, 0); p.line((21.5, 34), (26.5, 34), w=1.3, c=0)
    for x in (10, 24, 38):
        p.disc(x, 58, 3.4); p.disc(x, 58, 1.3, 0); p.line((x, 61), (x, 65), w=1.3)


def judgement(p):                                       # the trumpet, its banner, the graves open
    p.line((6, 8), (32, 28), w=2.6); p.poly((29, 23), (42, 26), (37, 39), (27.5, 31))
    p.poly((13, 17), (22, 24), (17, 36), (8, 29)); p.line((15.5, 20.6), (12.6, 31), w=1.2, c=0); p.line((10.2, 24), (19.4, 28.4), w=1.2, c=0)
    for x in (12, 36):
        p.poly((x - 8, 52), (x + 8, 52), (x + 6, 62), (x - 6, 62)); p.disc(x, 45, 2.8); p.rect(x - 2.6, 48, x + 2.6, 52)
        p.line((x - 2, 48), (x - 5, 42), w=1.4); p.line((x + 2, 48), (x + 5, 42), w=1.4)


def world(p):                                           # the wreath, the drift's moth in it
    for i in range(30):
        a = 2 * math.pi * i / 30
        x, y = 24 + 17 * math.cos(a), 33 + 25 * math.sin(a)
        t = math.atan2(25 * math.cos(a), -17 * math.sin(a)) + (0.6 if i % 2 else -0.6)
        p.line((x - 2.6 * math.cos(t), y - 2.6 * math.sin(t)), (x + 2.6 * math.cos(t), y + 2.6 * math.sin(t)), w=2.6)
    p.line((24, 25), (24, 42), w=2.4); p.line((24, 25), (21.5, 21), w=1); p.line((24, 25), (26.5, 21), w=1)
    for s in (-1, 1):
        p.poly((24, 27), (24 + s * 11, 23), (24 + s * 10, 32), (24, 34)); p.poly((24, 33), (24 + s * 8, 34), (24 + s * 5, 41), (24, 38))
        p.disc(24 + s * 7, 27.6, 1.4, 0)


def back():
    """the card's back: the Nola Drift moth, on its side of the night (assets/nola-drift/moth-alpha.png), a moon and stars"""
    from pathlib import Path
    p = Pen()
    p.moon(24, 10, 6.5, 3.4)
    for x, y in ((8, 14), (40, 14), (8, 54), (40, 54), (24, 60)):
        p.star(x, y, 3.2, 4, 0.3)
    im = p.im.resize((W, H), Image.BOX)
    m = Image.open(Path(__file__).resolve().parent.parent / "assets/nola-drift/moth-alpha.png").convert("L")
    m = m.resize((W, round(m.height * W / m.width)), Image.BOX)
    im.paste(m, (0, 34 - m.height // 2))
    return im


CARDS = (fool, magician, priestess, empress, emperor, hierophant, lovers, chariot, strength, hermit, wheel, justice, hanged,
         death, temperance, devil, tower, star, moon, sun, judgement, world)


def cards():
    out = []
    for f in CARDS:
        p = Pen()
        f(p)
        im = p.im.resize((W, H), Image.BOX)
        out.append(im.point([v if v > 40 else 0 for v in range(256)]))
    return out + [back()]


if __name__ == "__main__":
    ims, z = cards(), 4
    s = Image.new("L", (8 * (W + 6) * z, 3 * (H + 6) * z), 30)
    for k, im in enumerate(ims):
        s.paste(im.resize((W * z, H * z), Image.NEAREST), ((k % 8) * (W + 6) * z + 12, (k // 8) * (H + 6) * z + 12))
    s.save(sys.argv[1])
