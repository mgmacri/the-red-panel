#!/bin/sh
# quick experiment: OVR / ROUTES as in render.c, then a trace.   sh tools/render/try.sh <idx> [note] [vel] [hold] [total]
exec python3 "$(dirname "$0")/analyse.py" trace "$@"
