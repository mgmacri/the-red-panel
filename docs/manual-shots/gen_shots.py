# Writes docs/manual-shots/manual.json: the wasmtest script that takes the operator manual's screenshots.
#   python3 docs/manual-shots/gen_shots.py docs/manual-shots/manual.json
#   mkdir -p build/manual-shots && node sdk/tools/wasmtest.mjs build/red-panel.wasm docs/manual-shots/manual.json build/manual-shots
# Then copy the PNGs the manual uses to docs/img/manual/ (docs/manual-shots/copy.sh does it).
# Only VIBE Box controls where possible: tabs by touch, no ENTER, no < >. Event types as sdk/tools/wasmtest.mjs:
# 1 pad, 3 button, 4 encoder, 9 note, 16 touch (value = y * 512 + x).
import json, sys
F1, F2, F3, F4, F5, F6, SHIFT, OCTD, OCTU, ENTER, K1, K2, K3, K4, K5, K6, RET, HOME, LEFT, MENU, RIGHT, REC, STOP, PLAY, DPUSH = range(25)
E1, E2, E3, E4, EA, EB, ED = range(7)
steps = []; t = [0.3]
def w(d=0.15): t[0] = round(t[0] + d, 3)
def ev(*a): steps.append({"t": t[0], "ev": list(a)})
def btn(b, hold=0.08): ev(3, b, 1, 0); w(hold); ev(3, b, 0, 0); w()
def down(b): ev(3, b, 1, 0); w(0.08)
def up(b): ev(3, b, 0, 0); w(0.08)
def enc(e, v):
    for i in range(int(abs(v))): ev(4, e, 0, 1 if v > 0 else -1); w(0.02)
    w(0.1)
def touch(x, y): ev(16, 0, 1, y * 512 + x); w(0.05); ev(16, 2, 0, y * 512 + x); w()
def tab(i, n):                      # tap tab i of n (rp_ui.c tab_field: fw = 466 / n, x = 10 + i * fw, y 41..67)
    fw = 466 // n; touch(10 + i * fw + fw // 2 - 3, 54)
def note(n, hold=0.1): ev(9, n, 1, 0.9); w(hold); ev(9, n, 0, 0); w()
def shot(n): w(0.12); steps.append({"t": t[0], "shot": n}); w(0.1)
def tap_shift(): ev(3, SHIFT, 1, 0); w(0.08); ev(3, SHIFT, 0, 0); w(0.4)
UNDO_X = 370                        # the UNDO SOUND chip in the legend strip (left of the SHIFT chip)
def hold(b, sec=0.75): ev(3, b, 1, 0); w(sec); ev(3, b, 0, 0); w()

