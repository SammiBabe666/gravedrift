#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Nola Drift
# The package of a release tag vN.M (N = ND_EDITION in core.h): build/gravedrift-N.M.fwsc. The same Python and packages
# as build.yml. Run by release.yml:  bash tools/nd_release.sh v2.0
set -euo pipefail
cd "$(dirname "$0")/.."
VER="${1#v}"
ED=$(sed -n 's/^#define ND_EDITION "\([0-9]*\)".*/\1/p' firmware/src/core.h)
[[ "$VER" =~ ^${ED}\.[0-9]+$ ]] || { echo "nd_release: tag v$VER, but core.h says edition $ED"; exit 1; }
if [ "${2:-}" = check ]; then echo "v$VER ok"; exit 0; fi
python3 -m pip install -q uv
uv venv -q --python 3.14 build/venv-release
uv pip install -q --python build/venv-release/bin/python pillow==12.3.0 fonttools==4.61.1 numpy==2.5.3
export PATH="$PWD/build/venv-release/bin:$PATH"
FELUCCA_SPARE_MIN=2048 sh build.sh --release 1.4.1
cp build/felucca-1.4.1.fwsc "build/gravedrift-$VER.fwsc"
