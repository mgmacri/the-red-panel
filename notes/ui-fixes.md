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

---

# UI fixes – the rest of the review: R03-R24 and the colour audit (16 Dec 2026)

Second pass over `notes/review-ui.md`, on top of the R01 / R02 work above. Files: `rp_ui.h`, `rp_ui.c`,
`rp_ui_pages.c`, `rp_ui_seq.c`, `rp_ui_matrix.c`; tests in `tests/stubs_uiseq/` (`test_uiseq.c`, `native_ui.c/.h`,
`gen_tour.py`) and `tests/scripts/` (`ui-tour.json` extended, `uiseq-tour.json` regenerated, new `nopads.json`).
No engine file touched. Nothing committed.

## For the integrator

- **Layout (`rp_ui.h`):** a **legend strip** `RPL_LEG_Y 200`, `RPL_LEG_H 16` (y 200-215) sits between the body and the
  value cells; the value cells are now `RPL_VAL_Y 217`, `RPL_VAL_H 62`. The free body is still y 70-199. Toasts live in
  the legend strip (never over the header).
- **`rp_page`** gained two trailing, optional fields: `int (*help_tab)(const char *const **rows)` (HOME per tab) and
  `void (*focus)(int item)` (a FOCUS press on a page item). Positional initialisers elsewhere (`tests/stubs_ui`) stay valid.
- **`rp_ui_state`** gained `shift_latched` and `cue_now`; `UI.shift` = SHIFT held **or** latched (pages need no change).
- **New core services:** `rpui_legend`, `rpui_focus_item`, `rpui_confirm` / `rpui_armed` / `rpui_cap`,
  `rpui_undo_save` / `rpui_undo_take` (enums `RPUI_ACT_*`, `RPUI_UNDO_*`), `rpui_shift_latch`, `rpui_fill_latch` /
  `rpui_fill_latched`. Soft-key caption `"-"` (or `""`) = a dead key, drawn as a dash.
- **`RPC_BLACK` is now `0x000000`** (was `0x0B0908`): slots on the red panel reach 3.16:1.
- **UNDO writes `RP.pat[]` / `RP.song` from the UI thread** without `rp_edit.c`'s private `bulk_begin/end`: it restores
  in a seqlock-safe order (trig flags off, lock values 0, lock lane params, step contents + lock values, length/scale,
  trig flags last; sounds and song rows as whole words; `VIBE_RELEASE()` between) – the same guarantees as a paste.
  A proper `rp_edit_restore_track/pattern/song()` with `bulk_begin/end` would be cleaner; the snapshot costs one
  `rp_pattern` + 64 song rows of static memory.
- **`tools/test.sh`** picks `tests/scripts/nopads.json` up with the other scripts (26 checks now).

## Per finding

