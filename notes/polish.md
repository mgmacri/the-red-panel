# POLISH – firmware vs. its documentation (16 Dec 2026)

The last pass before the deadline, on the operator-manual writer's list (`notes/manual.md`, "Inconsistencies"). Firmware
fixed where it was wrong, the manual where it had to follow. Nothing committed.

## Per item

| # | Item | Status | What / files |
|---|---|---|---|
| 1 | B overwrote the sound without warning | FIXED | **B browses.** `rp_ui.c`: `browse_to()` (B and the FOCUS stand-in on the header's sound name) – the first detent keeps a per-track snapshot (`brw[t].before`, + the pattern), each detent loads the next factory sound into the track (heard at once: pads, keys, STRIKE, sequencer) and toasts `<NAME> · UNDO RESTORES`. The **`UNDO SOUND` chip** (cream, black text + a back arrow, legend strip left of SHIFT; tap or FOCUS press, `FO_UNDO`) restores the snapshot with `put_words` – the same whole-word write the R05 UNDO uses for a sound – toast `UNDONE: SOUND AS BEFORE`. The offer lasts as long as the track holds exactly the sound the last detent loaded, in the same pattern (`rpui_sound_browsing`: a memcmp, no hooks in other files): auditioning, other pages, other tracks keep it; editing the browsed sound, a pattern change or the UNDO end it. **`EDITED`** tag (cream, black text) under the name in the header while the sound differs from the factory sound of its name (`rpui_sound_edited`). Legend default `B BROWSE` (also ROUTER SHIFT); every HOME row with B says "browse sounds (UNDO SOUND chip)". `rp_ui.h`: three new services. Header comment of `rp_ui.c` (dispatch step 8, layout 217–278 – manual item 11). |
| 2 | PLAY encoder 1 (CENTER) silent on 5 of 8 kit sounds | FIXED | **Rule: four fixed knobs, each a real parameter that acts on every sound: TILT, FOLD, DECAY, WOOD.** `rp_ui_pages.c` `PLAY_P[0] = RP_SCAN_TILT`, written through `rpui_param_turn` (locks, DAW: `scan_tilt` is `daw = 1`); TILT is applied to the sliders whatever S.MIX is (`rp_osc.c` 383–397). Measured (tools/render, note 50): CENTER 0 → 1 changed nothing on BONGO LO / WOODBLOCK / LOG BASS / KALIMBA / FOLD LEAD; TILT 0.5 → 0 lowered their centroid by 65–620 Hz, TILT → 0.6–1 thins them (fundamental down; −2 … −27 dB). HOME row, manual 3 / 4.1 / 5.1 / 5.8 / 6.2 / 13.1, QUICKSTART. |
| 3 | MASTER −1.1 vs −2.2 dB | FIXED | The code agreed (main.c: gain = knob², `rp_fx_format` reads 12.04·log2 = −2.2 dB at 0.88); only the table comment was wrong. `rp_fx_params.c:27` comment → `-2.2 dB (square law, main.c)` (**comment only, outside my file list – see below**); `main.c` taper comment now names the default (0.88 = −2.2 dB). Manual already said −2.2 dB (5.10, 9.4, screenshot). |
| 4 | PULSE RATE vs P.RATE | FIXED | MATRIX · SOURCES HOME: `P.RATE, P.MODE, R.RATE, SMOOTH` (`rp_ui_matrix.c`). Manual already used the screen names; glossary entry added for P.RATE / P.MODE / R.RATE. |
| 5 | New route +50 vs factory +40 | DOCS | The code agrees with itself: PUSH / a pad / a second tap plug a route at the amount it keeps; only a stored 0 (encoder 3 turned to 0, which unplugs) becomes +50; factory sounds keep +40 (PITCH +8) on unplugged routes; encoder 3 on an unplugged route starts from 0 (first detent ±2). HOME PUSH row: `the cursor route on / off at its kept amount (0: +50)`; code comment at `route_set`; manual 5.4 rewritten exactly. |
| 6 | SONG pads 9–16 vs 5 visible rows | FIXED | `rp_ui_seq.c`: pads 9–13 pick the five rows on the screen, 14–16 are dark and inert (lights + handler); the SONG panel now also says `PADS 9-13: ROWS`; HOME row. Rows further down: DATA / encoder 4 scroll the list (the pads follow). Manual 5.7 SONG, the limit row in 13.2 removed. |
| 7 | DRONE "self-cycling" but SUSTAINED | FIXED (sound) | Chose the self-cycling drone (it plays by itself from one held key / HOLD / an endless step; the cycle is gated, so note-off and STOP silence it – `rp_mod.c`, notes/voice.md). `rp_factory.c`: DRONE `E.MODE 0.5 → 1.0` (CYCLE), comment says why. test_factory PASS (demo mix −19.1 dBFS, song −19.7, quietest 250 ms −24.4). DRONE alone: A01 −21.4 → −23.8, A02 −20.9 → −23.5 dBFS RMS (swells about every 2 s, silent between). Manual 10.1 / 10.2 / 6.x. |
| 8 | Stale notes | FIXED | Marked "Correction 2026-12-16": `notes/fx.md` (PEAK 35 / master 0.8 → 0.44 / 0.88 = −2.2 dB), `notes/sound-qa.md` (DRONE was SUSTAINED, now CYCLE + new figures; its "A02 / song not done" and the route amounts had already been brought up to date by its owner when I read it), `notes/platform.md` (issue 9 superseded by OMNI / MULTI; issue 7 superseded by `RP.view`). |
| 9 | Manual + quick start | DONE | `docs/OPERATOR-MANUAL.md`: the "Careful with B" warning replaced by "B browses" (steps, chip, EDITED, four new screenshots), header / chip / controls / touch / FOCUS / accessibility tables, 4.1 (TILT, B + UNDO), 5.1 (TILT and the PLAY rule), 5.4 (routes, B), 5.7 (PATTERN / SONG B, SONG pads), 5.8 / 6.2 (TILT works at any S.MIX), 7.9, 10, 13.1, 13.2, glossary (Browse, EDITED, P.RATE …). `docs/QUICKSTART.md`: B and the PLAY knobs. Screenshots re-shot (`docs/manual-shots/gen_shots.py` + `copy.sh`: 4 new shots `play-edited`, `play-browse`, `play-browse-chip`, `play-browse-undone`; 38 PNGs now). |

## Tests

- **New `tests/stubs_uiseq/test_browse.c`** (+ `native_sdk.c`, recording no-ops for the SDK): the REAL `rp_ui.c` with
  the real pages, factory, edit, params, core. Edit FOLD, turn B twice, audition (STRIKE, pad, note, another page, 5 s),
  tap the drawn UNDO SOUND chip → **the edited sound back bit for bit** (memcmp of the whole `rp_sound`); one UNDO only;
  an edit of the browsed sound ends the offer; per-track snapshots; a pattern change hides it; EDITED appears / goes;
  legend says BROWSE; PLAY shows TILT FOLD DECAY WOOD, TILT acts on BONGO LO (S.MIX 0) and locks a latched step.
  57 checks, PASS. Picked up by `tools/test.sh` from its header (15 native tests now).
- `tests/stubs_uiseq/test_uiseq.c`: SONG pads 14–16 dark and inert, 9–13 pick the shown rows. 546 checks, PASS.

## Results

- `sh tools/test.sh`: **ALL PASSED (27 checks)** – 15 native, wasm32 warning check, build + vibe-check, 10 scripts
  (draw max ≤ 2.9 ms).
- `sh tools/build.sh check`: **PASSED**. `sh tests/a11y/flash-check.sh`: **PASSED** (FULL possum mouth 0.62 /s, lamp
  1.25 /s; CALM still). `sh tests/stubs_uiseq/test.sh`: PASS, 546 checks.
- `sh docs/manual-shots/copy.sh`: 44 shots, peak 0.73, no NaN, `draw_max_ms` 2.78 (one earlier run 4.37 – a single
  slow first frame; the re-run and every script stay under 3 ms). Looked at: play-idle, play-playing, play-focus,
  play-edited, play-browse, play-browse-chip, play-browse-undone, home-play, seq-song, seq-song-playing, matrix-sources,
  fx-mixer, HOME of ROUTER: nothing clipped or overlapping.

## Not done / chosen not to

- **The HARMONICS macro** (S.MIX raised together with CENTER) was not built: two parameters per detent would take two
  lock lanes per step, show one value for two, and jump on the first detent of a sound with S.MIX 0. TILT is one real
  parameter with one label. Its honest cost: to the right it thins the sound and makes it quieter (documented).
- **No soft key for the sound UNDO**: no F key is free on every page; the chip (tap / FOCUS) is the same on all pages.
  The R05 UNDO (key-bound, ends at any other action) was not reused because auditioning must not end the offer.
- **GRID encoder 2 is still CENTER** (lock target; the demo's marimba locks it); the manual's 13.1 row says where
  CENTER is silent.
- **Outside my files:** `rp_fx_params.c:27` – I changed its one comment (item 3 asks for exactly that, no code). Not
  touched: `notes/ui-fixes.md:258` (SPRING tab's first encoder called "MIX"; its "control scheme" also still says PLAY
  CENTER and SONG pads 9-13 by the old logic), `notes/manual.md` (34 PNGs, the inconsistency list), `docs/TAXONOMY.md`
  (chip / badge / latch, plus now browse / EDITED) – the other agent's or the writer's files.
- DRONE's sustain time / level were not re-voiced (only E.MODE changed, as briefed); nobody has listened to the new swells.
