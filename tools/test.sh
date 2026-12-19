#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL: every test there is, in one go. Non-zero exit when anything fails.
#
#   sh tools/test.sh                 1. native unit tests (ASan/UBSan): tests/native/test_*.c AND tests/stubs_*/test_*.c
#                                    (UI-SEQ's page test, ART's mascot test)   2. warning check for the real target
#                                    (with the generated factory table and pictures)   3. the content guard
#                                    (tools/factory/guard.sh) and the art guard (tools/art/guard.sh, ADR 0027)
#                                    4. the content export (a project the firmware saved -> text -> the same bytes)
#                                    5. tools/build.sh check (build + vibe-check)   6. every tests/scripts/*.json
#   sh tools/test.sh --skeleton      the same against PLATFORM's skeleton (main / core / store / daw + tests/stubs),
#                                    for when the other modules do not link yet
#   sh tools/test.sh --native        step 1 only
#   sh tools/test.sh --gen-torture [seed]    rewrite tests/scripts/torture.json (dense random events, reproducible)
#
# ADDING A NATIVE TEST: nothing to do if the test's header comment holds its command on one line, as ARCHITECTURE.md asks:
#     *   sh tests/native/run.sh tests/native/test_x.c firmware/red-panel/rp_x.c [more .c]
# (a trailing backslash continues it on the next comment line). If it needs something else, add ONE line to
# native_table below – the table wins over the header.
# SCRIPTS: any tests/scripts/<name>.json runs, from the test project tests/fixtures/project (loaded as a saved project;
# "factory": true in a script runs it on the factory project instead); an optional "expect" in it is checked:
#     "expect": { "min_rms": 0.002, "shots": ["boot"], "distinct_shots": 5 }
# Always checked: no NaN, peak <= 1.0, no crash.
set -u
HERE="$(cd "$(dirname "$0")/.." && pwd)"; cd "$HERE"
MODE="${1:-full}"
if [ -z "${ZIG:-}" ]; then command -v zig >/dev/null 2>&1 && ZIG=zig || ZIG="$HERE/../bin/zig"; fi
export ZIG
FAILED=""; PASSED=0; NFAILED=0; SUMMARY=""; P0=0; F0=0
ok()   { PASSED=$((PASSED + 1)); echo "  ok    $1"; }
bad()  { NFAILED=$((NFAILED + 1)); FAILED="$FAILED
  - $1"; echo "  FAIL  $1"; }
begin() { P0=$PASSED; F0=$NFAILED; }
tally() { p=$((PASSED - P0)); f=$((NFAILED - F0)); SUMMARY="$SUMMARY
  $(printf '%-30s %3d / %-3d passed' "$1" "$p" "$((p + f))")$([ "$f" -gt 0 ] && echo "   ($f failed)")"; }
LOG="$HERE/build/test-logs"; mkdir -p "$LOG"

# ---- the table: test file | the other files it is built with -------------------------------------------------------
native_table() {
  cat <<'EOF'
tests/native/test_store.c | firmware/red-panel/rp_store.c firmware/red-panel/rp_core.c tests/stubs/stub_params.c tests/stubs/stub_factory.c
tests/stubs_uiseq/test_uiseq.c | firmware/red-panel/rp_ui_seq.c firmware/red-panel/rp_ui_matrix.c firmware/red-panel/rp_core.c firmware/red-panel/rp_params.c firmware/red-panel/rp_edit.c firmware/red-panel/rp_fx_params.c tests/stubs_uiseq/stub_seq.c tests/stubs_uiseq/stub_factory.c tests/stubs_uiseq/native_ui.c tests/stubs_uiseq/stub_proj.c -Itests/stubs_uiseq
EOF
}

# the command documented in a test's header comment (see above), or nothing
header_cmd() {
  awk 'NR > 40 { exit }
       /sh tests\/native\/run\.sh/ { on = 1 }
       on { l = $0; sub(/^.*sh tests\/native\/run\.sh/, "sh tests/native/run.sh", l); if (n++) sub(/^[ \t\/*]+/, "", l)
            more = (l ~ /\\[ \t]*$/); sub(/[ \t]*\\[ \t]*$/, "", l); sub(/[ \t]*\*\/[ \t]*$/, "", l); printf "%s ", l; if (!more) exit }' "$1"
}

run_native() {
  echo "== native unit tests"
  begin
  for T in tests/native/test_*.c tests/stubs_*/test_*.c; do
    [ -f "$T" ] || continue
    N=$(basename "$T" .c)
    REST=$(native_table | awk -F'|' -v t="$T" '{ k = $1; gsub(/[ \t]/, "", k); if (k == t) { print $2; exit } }')
    if [ -n "$REST" ]; then CMD="sh tests/native/run.sh $T $REST"; else CMD=$(header_cmd "$T"); fi
    case "$CMD" in
      "sh tests/native/run.sh $T"*) ;;
      *) bad "$N: no command (document it in the test's header or add a line to native_table in tools/test.sh)"; continue ;;
    esac
    # only plain file lists are run from a header: no shell syntax
    if printf '%s' "$CMD" | grep -q '[^A-Za-z0-9_./ -]'; then bad "$N: its documented command is not a plain file list"; continue; fi
    if $CMD > "$LOG/$N.log" 2>&1 && grep -q '^PASS' "$LOG/$N.log" && ! grep -q '^FAIL' "$LOG/$N.log"; then ok "$N"
    else bad "$N (build/test-logs/$N.log)"; tail -n 15 "$LOG/$N.log" | sed 's/^/        /'; fi
  done
  tally "native unit tests"
}

run_warnings() {
  echo "== the real target: no warnings, no libc"
  begin
  if sh tests/native/wasmcheck.sh "$@" > "$LOG/wasmcheck.log" 2>&1 && ! grep -q 'warning:' "$LOG/wasmcheck.log"; then ok "wasm32 compile, $# files"
  else bad "wasm32 compile has warnings or errors (build/test-logs/wasmcheck.log)"; grep -E 'warning:|error:|FORBIDDEN' "$LOG/wasmcheck.log" | head -n 20 | sed 's/^/        /'; fi
  tally "wasm32 warning check"
}

run_guard() {
  echo "== content guard: no content in C, the data rebuilds to the same bytes (ADR 0026)"
  begin
  if sh tools/factory/guard.sh > "$LOG/guard.log" 2>&1; then ok "content guard: $(tail -n 1 "$LOG/guard.log")"
  else bad "content guard (build/test-logs/guard.log)"; grep -vE '^  ok' "$LOG/guard.log" | head -n 20 | sed 's/^/        /'; fi
  if sh tools/art/guard.sh > "$LOG/art-guard.log" 2>&1; then ok "art guard: $(tail -n 1 "$LOG/art-guard.log")"
  else bad "art guard (build/test-logs/art-guard.log)"; grep -vE '^ok ' "$LOG/art-guard.log" | head -n 20 | sed 's/^/        /'; fi
  tally "content and art guards"
}

# a project MADE ON THE INSTRUMENT becomes data: the wasm edits the factory project through the DAW parameters and saves
# it into a store folder; factory.py exports that to text and builds the text again: every saved file, byte for byte
run_export() {
  echo "== content export: a project saved by the firmware -> text -> the same bytes (docs/CONTENT.md)"
  begin
  W=build/content-export; rm -rf "$W"; mkdir -p "$W"
  if [ ! -f build/red-panel.wasm ] && ! sh tools/build.sh > "$LOG/export-build.log" 2>&1; then bad "content export: no build"; tally "content export"; return; fi
  node -e 'const fs = require("fs"), j = JSON.parse(fs.readFileSync(process.argv[1], "utf8")); j.store = "store";
    fs.writeFileSync(process.argv[2], JSON.stringify(j))' tests/content/edit-and-save.json "$W/script.json"
  CHANGED=0
  if node sdk/tools/wasmtest.mjs build/red-panel.wasm "$W/script.json" "$W" > "$LOG/export.log" 2>&1; then
    for f in "$W"/store/rp/*.bin; do cmp -s "$f" "build/gen/factory/rp/$(basename "$f")" || CHANGED=1; done
  fi
  if [ "$CHANGED" = 1 ] && python3 tools/factory/factory.py verify-export "$W/store" >> "$LOG/export.log" 2>&1; then
    ok "content export: $(tail -n 1 "$LOG/export.log" | sed 's/^ *//')"
  else bad "content export (build/test-logs/export.log; the edit must change a saved file: changed=$CHANGED)"; tail -n 8 "$LOG/export.log" | sed 's/^/        /'; fi
  tally "content export"
}

run_scripts() {
  WASM="$1"
  echo "== scripted performances ($WASM)"
  begin
  # every script starts from the TEST project tests/fixtures/project, loaded as a saved project (CLAUDE.md rule 1),
  # except a script that says "factory": true – a test OF the factory project (play.json: PLAY plays the demo)
  FIXSTORE=build/wasmtest/.fixture-store
  if ! python3 tools/factory/factory.py store tests/fixtures/project "$FIXSTORE" --library tests/fixtures/factory > "$LOG/fixture-store.log" 2>&1; then
    bad "scripts: the test project does not build (build/test-logs/fixture-store.log)"; tally "scripted performances"; return
  fi
  for S in tests/scripts/*.json; do
    [ -f "$S" ] || continue
    N=$(basename "$S" .json); OUT="build/wasmtest/$N"; rm -rf "$OUT"; mkdir -p "$OUT"
    if ! node -e 'const j = JSON.parse(require("fs").readFileSync(process.argv[1], "utf8")); process.exit(j.factory === true ? 0 : 1)' "$S"; then
      cp -R "$FIXSTORE" "$OUT/store"
      node -e 'const fs = require("fs"), j = JSON.parse(fs.readFileSync(process.argv[1], "utf8")); j.store = "store";
        fs.writeFileSync(process.argv[2], JSON.stringify(j))' "$S" "$OUT/script.json"
      RUN="$OUT/script.json"
    else RUN="$S"; fi
    if ! node sdk/tools/wasmtest.mjs "$WASM" "$RUN" "$OUT" > "$OUT/result.json" 2> "$LOG/script-$N.log"; then
      bad "script $N: crashed (build/test-logs/script-$N.log)"; tail -n 5 "$LOG/script-$N.log" | sed 's/^/        /'; continue
    fi
    if MSG=$(node -e '
      const fs = require("fs"), [script, out] = process.argv.slice(1);
      const r = JSON.parse(fs.readFileSync(out + "/result.json", "utf8").trim().split("\n").pop());
      const x = JSON.parse(fs.readFileSync(script, "utf8")).expect || {}, bad = [];
      if (r.nan) bad.push(r.nan + " NaN samples");
      if (!(r.peak <= 1.0)) bad.push("peak " + r.peak + " > 1");
      if (x.min_rms !== undefined && !(r.rms >= x.min_rms)) bad.push("silent: rms " + r.rms + " < " + x.min_rms);
      if (x.max_rms !== undefined && !(r.rms <= x.max_rms)) bad.push("rms " + r.rms + " > " + x.max_rms);
      const sizes = new Set();
      for (const s of x.shots || []) { const f = out + "/" + s + ".png"; if (!fs.existsSync(f)) bad.push("no picture " + s); else sizes.add(require("crypto").createHash("md5").update(fs.readFileSync(f)).digest("hex")); }
      if (x.distinct_shots && sizes.size < x.distinct_shots) bad.push("only " + sizes.size + " different pictures, " + x.distinct_shots + " expected");
      console.log(bad.length ? bad.join("; ") : "peak " + r.peak + " rms " + r.rms + " cpu " + r.cpu_audio_percent + "% draw max " + r.draw_max_ms + " ms");
      process.exit(bad.length ? 1 : 0);' "$S" "$OUT"); then ok "script $N: $MSG"; else bad "script $N: $MSG"; fi
  done
  tally "scripted performances"
}

gen_torture() {
  node -e '
    // dense random events of every kind the host can send, reproducible from the seed (xorshift32)
    let s = (+process.argv[1] || 20261218) >>> 0;
    const rnd = () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; };
    const ri = (a, b) => a + Math.floor(rnd() * (b - a + 1)), pick = (a) => a[ri(0, a.length - 1)];
    const SECONDS = 20, steps = [];
    for (let t = 0.05; t < SECONDS - 1; t += 0.002 + rnd() * 0.012) {
      const k = rnd(), T = +t.toFixed(4);
      if (k < 0.30) steps.push({ t: T, ev: [2, ri(0, 24), ri(0, 1), +rnd().toFixed(2)] });                       // keys
      else if (k < 0.42) steps.push({ t: T, ev: [1, ri(0, 15), ri(0, 1), +rnd().toFixed(2)] });                  // pads
      else if (k < 0.62) steps.push({ t: T, ev: [3, ri(0, 24), ri(0, 1), 0] });                                  // every button
      else if (k < 0.78) steps.push({ t: T, ev: [4, ri(0, 6), 0, +((rnd() - 0.5) * pick([2, 2, 8, 40])).toFixed(2)] });   // encoders
      else if (k < 0.90) {                                                                                       // MIDI
        const ch = pick([0, 0, 1, 3, 7, 9, 15]), m = pick([0x90, 0x90, 0x80, 0xB0, 0xB0, 0xE0, 0xD0, 0xA0, 0xC0]);
        const d1 = m === 0xB0 ? pick([1, 64, 64, 123, 120, 7, 10, ri(0, 127)]) : ri(0, 127), d2 = ri(0, 127);
        steps.push({ t: T, ev: [5, 0, 0, 0, (m | ch) | d1 << 8 | d2 << 16] });
      } else if (k < 0.93) steps.push({ t: T, ev: [6, ri(0, 1), ri(0, 1), +rnd().toFixed(2)] });                 // pedal
      else if (k < 0.97) steps.push({ t: T, ev: [16, ri(0, 2), ri(0, 1), ri(0, 281) * 512 + ri(0, 479)] });      // touch
      else if (k < 0.985) steps.push({ t: T, ev: [10, ri(0, 255), 0, pick([0, 1, -1, 0.5, 7, 300, -1e9, 1e9, +rnd().toFixed(3)])] });   // the DAW
      else if (k < 0.992) steps.push({ t: T, ev: [18, 0, 0, 0] });                                               // SAVE
      else steps.push({ t: T, ev: [8, ri(0, 1), ri(0, 1), pick([0, 60, 120, 333])] });                           // transport
    }
    for (let i = 1; i <= 4; i++) steps.push({ t: i * 4.5, shot: "torture-" + i });
    steps.sort((a, b) => a.t - b.t);
    const head = "{ \"about\": \"Torture: " + steps.length + " random events of every kind in " + SECONDS + " s (sh tools/test.sh --gen-torture " + (+process.argv[1] || 20261218) + "). No crash, no NaN, never over full scale.\",\n" +
      "  \"seconds\": " + SECONDS + ",\n  \"expect\": { \"shots\": [\"torture-1\", \"torture-2\", \"torture-3\", \"torture-4\"] },\n  \"steps\": [\n";
    process.stdout.write(head + steps.map((x) => "    " + JSON.stringify(x)).join(",\n") + " ] }\n");' "${1:-20261218}" > tests/scripts/torture.json
  echo "wrote tests/scripts/torture.json"
}

case "$MODE" in
  --gen-torture) gen_torture "${2:-}"; exit 0 ;;
  --native) run_native ;;
  --skeleton)
    run_native
    run_warnings firmware/red-panel/main.c firmware/red-panel/rp_core.c firmware/red-panel/rp_store.c firmware/red-panel/rp_daw.c tests/stubs/*.c
    echo "== build + vibe-check (the platform skeleton)"
    begin
    if sh tools/private-build.sh rp-platform firmware/red-panel/main.c firmware/red-panel/rp_core.c firmware/red-panel/rp_store.c \
         firmware/red-panel/rp_daw.c tests/stubs/*.c > "$LOG/build.log" 2>&1 &&
       node sdk/tools/vibe-check.mjs build/private/rp-platform.wasm --manifest firmware/red-panel/firmware.json >> "$LOG/build.log" 2>&1
    then ok "skeleton: $(tail -n 1 "$LOG/build.log")"; tally "build + vibe-check"; run_scripts build/private/rp-platform.wasm
    else bad "skeleton build / vibe-check (build/test-logs/build.log)"; grep -E '✗|error|FAILED' "$LOG/build.log" | head -n 20 | sed 's/^/        /'; tally "build + vibe-check"; fi ;;
  full)
    run_native
    python3 tools/factory/factory.py build > "$LOG/factory-build.log" 2>&1 || true
    python3 tools/art/art.py build > "$LOG/art-build.log" 2>&1 || true
    run_warnings firmware/red-panel/*.c build/gen/rp_factory_data.c build/gen/rp_art_data.c
    run_guard
    run_export
    echo "== build + vibe-check"
    begin
    if sh tools/build.sh check > "$LOG/build.log" 2>&1 && grep -q 'PASSED' "$LOG/build.log"; then
      ok "build: $(tail -n 1 "$LOG/build.log")"; tally "build + vibe-check"; run_scripts build/red-panel.wasm
    else bad "tools/build.sh check (build/test-logs/build.log)"; grep -E '✗|error|FAILED' "$LOG/build.log" | head -n 20 | sed 's/^/        /'; tally "build + vibe-check"; fi ;;
  *) echo "usage: sh tools/test.sh [--skeleton | --native | --gen-torture [seed]]"; exit 2 ;;
esac

echo
echo "SUMMARY$SUMMARY"
if [ -n "$FAILED" ]; then echo "FAILED ($PASSED passed, $NFAILED failed):$FAILED"; exit 1; fi
echo "ALL PASSED ($PASSED checks)"
