#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds tools/render/m606.c (the renderer + the MOTM-FULL / 606-kit overlay, notes/motm-full.md): build/render/m606
# M606_BIN=path builds it elsewhere (a search can keep running on the old binary).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
[ -f tests/native/vd_native.c ] || sh tests/native/mkshim.sh >/dev/null
python3 tools/factory/factory.py build          # the factory content: data/factory -> build/gen/rp_factory_data.c (ADR 0026)
F=firmware/red-panel; mkdir -p build/render
${CC:-cc} ${XCFLAGS:-} -std=c11 -O2 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function \
  -Wno-misleading-indentation -Isdk/sdk/include -I$F -Itools/render -o ${M606_BIN:-build/render/m606} \
  tools/render/m606.c $F/rp_voice.c $F/rp_mod.c $F/rp_keys.c $F/rp_params.c $F/rp_core.c $F/rp_osc.c \
  $F/rp_lpg.c $F/rp_seq.c $F/rp_edit.c $F/rp_spring.c $F/rp_comp.c $F/rp_fx_params.c $F/rp_store.c build/gen/rp_factory_data.c tests/native/host_weak.c tests/native/vd_native.c -lm
