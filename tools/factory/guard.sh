#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – the content guard (CLAUDE.md rule 1, ADR 0026). tools/test.sh runs it; it can also run alone:
#   sh tools/factory/guard.sh          exit 0 = clean; every finding is printed with its file and line
# 1. No content in C: rp_factory.c and rp_core.c build no content and set no values; the empty pattern
#    (rp_pattern_init) takes its values from data; no firmware file holds the name of a factory sound.
#    Physics and protocol constants elsewhere are not touched by these rules (they are named and explained in place).
# 2. Tests read their own fixtures: only test_content and test_factory link the factory's table; only play.json and
#    the export test run on the factory project (CLAUDE.md rule 1).
# 3. The generated file is not committed (nothing under build/ is tracked by git).
# 4. The data builds, and rebuilds to the same bytes (factory.py check).
# FW=<folder> checks another copy of the firmware (the default is firmware/red-panel).
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
F="${FW:-firmware/red-panel}"
BAD=0
finding() { echo "  GUARD $1"; BAD=$((BAD + 1)); }
# the code of a C file without its comments and string-free of nothing else; line numbers are kept
strip_comments() {
  python3 -c 'import re,sys; s=open(sys.argv[1]).read(); s=re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), s, flags=re.S); sys.stdout.write(re.sub(r"//[^\n]*", "", s))' "$1"
}
code_grep() { strip_comments "$1" | grep -nE "$2"; }
rule() {   # rule <file> <regex> <what it means>
  [ -f "$1" ] || { finding "$1 is missing"; return; }
  OUT=$(code_grep "$1" "$2") && { echo "$OUT" | sed "s|^|    $1:|"; finding "$1: $3"; }
}

echo "== content guard: no content in C"
rule "$F/rp_factory.c" '\b(trig|lock|tracks_clear|motm|motm_full|mf_drums|song)[[:space:]]*\(' "builds content (builder calls)"
rule "$F/rp_factory.c" 'static const|\[[^]]*\][[:space:]]*=[[:space:]]*\{' "holds a table (content belongs in data/factory)"
rule "$F/rp_factory.c" '[0-9]+\.[0-9]*f?\b|"[A-Z0-9][A-Z0-9 ]{2,}"' "holds a value or a name (it belongs in data/factory)"
rule "$F/rp_factory.c" 'RP_ST_|RP_C_|RP_SRC_|RP_DST_|RP_ARP_|RP_MIDI_|RP_MOTION_|\[RP_[A-Z0-9_]+\][[:space:]]*=' "sets steps, routes or parameters"
rule "$F/rp_factory.c" '(->|\.)(bpm|length|swing|scale|per_track|repeats|flags|note|vel)[[:space:]]*=[[:space:]]*[-0-9]' "sets a value in code"
for X in "$F/rp_factory.c" "$F/rp_core.c"; do
  rule "$X" '\bRP\.(bpm|song|song_len|song_loop|song_mode|tempo_per_pattern|mute|solo|metronome|fx|keys|view)([.][a-z_]+|\[[^]]*\])*[[:space:]]*=[^=]' "sets a project setting (it belongs in data/factory/project.txt)"
done
# the empty pattern: rp_pattern_init() may clear and free lanes, nothing else
INIT=$(strip_comments "$F/rp_edit.c" | awk '/^void rp_pattern_init\(/ { on = 1 } on { print } on && /^}/ { exit }')
[ -n "$INIT" ] || finding "$F/rp_edit.c: rp_pattern_init() not found"
echo "$INIT" | grep -nE '(->|\.)[a-z_]+(\[[^]]*\])*[[:space:]]*=[[:space:]]*[-0-9]|rp_factory_kit' >/dev/null &&
  finding "$F/rp_edit.c: rp_pattern_init() sets values in code (they belong in data/factory/blank.txt)"
# no factory sound's name in any firmware source (the names are the library's keys: they live in sounds.txt only)
if [ -f data/factory/sounds.txt ]; then
  sed -n 's/^[[:space:]]*sound[[:space:]]\{1,\}\(.*[^[:space:]]\)[[:space:]]*$/\1/p' data/factory/sounds.txt | while IFS= read -r N; do
    for X in "$F"/*.c "$F"/*.h; do
      grep -nF "\"$N\"" "$X" >/dev/null && echo "$X: \"$N\""
    done
  done > "${TMPDIR:-/tmp}/rp-guard-names.$$"
  if [ -s "${TMPDIR:-/tmp}/rp-guard-names.$$" ]; then sed 's/^/    /' "${TMPDIR:-/tmp}/rp-guard-names.$$"; finding "a factory sound's name is in firmware code"; fi
  rm -f "${TMPDIR:-/tmp}/rp-guard-names.$$"
else
  finding "data/factory/sounds.txt is missing"
fi

echo "== content guard: tests read their own fixtures"
# only the tests OF the factory content may read it (CLAUDE.md rule 1): test_content.c and test_factory.c link the
# factory's table; a script reads the factory project only when it says "factory": true (play.json, the export test)
for X in $(grep -rlF 'build/gen/rp_factory_data.c' tests 2>/dev/null); do
  case "$X" in tests/native/test_content.c|tests/native/test_factory.c|tests/native/run.sh) ;;
    *) finding "$X: links the factory's own data (tests use tests/fixtures/factory)" ;; esac
done
for X in $(grep -rlE '"factory"[[:space:]]*:[[:space:]]*true' tests 2>/dev/null); do
  case "$X" in tests/scripts/play.json|tests/content/edit-and-save.json) ;;
    *) finding "$X: runs on the factory project (only the tests of the factory content may; tests/fixtures/project)" ;; esac
done
grep -rlF 'data/factory' tests --include='*.c' --include='*.sh' --include='*.json' 2>/dev/null | while IFS= read -r X; do
  strip_comments "$X" 2>/dev/null | grep -qF 'data/factory' && echo "$X"
done > "${TMPDIR:-/tmp}/rp-guard-tests.$$"
if [ -s "${TMPDIR:-/tmp}/rp-guard-tests.$$" ]; then sed 's/^/    /' "${TMPDIR:-/tmp}/rp-guard-tests.$$"; finding "a test reads data/factory"; fi
rm -f "${TMPDIR:-/tmp}/rp-guard-tests.$$"

echo "== content guard: the generated file is not committed"
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  T=$(git ls-files build | head -n 5)
  [ -z "$T" ] || { echo "$T" | sed 's/^/    /'; finding "files under build/ are tracked by git (generated files are never committed)"; }
  git check-ignore -q build/gen/rp_factory_data.c || finding "build/gen/rp_factory_data.c is not ignored by .gitignore"
else
  echo "  (not a git checkout: skipped)"
fi

echo "== content guard: the data rebuilds to the same bytes"
python3 tools/factory/factory.py build >/dev/null || finding "data/factory does not build"
python3 tools/factory/factory.py check || finding "factory.py check failed"

if [ "$BAD" -gt 0 ]; then echo "CONTENT GUARD: $BAD finding(s)"; exit 1; fi
echo "CONTENT GUARD: clean"
