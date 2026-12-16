#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL: build, check, play.   tools/build.sh [check|emu]
#   sdk/   the VIBE FM SDK (a clone or a link): git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk sdk
#   ZIG    Zig 0.13.0 (default: `zig` on the PATH, or ../bin/zig – e.g. `pip install ziglang==0.13.0` + a wrapper)
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
[ -d "$HERE/sdk/tools" ] || { echo "sdk/ missing: git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk sdk"; exit 1; }
if [ -z "$ZIG" ]; then command -v zig >/dev/null 2>&1 && ZIG=zig || ZIG="$HERE/../bin/zig"; fi
export ZIG
SDK="$(cd "$HERE/sdk" && pwd -P)"
LINK="${TMPDIR:-/tmp}/red-panel-build-$$"; mkdir -p "$LINK"; trap 'rm -rf "$LINK"' EXIT
ln -sfn "$HERE/firmware/red-panel" "$LINK/red-panel"
(cd "$SDK" && sh tools/build.sh "$LINK/red-panel")
mkdir -p "$HERE/build"
cp "$SDK/build/red-panel.wasm" "$SDK/build/red-panel.zip" "$HERE/build/"
for x in json png; do [ -f "$SDK/build/red-panel.$x" ] && cp "$SDK/build/red-panel.$x" "$HERE/build/"; done
if [ "${1:-}" = check ] || [ "${1:-}" = emu ]; then node "$SDK/tools/vibe-check.mjs" "$HERE/build/red-panel.wasm"; fi
if [ "${1:-}" = emu ]; then cd "$SDK" && exec python3 tools/emulator.py; fi
exit 0
