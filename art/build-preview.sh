#!/bin/sh
# Builds the private mascot test firmware (tests/stubs_art/main.c + the shipped pictures), renders its sheets and the
# art tool's own sweep and the owner's previews (art/previews.py) into art/preview/, and measures the draw cost
# (tests/scripts/art-bench*.json).
set -e
cd "$(dirname "$0")/.."
python3 tools/art/art.py build
sh tools/private-build.sh rp-art firmware/red-panel/rp_mascot.c build/gen/rp_art_data.c tests/stubs_art/main.c
rm -rf build/private/rp-art-out; mkdir -p build/private/rp-art-out art/preview
node sdk/tools/wasmtest.mjs build/private/rp-art.wasm tests/scripts/art-sheet.json build/private/rp-art-out > /dev/null
cp build/private/rp-art-out/sheet.png art/preview/mascot-sheet.png
cp build/private/rp-art-out/boxes.png art/preview/mascot-boxes.png
cp build/private/rp-art-out/sizes.png art/preview/mascot-sizes.png
python3 tools/art/art.py preview art/preview
# the owner's previews: before and after, real screens of the firmware (needs build/red-panel.wasm: sh tools/build.sh)
python3 art/previews.py art/preview
for b in art-bench art-bench-32; do
  printf '%s: ' "$b"; node sdk/tools/wasmtest.mjs build/private/rp-art.wasm tests/scripts/$b.json build/private/rp-art-out | tail -n 1
done