# ---- PLAY, stopped, then the overview
shot("play-idle")
btn(HOME); shot("home-play"); btn(HOME)
# ---- SOUND tabs (track 1, MOTM ACID: a fresh project opens on A01)
btn(K1); shot("sound-harmonics")
btn(F2); shot("sound-harmonics-h5-8"); btn(F1)
tab(1, 6); shot("sound-scan")
tab(2, 6); shot("sound-timbre")
tab(3, 6); shot("sound-modosc")
tab(4, 6); shot("sound-pitch-mix")
btn(HOME); shot("home-sound"); btn(HOME)
# ---- GATE
btn(K2); shot("gate-lpg")
down(F4); w(0.12); shot("gate-lpg-strike"); up(F4)
tab(1, 3); shot("gate-envelope")
# ---- MATRIX
btn(K3); tab(0, 3); shot("matrix-router")
btn(HOME); shot("home-matrix-router"); btn(HOME)
tab(1, 3); shot("matrix-sources")
tab(2, 3); shot("matrix-svs")
# ---- KEYS
btn(K4); tab(0, 3); shot("keys-arp")
tab(1, 3); shot("keys-keyboard")
tab(2, 3); shot("keys-presets")
# ---- FX
btn(K5); tab(0, 3); shot("fx-spring")
tab(2, 3); shot("fx-mixer")
# ---- a fresh project: PLAY alone starts the demo, MOTM FULL from song row 1 (song mode is on, ADR 0025); the leveller,
#      the PLAY page, the grid and the SONG tab while it plays; then STOP twice (back to row 1)
btn(PLAY); w(2.0)
btn(K5); tab(1, 3); w(1.5); shot("fx-leveler-playing")
btn(RET); w(0.4); shot("play-playing")
btn(K6); tab(0, 5); w(0.6); shot("seq-grid-playing")
btn(HOME); shot("home-seq-grid"); btn(HOME)
tab(3, 5); w(0.3); shot("seq-song-playing")
btn(STOP); btn(STOP)
# ---- SONG: DATA down 18 detents to row 19 and its END (song mode still on), back to row 1, then F1 SONG: song mode off
#      (PLAY loops one pattern from now on); the toast fades before the next picture
enc(ED, 18); shot("seq-song-end"); enc(ED, -18)
btn(F1); w(2.4); shot("seq-song")
# ---- GRID: DATA down to A01 "MOTM" (the loop for sweeping by hand); the VIBE Box's parameter lock on it: A to step 5,
#      F1 LOCK, encoder 1
tab(0, 5); enc(ED, -60); w(2.4)
enc(EA, -20); enc(EA, 4); btn(F1); enc(E1, 12); shot("seq-grid-lock-s5")
btn(K1); tab(0, 6); enc(E2, -10); shot("sound-locked-step")
btn(RET); shot("after-release")
btn(K6); tab(1, 5); enc(EA, -20); enc(EA, 4); shot("seq-step")
btn(F5); shot("seq-step-row2"); btn(F5)
# ---- PATTERN and its mutes mode
tab(2, 5); shot("seq-pattern")
btn(F3); shot("seq-pattern-mutes"); btn(F3)
# ---- SURE? / UNDO on GRID CLEAR (track 1 of A01), then UNDO
tab(0, 5); btn(F5); shot("seq-grid-clear-sure"); btn(F5); shot("seq-grid-cleared-undo"); btn(F5); shot("seq-grid-undone")
# ---- SHIFT latch, FOCUS
tap_shift(); shot("seq-grid-shift-latched"); tap_shift()
btn(RET); hold(DPUSH); enc(ED, 3); shot("play-focus"); btn(RET)
# ---- MOTION CALM
btn(F3); shot("play-calm"); btn(F3)
# ---- B BROWSES (polish 2026-12-16): edit FOLD (header: EDITED), B twice (preview toast + UNDO SOUND chip), the chip
#      alone after the toast, a tap on the chip (the edited sound is back, EDITED again)
enc(E2, 6); w(2.4); shot("play-edited")
enc(EB, 1); enc(EB, 1); shot("play-browse")
w(2.4); shot("play-browse-chip")
touch(UNDO_X, 207); w(2.4); shot("play-browse-undone")
# ---- SERIES (acid tuning): SOUND, SCAN tab, F2 SERIES, encoder 1 to the top (last, so no other picture shows the edit)
btn(K1); tab(1, 6); btn(F2); enc(E1, 100); shot("sound-series")

# ---- NOISE and FUNCTION (noise-fg): after SERIES so no earlier picture shows these edits. NOISE tab (SOUND tab 6): level up, HIGH;
#      GATE FUNCTION tab: TIMES, then DEPTHS (F2) with F>PITCH up and F>NOISE up; the overview of that tab
btn(K1); tab(5, 6); enc(E1, 60); enc(E2, 1); shot("sound-noise"); btn(HOME); shot("home-sound-noise"); btn(HOME)
btn(K2); tab(2, 3); shot("gate-function")
btn(F2); enc(E1, 30); enc(E3, 53); shot("gate-function-depths")
btn(HOME); shot("home-gate-function"); btn(HOME)

json.dump({"about": "THE RED PANEL operator manual screenshots (docs/manual-shots/gen_shots.py)",
           "seconds": round(t[0] + 0.5, 2), "steps": steps}, open(sys.argv[1], "w"), indent=0)
print(len([s for s in steps if "shot" in s]), "shots,", round(t[0], 1), "s")
