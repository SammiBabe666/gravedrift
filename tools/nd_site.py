#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Nola Drift
"""The Nola Drift edition's site, from web/make_site.py's: the installer, the web editor and the browser FM-1.

  tools/nd_site.py build/felucca-X.Y.Z.fwsc gbX.Y.Z OUT_DIR

make_site.py makes the pages; this takes out what is GHOULBOX's own (its domain, its firmware directory) and says on
each page which edition it is. The words changed here must be there: a missing one stops the build."""
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "web"))
import make_site  # noqa: E402

REPO = "https://github.com/SammiBabe666/Ghoulbox-Nola-Drift-edition-expanded-pattens-"


def sub(s, a, b):
    if s.count(a) != 1:
        raise SystemExit(f"nd_site: {s.count(a)} x {a[:60]!r}, not 1")
    return s.replace(a, b)


def text(s, key, value):
    """the English string `key` of the installer page (the last one: the Japanese comes first)"""
    m = list(re.finditer(r'\b%s: "((?:[^"\\]|\\.)*)"' % key, s))
    if not m:
        raise SystemExit(f"nd_site: no text {key}")
    return s[:m[-1].start(1)] + value + s[m[-1].end(1):]


def main(pkg, version, out):
    out = Path(out)
    make_site.main(pkg, version, out)
    ed = re.search(r'#define ND_EDITION "(\w+)"', (ROOT / "firmware/src/core.h").read_text(encoding="utf-8"))[1]
    (out / "CNAME").unlink()
    shutil.rmtree(out / "firmwares")
    (out / ".nojekyll").write_text("")

    p = out / "webapp/installer/index.html"
    s = p.read_text(encoding="utf-8")
    s = sub(s, "<title>GHOULBOX</title>", "<title>Install GHOULBOX: Nola Drift edition</title>")
    s = sub(s, '<img class="logo" src="../art/logo.png" alt="GHOULBOX">',
            '<img class="logo" src="../art/logo.png" alt="GHOULBOX">\n'
            '    <img src="../art/nola.png" alt="Nola Drift edition" style="height:84px;width:auto">')
    s = sub(s, 'let lang = (navigator.language || "en").toLowerCase().startsWith("ja") ? "ja" : "en";', 'let lang = "en";')
    s = sub(s, '<button class="lang" id="lang">', '<button class="lang" id="lang" hidden>')
    s = sub(s, '<p><a href="../../firmwares/" data-t="allfw"></a></p>', '<p><a href="https://ghoulbox.messy.quest/webapp/installer/">'
            "Go back to the original GHOULBOX (its own installer)</a></p>")
    s = text(s, "tagline", f"Install GHOULBOX {{v}}, Nola Drift edition {ed}")
    s = text(s, "beta", "EXPERIMENTAL: this edition passes its tests on a computer, but has not been confirmed on a real FM-1 yet. "
             "It uses the space of the three user sample slots (USR1 to USR3): samples you uploaded there are lost once you save "
             "patterns. The web editor's backup does not hold the 64 patterns. The authors accept no responsibility if your FM-1 is "
             "damaged or misbehaves because of this custom firmware. Use it at your own risk.")
    s = text(s, "support", "Support GHOULBOX's author on Ko-fi")
    s = sub(s, '<p class="small">GHOULBOX by Jason Persinger:', f'<p class="small">Unofficial Nola Drift edition (64 pattern banks): '
            f'<a href="{REPO}">source</a>, <a href="{REPO}/issues">problems with this edition</a>. Please don\'t report them to '
            "GHOULBOX.<br>\n    GHOULBOX by Jason Persinger:")
    p.write_text(s, encoding="utf-8")

    p = out / "webapp/editor/index.html"                # the sample slots are the patterns' now
    s = p.read_text(encoding="utf-8")
    p.write_text(sub(s, "</head>", '<style>[data-tab="samples"]{display:none!important}</style>\n</head>'), encoding="utf-8")

    p = out / "webapp/emu/index.html"
    s = p.read_text(encoding="utf-8")
    p.write_text(sub(s, '<div class="stage">', '<nav class="calls"><a class="slab" href="../installer/">Install on your FM-1</a></nav>\n'
                     '<div class="stage">'), encoding="utf-8")
    print(f"nd site: {out}, edition {ed}")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
