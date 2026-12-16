#!/bin/sh
# A PRIVATE wasm build of a subset of files (+ your stubs), for an agent / developer working on one module:
#   sh tools/private-build.sh <id> <file.c> [more .c …]      ->  build/private/<id>.wasm
# <id> must be unique to you (e.g. rp-ui-core). Headers are found in firmware/red-panel. Then e.g.
#   node sdk/tools/wasmtest.mjs build/private/<id>.wasm tests/scripts/<script>.json build/private/<id>-out
#   node sdk/tools/vibe-check.mjs build/private/<id>.wasm
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"; ID="${1:?id}"; shift
if [ -z "$ZIG" ]; then command -v zig >/dev/null 2>&1 && ZIG=zig || ZIG="$HERE/../bin/zig"; fi
export ZIG
SDK="$(cd "$HERE/sdk" && pwd -P)"
T="${TMPDIR:-/tmp}/rp-private-$ID-$$"; rm -rf "$T"; mkdir -p "$T/$ID/freestanding"; trap 'rm -rf "$T"' EXIT
for f in "$@"; do case "$f" in /*) ln -s "$f" "$T/$ID/";; *) ln -s "$HERE/$f" "$T/$ID/";; esac; done
for h in "$HERE"/firmware/red-panel/*.h; do ln -s "$h" "$T/$ID/freestanding/"; done
cp "$HERE/firmware/red-panel/firmware.json" "$T/$ID/"
(cd "$SDK" && sh tools/build.sh "$T/$ID" >/dev/null)
mkdir -p "$HERE/build/private"; cp "$SDK/build/$ID.wasm" "$HERE/build/private/"
echo "built build/private/$ID.wasm"
