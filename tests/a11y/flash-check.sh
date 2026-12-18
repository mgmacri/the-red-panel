#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – nothing may flash faster than 2 Hz (review R02, SRS NFR-A11Y-003 / -010).
#   sh tests/a11y/flash-check.sh [firmware.wasm] [interval_ms]      (default build/red-panel.wasm, 50 ms)
# Runs the factory demo (a fresh project's PLAY: MOTM FULL) on the PLAY page for 8 s twice in the wasm host – MOTION FULL (the default) and MOTION CALM
# (F3) – with a screenshot every interval_ms, then counts bright <-> dark cycles of the possum, its mouth, the vactrol
# lamp, the header's possum and its mouth (tests/a11y/flash_check.py). Exit 1 if any region exceeds its limit.
set -e
cd "$(dirname "$0")/../.."
WASM="${1:-build/red-panel.wasm}"; IV="${2:-50}"
OUT=build/a11y; rc=0
python3 tests/a11y/flash_check.py model || rc=1        # the helper's bound, on hostile inputs and frame rates
for mode in full calm; do
  rm -rf "$OUT/$mode"; mkdir -p "$OUT/$mode"
  python3 tests/a11y/flash_check.py script "$OUT/flash-$mode.json" "$mode" 8 "$IV"
  node sdk/tools/wasmtest.mjs "$WASM" "$OUT/flash-$mode.json" "$OUT/$mode" > "$OUT/$mode.log"
  python3 tests/a11y/flash_check.py check "$OUT/$mode" "$mode" "$IV" || rc=1
done
[ $rc = 0 ] && echo "PASSED flash check" || echo "FAILED flash check"
exit $rc
