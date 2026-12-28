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


def sub(s, a, b):
    if s.count(a) != 1:
        raise SystemExit(f"nd_site: {s.count(a)} x {a[:60]!r}, not 1")
    return s.replace(a, b)


def main(pkg, version, out):
    out = Path(out)
    make_site.main(pkg, version, out)
    core = (ROOT / "firmware/src/core.h").read_text(encoding="utf-8")
    ed = re.search(r'#define ND_EDITION "(\w+)"', core)[1] + re.search(r'#define ND_VERSION ND_EDITION "([.\d]+)"', core)[1]
    (out / "CNAME").unlink()
    shutil.rmtree(out / "firmwares")
    (out / ".nojekyll").write_text("")

    p = out / "webapp/installer/index.html"
    s = p.read_text(encoding="utf-8")
    s = sub(s, "/*ED*/", ed)
    p.write_text(s, encoding="utf-8")
    shutil.copytree(ROOT / "assets/nola-drift/web", p.parent / "nd", dirs_exist_ok=True)   # its logo, type and sigils

    p = out / "webapp/editor/index.html"                # the sample slots are the patterns' now
    s = p.read_text(encoding="utf-8")
    p.write_text(sub(s, "</head>", '<style>[data-tab="samples"]{display:none!important}</style>\n</head>'), encoding="utf-8")

    p = out / "webapp/emu/index.html"
    s = p.read_text(encoding="utf-8")
    p.write_text(sub(s, '<div class="stage">', '<nav class="calls"><a class="slab" href="../installer/">Install on your FM-1</a></nav>\n'
                     '<div class="stage">'), encoding="utf-8")
    if (ROOT / "web/test/index.html").exists():         # the next edition's test installer: no firmware in it, not linked
        shutil.copytree(ROOT / "web/test", out / "webapp/test", dirs_exist_ok=True)
    print(f"nd site: {out}, edition {ed}")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
