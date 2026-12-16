# UI-SEQ – the SEQ (K6) and MATRIX (K3) pages

## What was built

| File | What |
|---|---|
| `firmware/red-panel/rp_ui_seq.c` | `RP_PG_SEQ`: tabs GRID · STEP · PATTERN · SONG |
| `firmware/red-panel/rp_ui_matrix.c` | `RP_PG_MATRIX`: tabs ROUTER · SOURCES · SVS |
| `tests/stubs_uiseq/test_uiseq.c` + `native_ui.[ch]` + `test.sh` | native test (ASan / UBSan) of both pages' control logic, 324 checks |
| `tests/stubs_uiseq/build.sh` | private wasm build: default = every real module, `stub` = the pages + real UI core on a toy engine |
| `tests/stubs_uiseq/stub_*.c` | toy engine / fixed demo project (factory, edit, seq, fx params, comp, pages, main) |
| `tests/scripts/uiseq-tour.json` (from `tests/stubs_uiseq/gen_tour.py`) | wasmtest tour: every tab, pads, hold + lock, routes, touch, no-pads path, 35 screenshots |
| `notes/ui-seq-contract.md` | contract issues for the integrator |

Run:

```sh
sh tests/native/wasmcheck.sh firmware/red-panel/rp_ui_seq.c firmware/red-panel/rp_ui_matrix.c
sh tests/stubs_uiseq/test.sh                                   # PASS ui-seq: 324 checks
sh tests/stubs_uiseq/build.sh && mkdir -p build/private/rp-ui-seq-out && \
  node sdk/tools/wasmtest.mjs build/private/rp-ui-seq.wasm tests/scripts/uiseq-tour.json build/private/rp-ui-seq-out
sh tests/stubs_uiseq/build.sh stub    # -> build/private/rp-ui-seq-stub.wasm, same script, out dir rp-ui-seq-stub-out
```

Screenshots (all reviewed): `build/private/rp-ui-seq-out/*.png` (the real firmware, all modules as of this writing) and
`build/private/rp-ui-seq-stub-out/*.png` (the fixed demo project: every glyph state at once). `vibe-check` on the
private wasm passes everything except "firmware.json not found" (a private-build artefact).

## CONTROL SCHEME (the manual is written from this)

