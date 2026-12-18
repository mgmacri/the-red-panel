#!/bin/sh
# The mascot's native tests (tools/test.sh runs them too):
#   the blitter on the test pictures (tests/fixtures/art) and the shipped pictures in their box (data/art/possum).
set -e
cd "$(dirname "$0")/.."
sh tests/native/run.sh tests/stubs_art/test_art.c firmware/red-panel/rp_mascot.c
sh tests/native/run.sh tests/stubs_art/test_art_shipped.c firmware/red-panel/rp_mascot.c build/gen/rp_art_data.c