| ID | Status | What / where |
|---|---|---|
| R03 | FIXED | FOCUS (hold DATA push 0.6 s, DATA walks, push uses, RETURN ends) now reaches: the **header** track badge, sound name and pattern (`vf_value`s, `rp_ui.c draw_header`, only registered while FOCUS is on so taps behave as before), the tabs, **every page item** through `rpui_focus_item` + `rp_page.focus`: SEQ steps (shown row), row numbers 1/17/33/49, overview rows (= track), pattern cells, mute dots, song rows and the selected row's mute dots; ROUTER jacks of the pad window; SOURCES ENV TRIG positions; SVS sliders, stage discs, clock; KEYS plates (play 300 ms), preset plates, ARP/HOLD/LEGATO; FX mixer strips; the SHIFT chip. Walk order = draw order: header → tabs → body (left→right, top→bottom) → value cells → SHIFT chip. |
| R04 | FIXED | **SHIFT chip** at the right end of the legend strip: arrow + `SHIFT`; off = dim 1 px frame, held = cream 2 px frame, latched = cream fill + `SHIFT LATCH` (text + shape + fill). **Latch:** a tap of SHIFT (down/up with nothing in between, committed after 250 ms or by the next action; cancelled if a NOTE follows – the host's SHIFT+K1-K6 PLAY KEYS) toggles it; a tap on the chip or a FOCUS press on it too. No double press needed (NFR-A11Y-011). Held SHIFT still works. FILL got its own latch (SHIFT+F6 on PLAY, SHIFT+F2 on GRID; chip `FILL ON`). |
| R05 | FIXED | Confirm-before-destroy for **CLEAR, SHIFT+CLEAR P, PASTE, PASTE P, PASTE S, NO LOCK (GRID held / STEP F3), song DELETE, ROUTER CLEAR, CLR ALL**: 1st press arms (caption `SURE?`, key lit, toast asks e.g. `CLEAR TRACK 3?`), a 2nd press within 3 s (time-based) executes, any other action (button, pad, touch, encoder) or 3 s cancels and takes the question away. **UNDO** (one level, cheap): after the deed the same key reads `UNDO` (toast `… AGAIN = UNDO`); pressing it restores the snapshot (track = seq + sound, pattern = all tracks + kit + settings, song rows, routes of the track); any other action ends the offer. UNDO belongs to the key, so SHIFT may change in between. |
| R06 | FIXED | **Legend strip** in the same place on every page: `A … · B … · DATA … · PUSH …` (bold key, meaning), defaults `A TRACK · B SOUND · DATA PATTERN` (no PUSH where it has no page job). Page-specific: GRID/STEP `A STEP · B NOTE · DATA PATTERN · PUSH TRIG` (SHIFT: `A ROTATE · B OCTAVE`), PATTERN mutes mode `PUSH MUTE` (SHIFT `SOLO`), SONG `DATA ROW · PUSH GO`, ROUTER `A SOURCE · B DEST · DATA PATTERN · PUSH PLUG` (SHIFT: `A TRACK · B SOUND` – SHIFT+A/B now are track/sound there). It changes with SHIFT. |
| R07 | FIXED (pass 1) | `LOCK Sn` only where encoders lock; STEP tab says `Sn HELD`. HOME texts now say "hold DATA pressed 0.6 s" for FOCUS, never ENTER. |
| R08 | FIXED | HOME per tab (`help_tab`): SEQ GRID/STEP/PATTERN/SONG, MATRIX ROUTER/SOURCES/SVS each have their own 11 rows; PLAY, SOUND, GATE, KEYS, FX one page each, rewritten: Box route first (A/B/DATA, F keys, touch, SHIFT latch, FOCUS by DATA hold, RETURN), pads / `< >` last and marked `(VIBE FM)`. Title `PAGE · TAB`. |
| R09 | FIXED | Toasts 2.2 s, drawn in the legend strip only (the header is never covered). Persistent indicators for everything a toast reports that matters: `OCT ±n` chip in the legend strip on every page (and `OCT/TRANSPOSE` on KEYS), `FILL ON` chip, `LOCKS FULL` chip (yellow, black text) while the held step's lock could not be written, `CALM` tag on PLAY, `MIDI OMNI/MULTI` on KEYS KEYBOARD, FOLLOW chip in the SEQ status line + `FOLLOW` caption, cue/now: `CHANGE: AT ONCE/AT THE PATTERN'S END` on PATTERN + F2 caption, cued pattern framed with an arrow in the header and on the cell. |
| R10 | FIXED | KEYS really takes touch (`rp_ui_pages.c keys_event`): a tap on one of the 25 plates plays note 48+i (+octave, +transpose) on the selected track through `RP_CMD_NOTE_ON` (same path as the pads), held while the finger is down, at least 300 ms (the host can report DOWN+UP together); preset plates, ARP/HOLD/LEGATO chips answer a tap. FOCUS presses play them too. |
| R11 | FIXED | Overview numbers cream (DIM + struck when muted) with a 3 px track-colour bar; MUTES-mode cells: CELL ground, cream frame, 7 px track band, cream number; STEP lock values cream; song selected row numbers cream; cued pattern name stays cream, the pointer pulses (filled/hollow). |
| R12 | FIXED | Step cells in length: rim `0x7D6158`; router OFF ring `vg_mix(col, BG, 0.1)`; mute dots cream rim (hole = muted); song rows on CELL with a 2 px cream frame for the selected one; used pattern cell + cream dot; black slot `0x000000`; mixer selected strip = cream frame instead of a dark fill. Table below. |
| R13 | FIXED (pass 1) | Scopes in audio time, still in silence / CALM. Idle motion: none left (possum, lamps, bars, scopes, spring all rest without sound). |
| R14 | FIXED | Every dead soft key shows a dash (`-`), no blanks. Renames: `NO LOCK`, `RELEASE`, `COPY S`, `PASTE S`, `COPY P`, `PASTE P`, `CLEAR P`, `BPM/PAT`, `TRK LEN`, `ROW 1>2`/`ROW 2>1`, `TRACK+`/`TRACK-`. Kept: `TOP L … BOT R` (documented in HOME). |
| R15 | FIXED | Router: a tap (or FOCUS press) on a jack first moves the cursor; a second tap on the cursor jack plugs/unplugs. Overview rows / step cells keep their size (full rows answer); the window field is 13 px a row (fits above the legend). |
| R16 | FIXED | Amount = a triangle up (+) / down (−), height 3 + |a|·3/100 px. |
| R17 | FIXED | FOLLOW: caption `FOLLOW` (SHIFT+F1), cream chip in the status line. DATA obeys AT ONCE / AT END (`rp_edit_select_pattern(p, UI.cue_now)`). |
| R18 | FIXED | Strike-through on muted tabs removed; the X carries the state. |
| R19 | FIXED | Leveler `GAIN RED.` / `dB` moved left of the needle; LPG mode text left-aligned inside its panel; router live bars start at x 78. |
| R20 | FIXED | Locked SVS stage keeps its cap colour and gets a yellow corner flag (+ `L` on the value cell). |
| R21 | FIXED | SONG column heads `ROW PAT REP 1 2 … 8` (selected track bold), `MUTES OF Tn` in the panel. |
| R22 | FIXED | ROUTER SHIFT+F6 = `STRIKE` (while held); SOURCES / SVS F4 `STRIKE`, F5 `MUTE`. GRID keeps COPY/PASTE/CLEAR on F3-F5 (STEP has PREVIEW). |
| R23 | FIXED | `tests/scripts/nopads.json`: device `{"pads":0,"keys":0}`, no ENTER, no LEFT/RIGHT, tabs by touch; covers SURE?/UNDO/cancel, SHIFT latch, FOCUS walk + press, router by A/B/PUSH, touch keyboard. |
| R24 | FIXED | Sound names cut in the header end with `.`. |
| Audit | FIXED | Locked SVS slider: flag (R20). Song track identity: numbers above the dot columns (R21). Used vs empty pattern: cream dot (R12). Muted overview number: struck through + dim. Pad LEDs (hardware) remain colour/brightness only – the display mirrors them in shapes (accepted by the review). |

Skipped: nothing outright. Partial: the HOME header hint (SDK-drawn, 3.1:1) is platform-owned; SEQ step cells stay
16 × 21 px (the review's 24 px target would not fit 16 steps; FOCUS and A are the precise routes).

## Contrast table (WCAG 2.1, from the `RPC_*` values; text ≥ 4.5, graphics ≥ 3.0)

| Pair | Ratio | Where |
|---|---|---|
| `CREAM` on `BG` / `CELL` / `PANEL` / `PANEL_DK` | 16.15 / 14.78 / 5.50 / 9.87 | lettering, legend, overview + song numbers, lock values, MUTES cells |
| `DIM` on `BG` / `CELL` | 6.01 / 5.50 | dim labels, separators, dead-key dash, SHIFT chip (off) |
| `BLACK 0x000000` on `CREAM` / `YELLOW` | 17.4 / 12.94 | toast, latched chips, `LOCKS FULL` |
| `CREAM` on `PANEL_DK` | 9.87 | `OCT ±n` chip |
| `BLACK 0x000000` on `PANEL` | 3.16 | value / slider slots (was 2.99) |
| step rim `0x7D6158` on `BG` / `CELL` | 3.46 / 3.16 | step cells in length (were 1.09 / 1.38) |
| router OFF ring `mix(BLUE, BG, .1)` on `BG` / `CELL` | 3.47 / 3.17 | was 2.12; orange ring 6.44 |
| mute dot rim `CREAM` on `PANEL` | 5.50 | both states (track colours 1.35-2.67 were the only mark) |
| song dots `BLUE` / `HI` / `VIOLET` on `CELL` | 3.75 / 3.81 / 3.61 | selected row now on CELL + cream frame (were 2.41-2.54) |
| used-pattern dot `CREAM` on `PANEL` | 5.50 | used vs empty (was 2.69) |
| mixer selected strip: cream frame on `PANEL` | 5.50 | the dark fill (slot 1.67) is gone |
| lock flag `LOCK` on `PANEL` | 4.09 | SVS / step corner flag, value frame |
| amount triangle `CREAM` on `BG` / `CELL` | 16.15 / 14.78 | router |
| `CREAM` on `BLUE` | 3.94 | not used for text (why track chips carry no text) |

## The control scheme as it is now (for the manual)

**Everywhere.** K1-K6 = SOUND, GATE, MATRIX, KEYS, FX, SEQ. RETURN = PLAY (a latched step is let go first).
A = track, B = sound, DATA = pattern (cued: AT END or AT ONCE as SEQ PATTERN F2 says) unless the legend strip says
otherwise. PLAY / STOP / REC (SHIFT+PLAY continues). OCT −/+ = keyboard octave (chip `OCT ±n`). Tabs: tap, or `< >`
(VIBE FM). Encoders 1-4 = the four value cells left to right; SHIFT = fine (or coarse where the HOME says so).
**SHIFT:** hold it, or tap it once to latch (chip `SHIFT LATCH`), tap again to release; tapping the chip does the same.
**FOCUS:** hold DATA push 0.6 s; DATA walks, a push presses / edits, RETURN leaves. **Header:** tap the track badge =
next track. **Legend strip** (y 200): what A / B / DATA / PUSH do here, chips `FILL ON`, `OCT`, `LOCKS FULL`, SHIFT;
messages appear here for 2.2 s. **Destructive keys:** press → `SURE?` (3 s) → press = done → same key `UNDO`.
**Pads (VIBE FM)** default: 1-8 play the tracks, 9-16 mute them.

**PLAY** (tabs T1-T8 = track). Enc CENTER, FOLD, DECAY, WOOD. F1 HARM (→SOUND), F2 GATE (→GATE), F3 MOTION
(FULL/CALM, lit + `CALM` tag when calm), F4 STRIKE (while held), F5 MUTE, F6 FILL (while held; SHIFT+F6 latches,
again = off). Pads default.

**SOUND** tabs HARMONICS · SCAN · TIMBRE · MOD OSC · PITCH/MIX. F1/F2 choose the encoder set where two exist:
HARMONICS `H 1-4`/`H 5-8` (H1-H4 / H5-H8), MOD OSC `FM`/`AM` (M.RANGE, M.RATE, M.SHAPE, FM or AM), PITCH/MIX
`PITCH`/`MIX` (TUNE, FINE, PORTA, – / LEVEL, PAN, SEND, –). SCAN: CENTER, WIDTH, TILT, S.MIX; TIMBRE: FOLD, SYM,
WOOD, W.TONE (F1/F2 `-`). F3 `-`, F4 STRIKE, F5 MUTE, F6 `-`. With a latched step the four values lock it (`L`).

**GATE** tabs LOW PASS GATE · ENVELOPE. LPG: F1 RESO / F2 VEL = 4th value (MODE, GATE, DECAY, RESO|VEL). ENVELOPE:
F1 MODE / F2 TRIG = 4th value (ATTACK, SUSTAIN, E.DECAY, E.MODE|E.TRIG). F3 `-`, F4 STRIKE, F5 MUTE, F6 `-`.

**MATRIX ROUTER.** A source (row), B destination (column) (SHIFT: track / sound), DATA pattern, PUSH = cursor route
on/off (new = +50), enc 1/2 = as A/B, enc 3 = amount −100..+100 (SHIFT fine; 0 = off), enc 4 = window up/down
(SHIFT left/right). F1 TOP L, F2 TOP R, F3 BOT L, F4 BOT R (window quarter, lit), F5 CLEAR (route; SHIFT: CLR ALL –
both SURE?/UNDO), F6 INVERT (SHIFT+F6 STRIKE while held). Touch: tap a jack = cursor, tap it again = plug.
Pads: the framed 4×4 window – tap = on/off, hold + enc 3 = amount.
**SOURCES.** Enc P.RATE, P.MODE, R.RATE, SMOOTH. F1 KEY, F2 PULSER, F3 BOTH (who strikes the envelope; touch too),
F4 STRIKE, F5 MUTE, F6 TRACK+ (SHIFT TRACK-). Pads 1-8 = track.
**SVS.** F1 `ROW 1>2`/`ROW 2>1`: enc = stages 1-4, or stage 5, STAGES, S.CLOCK, –. F2 STAGES 3/4/5, F3 CLOCK (each
KEY/TRIG or THE PULSER), F4 STRIKE, F5 MUTE, F6 TRACK+ (SHIFT TRACK-). Touch: slider (its row), stage disc, clock.
Locked stage: yellow corner flag.

**KEYS** tabs ARP · KEYBOARD · PRESETS. Enc ARP: MODE, RATE, OCTAVES, GATE; KEYBOARD: OCTAVE, TRANSP, PORTA,
PRESET; PRESETS: PRESET 1-4 voltages. F1 ARP, F2 HOLD, F3 LEGATO (lit = on), F4 STRIKE, F5 MUTE, F6 PRESET (next;
KEYBOARD: MIDI OMNI/MULTI, shown on the tab). Touch: the 25 plates play (C from note 48 + octave + transpose),
preset plates choose, ARP/HOLD/LEGATO chips toggle. Pads 1-4 preset, 5-7 ARP/HOLD/LEGATO, 8 arp mode, 9/10 octave
−/+, 11/12 rate −/+, 13-16 plates C E G C.

**FX** tabs SPRING · LEVELER · MIXER. SPRING enc MIX, DECAY, TONE, DRIP, F1-F3 `-`. LEVELER enc PEAK RD, GAIN, MODE,
ON; F1 ON, F2 LIMIT, F3 `-`. MIXER enc LEVEL, PAN, SEND of the selected strip + MASTER; A or a tap on a strip = the
track (cream frame); F6 SOLO. All: F4 STRIKE, F5 MUTE; F6 `-` except MIXER.

**SEQ GRID.** A step (SHIFT rotate), B its note (SHIFT octave), DATA pattern, PUSH = cursor step on/off. Enc FOLD,
CENTER, FM, DECAY (step latched: they lock it). F1 LOCK (latch the cursor step; A walks it; F1 again / F6 RELEASE /
RETURN lets go), SHIFT+F1 FOLLOW. F2 FILL while held (SHIFT+F2 stays on). F3 COPY, F4 PASTE*, F5 CLEAR*, F6 TRACK+;
SHIFT: COPY P, PASTE P*, CLEAR P*, TRACK-; step latched: COPY S, PASTE S*, NO LOCK*, RELEASE (* = SURE?/UNDO).
Touch: a step = on/off, a row number = that row, an overview row = that track. Pads: the 16 steps of the shown row;
hold a pad + enc 1-4 = lock; hold a pad + a key = its note.
**STEP.** A step, B note (SHIFT octave), DATA pattern, PUSH = on/off. Enc row 1 NOTE, VEL, LEN, MICRO; row 2 COND,
RETRIG, SLIDE, ACCENT. F1 LOCK, F2 PREVIEW, F3 NO LOCK*, F4 TYPE (note trig > lock trig > off), F5 `ROW 1>2`,
F6 STEP+. Touch: the strip.
**PATTERN.** DATA pattern, A track, B sound (MUTES mode: PUSH mute, SHIFT solo). Enc LENGTH, SCALE, SWING, TEMPO
(per-track mode: Tn LEN, Tn SCL). F1 BANK A-D (SHIFT back), F2 AT END/AT ONCE, F3 MUTES (cells 1-8 = mutes `M`/solo `S`,
9-16 = track), F4 CLICK, F5 BPM/PAT, F6 TRK LEN (SHIFT: master length). Touch: a cell, a mute dot (SHIFT solo).
Pads: the 16 patterns of the bank (MUTES: 1-8 mute, SHIFT solo; 9-16 track).
**SONG.** DATA / enc 4 row, PUSH / F6 GO, enc PATTERN (SHIFT by bank), REPEATS, MUTES (of the track in bold),
A track for MUTES, B sound. F1 SONG (PLAY runs the song), F2 LOOP, F3 INSERT, F4 DELETE*, F5 END, F6 GO. Touch: a row,
a dot = mute. Pads 1-8 = mutes of the row, 9-13 = the five visible rows.

## Checks (this pass)

- `sh tools/build.sh check`: **PASSED** (HOME ✓, Touch tab row 7 of 8 ✓, led-ring ✓, buttons 16 of 18, 60 s fuzz).
- `sh tools/test.sh`: ALL PASSED (26 checks incl. `nopads.json`). `sh tests/a11y/flash-check.sh`: PASSED.
- `sh tests/stubs_uiseq/test.sh`: PASS, 537 checks (new `test_a11y_flows`: SURE? arm / cancel by A / cancel by
  time / execute / UNDO / UNDO lapses; latched SHIFT = CLEAR P + UNDO across a SHIFT change; PASTE and song DELETE;
  legends of all SEQ tabs and ROUTER ± SHIFT; router CLR ALL + UNDO; STRIKE / MUTE keys; R15 two-tap jack; FOCUS
  items inside the body). The stub mirrors `rp_ui.c`'s confirm / undo semantics; the SHIFT tap timing itself lives in
  `rp_ui.c` (no native harness) and is shown by the tours (`03f`, `81`, `nb-07`, `nb-17`).
- Tours (all screenshots read): `build/out/fix1` (ui-tour, 44 shots, `draw_max_ms` 3.45), `build/out/fix2`
  (uiseq-tour, 52 shots, 3.75), `build/out/fix3` (nopads, 19 shots, 1.47).
