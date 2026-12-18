#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL: build, check, play.   tools/build.sh [check|emu]
#   sdk/   the VIBE FM SDK (a clone or a link): git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk sdk
#   ZIG    Zig 0.13.0 (default: `zig` on the PATH, or ../bin/zig – e.g. `pip install ziglang==0.13.0` + a wrapper)
#   python3 and a host C compiler (cc), for the factory content (tools/factory, ADR 0026) and the mascot (tools/art, ADR 0027)
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
[ -d "$HERE/sdk/tools" ] || { echo "sdk/ missing: git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk sdk"; exit 1; }
if [ -z "$ZIG" ]; then command -v zig >/dev/null 2>&1 && ZIG=zig || ZIG="$HERE/../bin/zig"; fi
export ZIG
SDK="$(cd "$HERE/sdk" && pwd -P)"
# the factory content: data/factory/*.txt -> the firmware's own store files -> build/gen/rp_factory_data.c (ADR 0026,
# docs/CONTENT.md). Needs Python 3 and a host C compiler (cc). Does nothing when nothing changed.
python3 "$HERE/tools/factory/factory.py" build
# the mascot: data/art/possum/ -> frames of palette pixels -> build/gen/rp_art_data.c (ADR 0027). Python 3 only.
python3 "$HERE/tools/art/art.py" build
# the SDK builds every .c of ONE folder: a folder of links to the firmware's files plus the generated table
LINK="${TMPDIR:-/tmp}/red-panel-build-$$"; mkdir -p "$LINK/red-panel"; trap 'rm -rf "$LINK"' EXIT
for f in "$HERE"/firmware/red-panel/*; do ln -s "$f" "$LINK/red-panel/"; done
ln -s "$HERE/build/gen/rp_factory_data.c" "$LINK/red-panel/rp_factory_data.c"
ln -s "$HERE/build/gen/rp_art_data.c" "$LINK/red-panel/rp_art_data.c"
(cd "$SDK" && sh tools/build.sh "$LINK/red-panel")
mkdir -p "$HERE/build"
cp "$SDK/build/red-panel.wasm" "$SDK/build/red-panel.zip" "$HERE/build/"
for x in json png; do [ -f "$SDK/build/red-panel.$x" ] && cp "$SDK/build/red-panel.$x" "$HERE/build/"; done
if [ "${1:-}" = check ] || [ "${1:-}" = emu ]; then node "$SDK/tools/vibe-check.mjs" "$HERE/build/red-panel.wasm"; fi
if [ "${1:-}" = emu ]; then cd "$SDK" && exec python3 tools/emulator.py; fi
exit 0
