#!/bin/sh
# The mascot's native contract test (box, budget, continuity). The same as
#   sh tests/native/run.sh tests/stubs_art/test_art.c firmware/red-panel/rp_mascot.c
# but falls back to gcc where the host clang has no sanitizer runtime.
set -e
cd "$(dirname "$0")/.."
sh tests/native/run.sh tests/stubs_art/test_art.c firmware/red-panel/rp_mascot.c 2>/dev/null && exit 0
mkdir -p build/native
gcc -std=c11 -O2 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-misleading-indentation -fsanitize=address,undefined \
  -Isdk/sdk/include -Ifirmware/red-panel -Itests/native -o build/native/test_art \
  tests/stubs_art/test_art.c firmware/red-panel/rp_mascot.c tests/native/vd_native.c -lm
build/native/test_art
