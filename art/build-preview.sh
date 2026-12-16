#!/bin/sh
# Builds the private mascot test firmware, renders the preview sheets and copies them to art/preview/.
set -e
cd "$(dirname "$0")/.."
sh tools/private-build.sh rp-art firmware/red-panel/rp_mascot.c tests/stubs_art/main.c
mkdir -p build/private/rp-art-out art/preview
node sdk/tools/wasmtest.mjs build/private/rp-art.wasm tests/scripts/art-sheet.json build/private/rp-art-out
cp build/private/rp-art-out/sheet.png build/private/rp-art-out/sheet-dark.png build/private/rp-art-out/context.png \
   build/private/rp-art-out/sweep.png build/private/rp-art-out/boxes.png art/preview/
