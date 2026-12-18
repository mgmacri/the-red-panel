#!/bin/sh
# UI-SEQ's private build:  sh tests/stubs_uiseq/build.sh [stub]   ->  build/private/rp-ui-seq.wasm (stub: rp-ui-seq-stub.wasm)
#   (default) every real module that exists in firmware/red-panel + a stub only for what is still missing
#   stub      the two pages + the real UI core against the toy engine in this folder (stub_main / _seq / _edit / _factory):
#             a fixed project that shows every state the pages can draw, independent of the other modules
set -e
cd "$(dirname "$0")/../.."
FW=firmware/red-panel; ST=tests/stubs_uiseq
have() { [ -f "$FW/$1" ]; }
if [ "$1" = stub ]; then
  F="$FW/rp_ui_seq.c $FW/rp_ui_matrix.c $FW/rp_core.c $FW/rp_ui.c $FW/rp_params.c $FW/rp_mascot.c"
  F="$F $ST/stub_main.c $ST/stub_seq.c $ST/stub_edit.c $ST/stub_factory.c"
  have rp_fx_params.c && F="$F $FW/rp_fx_params.c" || F="$F $ST/stub_fx_params.c"
else
  F="$(ls $FW/*.c)"
  have rp_comp.c || F="$F $ST/stub_comp.c"
fi
have rp_ui_pages.c && { [ "$1" = stub ] && F="$F $FW/rp_ui_pages.c"; true; } || F="$F $ST/stub_pages.c"
# the mascot's pictures are generated (ADR 0027): rp_mascot.c needs the table beside it
case " $F " in *rp_mascot.c*) python3 tools/art/art.py build >/dev/null; F="$F build/gen/rp_art_data.c" ;; esac
sh tools/private-build.sh "rp-ui-seq${1:+-$1}" $F
