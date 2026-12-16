# UI fixes – review blockers R01 and R02 (16 Dec 2026)

Fixes for `notes/review-ui.md` R01 (parameter locks unreachable on the VIBE Box, OI-19) and R02 (audio-reactive
flashing faster than 2 Hz, OI-07), plus R07 (the `LOCK Sn` badge where the encoders do not lock) and R13 (scopes
scrolling per frame and while idle), which they touch. Nothing committed.

## For the integrator (contract changes)

- **`rp.h`:** `rp_keys_cfg.rsv[1]` became `uint8_t motion;` (`enum rp_motion { RP_MOTION_FULL, RP_MOTION_CALM }`).
  `midi_mode` is untouched. Same struct size.
- **`rp_store.c`:** the 12th KEYS byte, written as `0` until now, carries `motion` (`put_head`); the loader reads it when
  `nkeys > 11` (older files: FULL). No format version change needed: old files have 0 there.
- **`rp_ui.h`:** new `rpui_level`, `rpui_calm()`, `rpui_lamp()`, `rpui_glow()`, `rpui_motion_calm()`,
  `rpui_motion_toggle()`; `rpui_blink()` is steady in CALM.
- **`tools/test.sh`:** nothing to add – `tests/scripts/box-locks.json` runs with the other scripts. The flash check is
  separate: `sh tests/a11y/flash-check.sh` (about 1 min); consider adding it to the release gate.

## R01 – parameter locks on the VIBE Box

**The procedure (quote this in the manual):**

1. Press **K6** (SEQ). The GRID tab opens.
2. Turn **A** to the step you want (the cream bar under the step; the status line says `STEP 05`).
3. Press **F1 LOCK**. The key lights, the step gets a thick yellow frame with corner blocks, the header shows `LOCK S5`.
4. Turn **encoders 1-4**: each writes a parameter lock on that step (FOLD, CENTER, FM, DECAY on GRID; the value cell
   gets a yellow frame and an `L`). An empty step becomes a lock trig (a hollow yellow frame).
   To lock any other parameter, open its page (K1 SOUND, K2 GATE, K3 MATRIX SOURCES / SVS, K5 FX MIXER) – the latch
   stays, the header still says `LOCK S5`, and those four values lock the step too.
5. Turn **A** again to walk the latch to the next step and lock that one; **DATA push** still switches the latched
   step's trig on / off (off takes its locks with it).
6. Let go with **F1** again, **RETURN** (the first RETURN only lets go; the next goes to PLAY), or **F6 RELEASE**.
   The locks stay.

FOCUS: F1 is drawn by `rpw_softkeys`, so it is a `vf_key` like every soft key: hold DATA 0.6 s, walk to LOCK, press.

**Changes**

