#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – the art guard (CLAUDE.md rule 1, ADR 0027). tools/test.sh runs it beside the content guard; it can
# also run alone:   sh tools/art/guard.sh          exit 0 = clean; every finding is printed with its file and line
# 1. No art in C: the blitter (rp_mascot.c) draws no shapes and holds no colours, coordinates or pixel tables; no
#    firmware source defines a picture (only the generated build/gen/rp_art_data.c does); the old drawing is gone.
# 2. Tests use their own pictures (tests/fixtures/art): only test_art_shipped.c links the shipped table; no test reads
#    data/art.
# 3. The generated file is not committed (build/ is ignored).
# 4. The data builds, twice to the same bytes; the mouth opens monotonically; the generated table and
#    firmware/red-panel/icon.png are what the data gives (art.py check).
# FW=<folder> checks another copy of the firmware (the default is firmware/red-panel).
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
F="${FW:-firmware/red-panel}"
BAD=0
finding() { echo "  GUARD $1"; BAD=$((BAD + 1)); }
strip_comments() {
  python3 -c 'import re,sys; s=open(sys.argv[1]).read(); s=re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S); sys.stdout.write(re.sub(r"//[^\n]*", "", s))' "$1"
}
rule() {   # rule <file> <regex> <what it means>
  [ -f "$1" ] || { finding "$1 is missing"; return; }
  OUT=$(strip_comments "$1" | grep -nE "$2") && { echo "$OUT" | sed "s|^|    $1:|"; finding "$1: $3"; }
}

echo "== art guard: no art in C"
M="$F/rp_mascot.c"
rule "$M" '\bvg_(circle|tri|line|round|rect|rect_a|frame|text|clear)[[:space:]]*\(' "draws shapes (the mascot is pixels from data/art, ADR 0027)"
rule "$M" '0x[0-9A-Fa-f]{6}\b' "holds a colour (colours live in data/art/possum/art.txt)"
rule "$M" '[0-9]+\.[0-9]+f?\b' "holds a coordinate or a proportion (drawings live in data/art)"
rule "$M" 'static[[:space:]]+const|\[[^]]*\][[:space:]]*=[[:space:]]*\{' "holds a table (pictures are generated into build/gen/rp_art_data.c)"
for X in "$F"/*.c "$F"/*.h; do
  rule "$X" '\brp_art(_size)?[[:space:]]+[A-Za-z_0-9]+(\[[^]]*\])?[[:space:]]*=' "defines a picture (only the generated table may)"
  rule "$X" 'POSSUM-(BEGIN|END)|\bPOS_(GREY|EAR|PINK|ROSE|MAW)' "holds the old drawing of the mascot"
done

echo "== art guard: tests use their own pictures"
for X in $(grep -rlF 'build/gen/rp_art_data.c' tests 2>/dev/null); do
  case "$X" in tests/stubs_art/test_art_shipped.c|tests/native/run.sh) ;;
    tests/stubs_uiseq/build.sh) ;;     # a private build of the whole UI that shows the real mascot, not a test
    *) finding "$X: links the shipped pictures (tests use tests/fixtures/art)" ;; esac
done
for X in $(grep -rlF 'data/art' tests --include='*.c' --include='*.sh' --include='*.json' --include='*.py' 2>/dev/null); do
  strip_comments "$X" 2>/dev/null | grep -qF 'data/art' && finding "$X: a test reads data/art"
done

echo "== art guard: the generated file is not committed"
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  git check-ignore -q build/gen/rp_art_data.c || finding "build/gen/rp_art_data.c is not ignored by .gitignore"
  T=$(git ls-files build | head -n 5)
  [ -z "$T" ] || { echo "$T" | sed 's/^/    /'; finding "files under build/ are tracked by git"; }
else
  echo "  (not a git checkout: skipped)"
fi

echo "== art guard: the data builds, the frames, the table and the icon are what it gives"
python3 tools/art/art.py build >/dev/null || finding "data/art does not build"
python3 tools/art/art.py check || finding "art.py check failed"

if [ "$BAD" -gt 0 ]; then echo "ART GUARD: $BAD finding(s)"; exit 1; fi
echo "ART GUARD: clean"
