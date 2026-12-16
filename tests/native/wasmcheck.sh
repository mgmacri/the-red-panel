#!/bin/sh
# Compile-only check of firmware files for the real target (wasm32-freestanding), into a private object dir:
#   sh tests/native/wasmcheck.sh firmware/red-panel/rp_lpg.c [more .c]
# Catches libc / math.h use and warnings. Does not link (the whole firmware links in tools/build.sh).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
ZIG="${ZIG:-$ROOT/../bin/zig}"
for f in "$@"; do
  O="build/wasmcheck/$(basename "$f" .c).o"; mkdir -p build/wasmcheck
  "$ZIG" cc -target wasm32-freestanding -O2 -ffast-math -fno-builtin-memset -matomics -mbulk-memory \
    -Isdk/sdk/include -Isdk/sdk/src -Ifirmware/red-panel -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Werror=implicit-function-declaration -c -o "$O" "$f"
  U=$("$ZIG" nm -u "$O" 2>/dev/null | awk '{print $NF}' | grep -E '^(sinf?|cosf?|tanf?|expf?|powf?|logf?|log2f?|sqrtf?|floorf?|ceilf?|fabsf?|fmodf?|roundf?|malloc|free|printf|rand)$' || true)
  [ -z "$U" ] || { echo "FORBIDDEN libc/libm symbols in $f: $U"; exit 1; }
  echo "ok $f"
done