| File | Function | What |
|---|---|---|
| `rp_ui_seq.c` | `latch_toggle()` (new) | latch the cursor step / let it go; ignored while a pad is physically held (its release decides). Toast `LOCK S5: TURN 1-4` (STEP tab: `S5 HELD: LOCK ON GRID`) / `STEP RELEASED` |
| `rp_ui_seq.c` | `seq_draw` | GRID F1 = `LOCK` (lit while a step is held; SHIFT + F1 is still `FOLLOW`, lit when on). It replaced `PAGE n`, the least valuable job there (A walks the pages). STEP F1 = `LOCK` too (one place for the hands); STEP's `ROW 1/2` moved to F5, `STEP-` dropped (A does it). `LOCK-` renamed `NO LOCK`, `LET GO` → `RELEASE` (R14), so `LOCK` and the clear key no longer look alike |
| `rp_ui_seq.c` | `ev_grid_step` | GRID F1 / STEP F1 / ENTER → `latch_toggle`; STEP F5 = rows. DATA push unchanged (toggles the held step's trig) |
| `rp_ui_seq.c` | `draw_grid` | held step: 2 px yellow frame + four 5 x 5 corner blocks, drawn after the rows (a shape of its own: playhead = thin cream frame + pointer, cursor = bar) |
| `rp_ui_seq.c` | `HELP` | rows `LOCK F1` and `LET GO` describe the Box route; ENCODER row says GRID = locks, STEP = the step. Still 11 rows |
| `rp_ui_seq.c` | `draw_step_tab` | "no parameter locks" hint: `F1 LOCK, then on GRID (or a sound page) turn 1-4` |
| `rp_ui.c` | `global_keys` | RETURN with a step held: lets it go and stays on the page |
| `rp_ui.c` | `draw_hold_badge()` (new), `rpw_param`, `rp_ui_draw` | R07: the badge is drawn after the page. If the page drew a track parameter (`rpw_param`) while a step is held → filled `LOCK S5`; otherwise (SEQ STEP / PATTERN / SONG, ROUTER, FX SPRING / LEVELER, KEYS) an outlined `S5 HELD` – the latch exists, these encoders do not lock |

R07 choice: **the badge changes on STEP** (outlined `S5 HELD`) rather than turning the STEP tab's second encoder row
into locks – simpler, and STEP keeps one meaning for its encoders (the step's own values).

**Tests**

- `tests/stubs_uiseq/test_uiseq.c` `test_box_locks()`: K6 / A to step 5 / F1 / encoder 1 → `rp_edit_lock_get(0, 4, RP_FOLD) >= 0`;
  the sound is unchanged; A walks the latch, a second lock on another step; DATA push toggles the latched step's trig;
  F1 releases and **both locks are still there** (exact value); encoder 1 then edits the sound; F6 RELEASE and ENTER
  release; a core-side release (RETURN) is noticed; STEP: F1 latches, encoders edit the step (no lock), A walks; a
  held pad wins over LOCK. The old checks were moved to the new keys (A instead of PAGE, F5 ROW). **398 checks, PASS.**
- `tests/scripts/box-locks.json` (new, no pads / keys / ENTER / LEFT / RIGHT; tabs by touch): the same procedure with 11
  screenshots (`box-01-grid-lock-s5` … `box-11-play-full-stopped`). `tests/scripts/uiseq-tour.json` regenerated from
  `tests/stubs_uiseq/gen_tour.py`: the latches use F1 instead of ENTER, STEP's rows F5.
- Screenshots looked at: GRID latched (frame + corners, lit `LOCK`, `NO LOCK` / `RELEASE`, `L` on FOLD), walked to step
  6 (`LOCK S6`, DATA push made it a note trig, DECAY locked: corner flag), STEP tab (`S6 HELD` outline, `HOLD` tag),
  SOUND page (`LOCK S6`, `L` on H2), after RETURN (sound name back, steps 5 and 6 keep their lock marks), SEQ HOME (fits
  one column), PLAY in CALM (lit `MOTION`, `CALM` tag, still pose) and FULL, SVS locked. No overlaps.

## R02 – nothing flashes faster than 2 Hz; MOTION FULL / CALM

**The helper (`rp_ui.c`, declared in `rp_ui.h`).** `rpui_calm(&state, level)`: a one-pole (attack 180 ms, release
350 ms) followed by a **turn limit**: the displayed value may reverse direction (rise ↔ fall) only 300 ms after its last
reversal and only by more than 0.03. A bright-dark cycle is two reversals, so at most 1.67 cycles a second whatever the
input; between reversals it moves monotonically (the peak is held for a moment). Time is `rpui_ms()` (audio time from
`vibe_frames`), never draws. Why not a slower one-pole alone: it still ripples at the note rate (16ths at 108 BPM = 7 Hz).
`rpui_lamp(&state, level, on_level)` = `rpui_calm` in FULL; in CALM a steady 0 or `on_level` that lights at most once a
second and goes dark only after 1.5 s below the quiet threshold. `rpui_glow(t)` = `rpui_lamp` over `ST.glow[t]` with one
state per track, so all lamps and pads of a track agree.

**Where it is used now**

| Place | Before | Now |
|---|---|---|
| PLAY possum (88 px) | `max(glow, peak)`, instant | `rpui_lamp(.., 0.45)`: smoothed; CALM = still pose (0 idle / 0.45 playing) |
| PLAY vactrol lamp | `ST.glow` | `rpui_glow` |
| header possum (every page) | output peak | `rpui_lamp(.., 0.45)` |
| GATE LPG lamp (big) | `ST.glow` | `rpui_glow` (the bar under it stays the raw meter) |
| GATE ENV "NOW" lamp | env | `rpui_lamp` per track (bar = raw meter) |
| FX MIXER strip lamps | `ST.glow` | `rpui_glow` |
| FX SPRING sway | raw glow sum | `rpui_glow` sum; CALM: no sway |
| FX LEVELER needle + dB | instant | VU ballistics: one-pole 300 ms, audio time |
| default pads 1-8 (`default_pads`) | `ST.glow` | `rpui_glow` |
| SEQ PATTERN mutes-mode pads | `ST.glow` | `rpui_glow` |
| MATRIX ROUTER pulser lamp, SOURCES envelope lamp | raw source | `rpui_lamp` |
| MATRIX SOURCES scopes (R13) | one sample per draw, scroll in silence | one sample per 25 ms of audio time (2.6 s across), only while playing or the track's gate is up; CALM: frozen |
| cue blink (header, PATTERN cue pointer / pad) | 1.25 Hz | unchanged in FULL; steady in CALM |

Left faster on purpose (they are bars / a needle, not flashing areas): harmonic bars, LPG / ENV / SVS bar meters, the
leveller's L / R bars, router source bars. The SVS "stage up" lamp (3 px) and the SEQ playhead pad step with the
sequencer – they are position markers, not level lamps.

**The switch.** PLAY **F3 `MOTION`** (it was `MATRIX`, a duplicate of K3): FULL ↔ CALM, toast `MOTION: CALM` /
`MOTION: FULL`, the key is lit in CALM and a cream `CALM` tag sits in the LOW PASS GATE panel (the lasting state,
NFR-A11Y-009). Stored in `RP.keys.motion`, saved with the project (autosave via `rp_edit_touch_global`). Default FULL
(already within the limit). PLAY's HOME row says `F1 F2 / F3: to HARMONICS, GATE / MOTION: FULL or CALM (still)`. To
make room for the tag the LAMP label and the LPG mode on PLAY moved up 2 / 6 px.

**Measured** – `sh tests/a11y/flash-check.sh` (factory demo A01, 108 BPM, PLAY page, 8 s, a shot every 50 ms (stricter
than 100 ms: a 4-5 Hz flicker cannot alias away); mean luminance per region, cycles counted with a swing detector):

| Region | Before (cycles/s, worst 1-s window) | After FULL | After CALM |
|---|---|---|---|
| possum mouth (PLAY) | 4.12 /s, 5 | 0.88 /s, 2 (luminance range 9.8 → 4.7) | 0 |
| whole possum (PLAY) | 2.00 /s, 3 | 0, 0 | 0 |
| vactrol lamp (PLAY) | 2.12 /s, 3 (range 59 of 255) | 1.25 /s, 2 (range 13.5) | 0 (one switch to steady) |
| header possum | 0.38 /s, 2 | 0, 0 | 0 |

The checker's `model` step re-runs the helper (same constants, Python) on square waves 0.5-25 Hz, 1/64 retrigs, noise
and bursts at 31 / 60 / 120 fps and a 5-90 ms jittery clock: never more than 2 cycles in any 1 s window.
`flash-check.sh` exits 1 if FULL exceeds 2 cycles in any 1 s window or CALM has more than 1 cycle in the run.

## Results

- `sh tests/stubs_uiseq/test.sh`: PASS, 398 checks.
- `sh tools/build.sh check`: PASSED. `sh tools/test.sh`: ALL PASSED (25 checks: 14 native, warning check, build +
  vibe-check, 9 scripts incl. `box-locks.json`) – on the build that includes the integrator's `rp_edit_gen` change.
- `sh tests/a11y/flash-check.sh`: PASSED (numbers above; on that build the possum mouth measured 0.75 /s).
- wasmcheck of rp_ui.c, rp_ui_pages.c, rp_ui_seq.c, rp_ui_matrix.c, rp_store.c: warning-free. Tours: `draw_max_ms` ≤ 3.5.

## Left open

- `test_store.c` does not yet round-trip `RP.keys.motion` (PLATFORM's test; one line).
- RETURN lets go of a pad-held step as well as a latch (the core cannot tell them apart); on the Box there are no pads.
- No native test of `rpui_calm` itself (it lives in `rp_ui.c`, which has no native harness); the Python model plus
  the pixel measurement stand in. A `tests/native/test_ui_calm.c` with stubs would be cleaner.
- R03-R24 untouched except R07, R13 and the R14 renames named above. In particular SHIFT + F1 FOLLOW still needs two
  hands (R04).
- The emulator's / hardware pad LEDs were not seen; the pad brightness path is covered by the native test (it goes
  through `rpui_glow`) and by reading the code.