Global on both pages (the core's, never overridden): K1–K6 pages, RETURN = PLAY page, HOME = this overview, ◀ ▶ = tab,
PLAY / STOP / REC, OCT − / +, SHIFT, a tap on a tab, DATA = pattern (cued) except on SONG.

### SEQ · GRID (K6, first tab)

Display: the selected track's 64 steps as 4 rows of 16; the row the pads show is framed and its number reversed.
Right: all 8 tracks × the 16 steps of that page (tap a row = select the track; a muted track is struck through).
Under it a status line (step, note, velocity, condition, +LOCKS · track length, scale, FOLLOW).

Step glyphs (shape, not only colour): off = dark cell (beats 1/5/9/13 lighter) · note trig = solid block in the track's
colour · accent = full-height block with a cream cap · lock trig (no note) = hollow yellow frame · trig with
parameter locks = yellow corner flag · conditional trig = black hole in the block · slide = a cream tail to the right ·
steps beyond the track length = dimmed. Playhead = pointer above + thin frame (moves, never blinks) · cursor = bar
under the step · held step = thick yellow frame + `HOLD` tag (and `LOCK Sn` in the header).

| Control | Does |
|---|---|
| Pads 1–16 | the 16 trigs of the shown page. Tap = trig on / off (off takes the step's locks with it) |
| Hold a pad | that step is HELD: encoders 1–4 write parameter LOCKS, a key / MIDI note sets its note (and is heard), F3 / F4 copy / paste the step, F5 = LOCK− (clear its locks). Releasing after any of that does NOT toggle the step. Locking an empty step makes it a lock trig |
| A | cursor step (within the track length; the page follows) · SHIFT + A = rotate the whole track left / right |
| B | the cursor step's note (SHIFT: octaves). On an empty step the first click places a note |
| DATA push | cursor step on / off |
| ENTER | hold / let go the cursor step (a latch). While latched the values of EVERY page write that step's locks; A walks the latch along |
| Encoders 1–4 | FOLD · CENTER · FM · DECAY of the track's sound – or, with a step held, that step's locks |
| F1 `PAGE n` | next page of 16 (within the length) · SHIFT + F1 = FOLLOW the playhead on / off (lit) |
| F2 `FILL` | FILL while held |
| F3 `COPY` / F4 `PASTE` / F5 `CLEAR` | the track (steps + locks + sound; CLEAR: steps + locks) · with SHIFT: the pattern · with a step held: the step / `LOCK−` |
| F6 `TRACK+` | next track (SHIFT: previous) · with a step held: `LET GO` |
| Touch | tap a step = toggle it; tap a row of the overview = that track |

A pad still held when you leave the page (K key) stays held as a latch – that is the quick way to lock a step from the
SOUND / GATE / MATRIX pages; ENTER or `LET GO` back on SEQ releases it.

### SEQ · STEP

The cursor / held step in detail: its page as a strip (tap = choose), type (NOTE TRIG / LOCK TRIG / OFF), note,
velocity, both value rows in words (▶ marks the row on the encoders), and the list of its parameter locks with values.

| Control | Does |
|---|---|
| Encoders 1–4, row 1 | NOTE (SHIFT octaves; places a note on an empty step) · VEL (SHIFT ×10) · LEN in ¼ steps, up to INF (SHIFT whole steps) · MICRO −23…+23 / 24 of a step |
| Encoders 1–4, row 2 | COND (trig condition: FILL, PRE, NEI, 1ST, %, A:B …) · RETRIG (OFF, 1/8 … 1/64T) · SLIDE on / off · ACCENT on / off |
| F1 `ROW 1/2` | flips the two rows |
| F2 `PREVIEW` | plays the step with its locks |
| F3 `LOCK−` | clears the step's parameter locks |
| F4 `TRIG` | cycles note trig → lock trig → off |
| F5 `STEP−` / F6 `STEP+` | cursor |
| Pads, A, B, DATA push, ENTER | as on GRID |

### SEQ · PATTERN

Left: the 4 × 4 mirror of the pads. Right: the playing pattern, what is cued (NEXT), the modes, and the eight mutes
(solid = plays, ring = muted, S = solo; tap = toggle).

| Control | Does |
|---|---|
| Pads 1–16 | the 16 patterns of the bank: used = red, playing = cream with ▶, cued = yellow frame + ▷ (pulses gently), empty = hollow |
| F1 `BANK A` | bank A → B → C → D (SHIFT: back) |
| F2 `CUE` / `NOW` | change at the pattern's end / at once |
| F3 `MUTES` | pads become: 1–8 mute (SHIFT = solo), 9–16 select the track. Without pads: A = track, DATA push = mute (SHIFT solo) |
| F4 `METRO` | metronome |
| F5 `PAT BPM` | tempo per pattern on / off |
| F6 `PER TRK` | per-track length + scale on / off |
| Encoders 1–4 | LENGTH (1–64, SHIFT ×16) · SCALE (1/8x … 2x) · SWING (50–80 %) · TEMPO (30–300, SHIFT 0.1). With PER TRK on, 1 / 2 are the selected track's own (`T3 LEN`, `T3 SCL`); hold SHIFT for the master's (`M.LEN`, `M.SCALE`). TEMPO is the pattern's when PAT BPM is on |
| DATA / A / B | global: pattern (cued) / track / sound |

### SEQ · SONG

The row list: ▶ playing row · number · pattern · ×repeats (the playing row shows `2/4`) · eight dots (solid = plays,
ring = muted) · `END` flag; rows after END are dimmed. The last line is "end of the song".

| Control | Does |
|---|---|
| DATA (or encoder 4) | row cursor |
| Encoder 1 / 2 / 3 | PATTERN (SHIFT: by bank) · REPEATS 1–64 · MUTES of the selected track in this row (right = plays, left = muted; A chooses the track) |
| Pads 1–8 / 9–16 | the row's mutes / pick one of the visible rows |
| F1 `SONG` | PLAY runs the song / loops the pattern |
| F2 `LOOP` | the song starts over at its end |
| F3 `INSERT` | a new row after the cursor (the current pattern, ×1) |
| F4 `DELETE` | the cursor row |
| F5 `END` | END flag on this row (only one row carries it) |
| F6 `GO` (also DATA push, ENTER) | the song jumps to this row (turns SONG on) |
| Touch | tap a row = select; tap a dot of the selected row = mute |

### MATRIX · ROUTER (K3, first tab)

Eight sources (rows, each with its colour chip and a live bar / lamp) × eight destinations (columns), per track.
Jack = route: ring = OFF, solid with a cream pin = ON; next to an ON jack a bar grows UP for + and DOWN for −, its
length = |amount|. Blue jacks = control voltages, orange = the pulser. The cream frame is the 4 × 4 window the pads
cover; the small frame with side marks is the cursor route (yellow and thick while its pad is held).

Pad order assumed: pad 1 top left, row by row (vibe.h "pad 0 top left, row by row") → pad row / column = row / column
inside the frame.

| Control | Does |
|---|---|
| Pads | tap = that route on / off (a new route starts at +50) · hold + encoder 3 = its amount (no toggle on release) |
| Encoder 1 or A | source (cursor row) – the window follows |
| Encoder 2 or B | destination (cursor column) |
| Encoder 3 | AMOUNT −100…+100 in steps of 2 (SHIFT 1); moving off 0 plugs the route, reaching 0 unplugs it |
| Encoder 4 | the window up / down, with SHIFT left / right (the cursor stays inside) |
| DATA push / ENTER | cursor route on / off |
| F1–F4 `TOP L` `TOP R` `BOT L` `BOT R` | the window to that quarter (lit when there) |
| F5 `CLEAR` | cursor route off + amount 0 · SHIFT: `CLR ALL` routes of the track off |
| F6 `INVERT` | ± of the cursor route |
| Touch | tap a jack = plug / unplug |

Pad lights: ON routes in the source's colour (ENV yellow, MOD blue, RANDOM violet, PULSER orange, PRESS green, KEY
white, SVS red, PRESET silver), brightness 35–100 % by |amount|; OFF dark; the cursor route whitened / cream.

### MATRIX · SOURCES

Scrolling scopes of the PULSER and the RANDOM source, and the ENV TRIG switch.
Encoders: P.RATE · P.MODE (OFF / FREE / SYNC) · R.RATE · SMOOTH. F1 / F2 / F3 = ENV TRIG `KEY` / `PULSER` / `BOTH`
(or tap the switch). F6 `TRACK+` (SHIFT −). Pads 1–8 = track.

### MATRIX · SVS

Five stage sliders with a lamp over the stage that is up; unused stages (STAGES 3 / 4) greyed with "−".
Encoders: row 1 = SVS 1–4; row 2 = SVS 5 · STAGES · CLOCK. F1 `ROW 1/2` flips (or tap a slider), F2 `STAGES` 3 → 4 → 5,
F3 `CLOCK` KEY / PULSER (both also by tap), F6 `TRACK+`. Pads 1–8 = track.

All SOURCES / SVS values are ordinary track parameters: with a step held / latched they write LOCKS (frame + `L`).

## Decisions and why

- **Toggle on release, not on press.** Holding a trig to lock it must not delete it; any edit while a pad is down
  cancels that pad's toggle (tracked per pad, so two held pads behave).
- **One edit target** for GRID and STEP: held step > latched step > cursor. ENTER's latch is what makes parameter locks
  possible on a VIBE Box and from the other pages.
- **GRID's four values are fixed** to FOLD · CENTER · FM · DECAY (the most "West Coast" things to lock per step); every
  other parameter is locked from its own page with the step latched.
- **The cursor always lives inside the pad window** on the router (each drags the other), so pads and encoders can never
  point at different places off-screen.
- **Amount 0 = unplugged.** Encoder 3 creates a route by leaving 0 and removes it by returning to 0; pads create at +50.
- **Soft-key switches write the sound, not a lock** (ENV TRIG, STAGES, CLOCK via F keys / tap); the encoders on the same
  values go through `rpui_param_turn` and so can lock.
- **Accessibility:** every state has its own shape (see the glyph list), lettering on red panels is cream only, the one
  blinking thing is the cued pattern's small pointer (the core's 1.25 Hz, two levels), scopes scroll, positions are
  the same on every tab. HOME lists are held to 11 rows so `vg_controls` keeps one wide column (two columns cut the
  text at ~22 characters).
- Draw and touch share their geometry macros (`GX/GY`, `PX/PY`, `SONG_Y`, `RCX/RCY`, `SVS_X`).

## Known gaps

- Pad LIGHTS are verified by the native test only (colour / level / all 16 set), not seen on hardware.
- The SVS "stage up" lamp is inferred from the output value (ST does not carry the stage) – equal sliders can mislead.
- GRID's lockable four are not user-assignable. No per-step probability shortcut, no step-range copy, no pattern
  naming, no song-row copy. Mutes are global (RP.mute), not per pattern.
- FOLLOW, CUE / NOW, MUTES mode, the bank shown and the router window are UI state, not stored with the project.
- SVS sliders / scopes do not take touch drags (tap only); drags in the four value columns work through the host.
- The native test and its stand-ins live in `tests/stubs_uiseq/` (my ownership) rather than `tests/native/`.
- Test / stub files have a few lines over 140 columns (the two firmware files have none).

## CPU

Control flow only. `draw_ms` 0.2 ms mean, < 4 ms max in wasmtest (whole frame incl. core). No per-pixel loops; the
router draws ~200 primitives, the grid ~250. The SOURCES scopes are 2 × 104 line segments.
