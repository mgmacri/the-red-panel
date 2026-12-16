#!/bin/sh
# UI-SEQ's native test of the two pages (ASan / UBSan):  sh tests/stubs_uiseq/test.sh
set -e
cd "$(dirname "$0")/../.."
FW=firmware/red-panel; ST=tests/stubs_uiseq
FX=$ST/stub_fx_params.c; [ -f $FW/rp_fx_params.c ] && FX=$FW/rp_fx_params.c
ED=$ST/stub_edit.c; [ -f $FW/rp_edit.c ] && ED=$FW/rp_edit.c
sh tests/native/run.sh $ST/test_uiseq.c $FW/rp_ui_seq.c $FW/rp_ui_matrix.c $FW/rp_core.c $FW/rp_params.c $ED $FX \
  $ST/stub_seq.c $ST/stub_factory.c $ST/native_ui.c -I$ST
