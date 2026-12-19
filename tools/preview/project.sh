#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – the PROJECT screens for the owner (ADR 0028): every new screen as the real firmware draws it, on the
# factory project (what a fresh instrument shows), plus one captioned contact sheet.
#   sh tools/preview/project.sh [firmware.wasm]      -> build/preview/project/*.png, build/preview/project/project-flows.png
# The same tour runs in tools/test.sh from the TEST project (tests/scripts/project-tour.json); the manual's pictures come
# from here (docs/manual-shots/copy.sh).
set -e
cd "$(dirname "$0")/../.."
WASM="${1:-build/red-panel.wasm}"
OUT=build/preview/project
python3 tools/preview/project_tour.py script tests/scripts/project-tour.json
rm -rf "$OUT" && mkdir -p "$OUT"
node sdk/tools/wasmtest.mjs "$WASM" tests/scripts/project-tour.json "$OUT" > "$OUT/result.json"
rm -f "$OUT/audio.wav"
python3 tools/preview/project_tour.py sheet "$OUT" "$OUT/project-flows.png"
echo "wrote $OUT ($(ls "$OUT"/p*.png | wc -l) screens) and $OUT/project-flows.png"
