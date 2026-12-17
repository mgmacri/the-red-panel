#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – builds the content pipeline's host tool (tools/factory/rpfac.c) against the firmware's own store code:
#   sh tools/factory/build.sh            -> build/factory/rpfac
# FW=<folder> builds it against another copy of the firmware (the default is firmware/red-panel).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
[ -f tests/native/vd_native.c ] || sh tests/native/mkshim.sh >/dev/null
F="${FW:-firmware/red-panel}"; OUT="${RPFAC:-build/factory/rpfac}"; mkdir -p "$(dirname "$OUT")"
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-misleading-indentation -Wno-format-truncation -Isdk/sdk/include -I"$F" -Itools/factory \
  -o "$OUT" tools/factory/rpfac.c tools/factory/rp_ops.c "$F/rp_store.c" "$F/rp_edit.c" "$F/rp_core.c" "$F/rp_params.c" \
  "$F/rp_fx_params.c" "$F/rp_seq.c" "$F/rp_voice.c" "$F/rp_mod.c" "$F/rp_keys.c" "$F/rp_osc.c" "$F/rp_lpg.c" \
  tests/native/vd_native.c -lm
