# UI and accessibility review – THE RED PANEL (480 x 320)

Read-only review. Nothing in `firmware/`, `docs/` or `sdk/` was changed.

**Evidence.** `build/red-panel.wasm` (built 18:43 UTC) ran the two tours (`build/out/rev1/`, `build/out/rev2/`) plus three
extra scripts I generated (`build/out/rev3/gen.mjs`, `gen2.mjs` -> `extra.json`, `run.json`; shots in `build/out/rev3/` and
`build/out/rev3/run/`). Every screenshot was looked at. Contrast ratios are WCAG 2.1, computed from the `RPC_*` values
in `rp_ui.h` (and measured from pixels for the SDK's HOME overview). `file:line` refers to the sources as they stood at
18:51 UTC; other agents were editing the UI files while I worked (line numbers moved by up to 14 between my first read
and the last check), so re-grep before fixing. Behaviour was re-confirmed after the edits.

**Platform facts the findings lean on.** The VIBE Box has no keys, no pads, **no ENTER and no LEFT / MENU / RIGHT**
(`sdk/HARDWARE.md`, SRS 4.1). It has a touch screen, encoders 1-4, A, B, DATA (+ push), F1-F6, K1-K6, SHIFT, OCT -/+,
RETURN, HOME, transport. With `VF_ON_HOLD` FOCUS is entered by holding ENTER **or DATA pressed** for 0.6 s
(`sdk/sdk/include/vibe_gfx.h:73`). Fonts: SMALL/BOLD 14 px, MED 15 px, BIG 22 px (`vibe_gfx.h:11-14`); nothing in the UI
uses a smaller size.

Severity: **blocker** = breaks a Must requirement for a whole class of players or risks harm; **major** = a Must/Should
requirement fails or a task is hard; **minor** = polish, fixable in minutes.

## Findings (most severe first)

| ID | Sev | Where | What is wrong (evidence) | Fix |
|---|---|---|---|---|
| R01 | blocker | SEQ GRID/STEP, `rp_ui_seq.c:542` (pad hold), `:637-640` (ENTER latch) | **Parameter locks cannot be written on the VIBE Box.** `UI.held_step` is set only by holding a pad or by ENTER; the Box has neither. `rev2/02-seq-grid-hold-lock.png` is a pad hold; `rev2/03-seq-grid-latched.png` and the tour's "no-pads path" press ENTER (button id 9), which the Box lacks. Known as OI-19; still open and breaks NFR-A11Y-005 (Must). | Factor lines 637-640 into `latch_toggle()`. Call it from ENTER and from `VB_DATA_PUSH` when `tab == T_STEP` (F4 TRIG already switches the trig on/off there). Add the hint `DATA = HOLD STEP` to the STEP panel (free space at `rp_ui_seq.c:259-262`). The existing `HOLD` tag and `LOCK Sn` badge already show the state. |
| R02 | blocker | PLAY `rp_ui_pages.c:94,98`; header `rp_ui.c:399`; pad lights `rp_ui.c:443`; `main.c:277-279`; `rp_lpg.c` glow | **Audio-reactive animation is faster than 2 Hz and large.** The 88 px possum on PLAY (and the 32 px one in every header) and the vactrol lamp follow `ST.glow` / `ST.peak` with an **instant attack** (peak is a block max; fall is 0.3 s). Measured on the default pattern A01 at 108 BPM (`rev3/run/run-00..59.png`, 40 ms apart): the big possum changes 1,700-3,000 px between two frames at about 4 bursts per second (frames 0, 10, 17, 20, 32, 39, 45, 49, 59); the lamp circle flares every 10-14 frames (about 2-2.5 Hz). Faster tempos or retrigs scale this up. Pad LEDs get the same level. Violates NFR-A11Y-003 (Must) and -010; OI-07 "switchable to a still pose" is not implemented anywhere. | Add one helper in `rp_ui.c`: `float rpui_calm(float *state, float x)` = one-pole with rise tau >= 250 ms and fall tau 400 ms, dt taken from `rpui_ms()`. Route `g`, `pk`, header `m`, `default_pads` glow and the ENV/LPG lamps through it. Add a persisted `RP.ui_calm` flag (F3 on PLAY is a duplicate of K3 - replace it with `CALM`) that freezes the possum at mood 0 and lamps at fixed level. ~40 lines. |
| R03 | major | FOCUS: sound, pattern, track and grid cells. `rp_ui.c:558-560` (A/B/DATA defaults), `rp_ui_seq.c` has no `vf_*` call | **Not everything is reachable with DATA + one button.** No control for the sound exists on screen (B only). While FOCUS is on DATA walks controls, so the pattern cannot be chosen. The track can only be chosen on PLAY (tab row is a `vf_button`) or by SEQ's F6. SEQ step cells, pattern cells, mute dots, song rows and mixer strips are not focus items. `rev3/13..16-focus-seq-grid-*.png`: focus visits tabs, 4 values, 6 soft keys and nothing else. NFR-A11Y-004 (Must). | PLAY: wrap the big name in `vf_encoder(VE_B, 10, 70, 306, 60)` and the header badge in `vf_encoder(VE_A, 104, 4, 152, 30)` (ENTER then makes DATA turns arrive as B / A). Pattern: add `vf_encoder(VE_DATA, ...)` over the header pattern name. Four lines each; the existing `global_defaults` code then does the work. |
| R04 | major | SHIFT: `rp_ui.c:594`; SEQ `rp_ui_seq.c:605,646,651-663,668`; MATRIX `rp_ui_matrix.c:176,196`; `rp_ui_seq.c:462` | **SHIFT has no indicator and none of its jobs has a latched alternative.** `rev3/19-sound-shift-held.png` shows SHIFT held on SOUND: nothing changes on screen, although SHIFT makes every encoder 4x finer. On SEQ only the soft-key captions change (`rev3/18-seq-shift-held.png`). Only reachable with two hands: FOLLOW (SHIFT+F1), pattern copy / paste / clear, TRACK-, rotate track (SHIFT+A), solo on PATTERN, master length with PER TRK, CLR ALL routes, route window columns, SHIFT+PLAY continue. NFR-A11Y-011 (Must). | Make SHIFT sticky: in `rp_ui.c:594`, a SHIFT press that is released with no other event in between toggles `UI.shift_latched`; `UI.shift = down || latched`; it clears after the next non-SHIFT button. Draw a cream `SHIFT` badge at x 400-440, y 36 (under the transport box) whenever `UI.shift`. ~25 lines. |
| R05 | major | SEQ GRID `rp_ui_seq.c:655-664`; SONG `:814`; MATRIX `rp_ui_matrix.c:200,203` | **Destructive actions run on one press.** `CLEAR` (whole track), `SHIFT+CLEAR` (whole pattern), `PASTE` (overwrites the track), song `DELETE`, router `CLEAR`/`CLR ALL`. CLEAR sits between PASTE and TRACK+ (`rev2/01-seq-grid.png`). `rev3/21-seq-clear-toast.png`: the toast is the only trace; no undo. NFR-A11Y-012 (Should, but on a sequencer a lost pattern is a lost session). | One shared `confirm(int id)`: first press stores `id` and `rpui_ms()+3000`, relabels the key `SURE?` (lit); the same key again inside 3 s runs the action; anything else cancels. Wire it for the five actions. ~20 lines. |
| R06 | major | A / B / DATA: `rp_ui_matrix.c:171-172` (ROUTER), `rp_ui_seq.c:596-604` (GRID, STEP), `:782-786` (SONG DATA) | **A = track, B = sound, DATA = pattern is broken on three pages with no on-screen cue.** ROUTER: A/B move the cursor; there is no TRACK key there (F5 CLEAR, F6 INVERT) so the track cannot change without touch (`rev2/21-mtx-router.png`). GRID/STEP: A = step, B = note, so the sound cannot be changed. SONG: DATA = row. NFR-A11Y-006 (Must); UI-GUIDE item 2 allows the A = step convention only for the sequencer. | Print a one-line key legend in the free strip under the grid / router (`A STEP  B NOTE`, `A SOURCE  B DEST`, `DATA ROW`) in `RPC_DIM` small at y 183 (the status line has room). ROUTER: `SHIFT + A` = track, `SHIFT + B` = sound (both unused there). |
| R07 | major | `rp_ui.c:369-374` badge; `rp_ui_seq.c:605-607,892` | **`LOCK S3` is shown when the encoders do not lock.** On the STEP tab with a step held the header says `LOCK S3` and the help says "the four values ... LOCK that step", but the encoders write NOTE / VEL / LEN / MICRO (`step_turn`, line 607) and the locks list on the right is read-only (`rev2/10-seq-step-held-locks.png`). Same control, different job, wrong cue. | In `draw_header`, if `UI.page == RPP_SEQ && UI.tab[RPP_SEQ] == 1` draw the badge as `STEP S3`. HELP row 2: "GRID: the four values LOCK the held step; STEP: they edit it". |
| R08 | major | HOME text: `rp_ui_pages.c:60,68,351,360,364,373,553,689`; `rp_ui_seq.c:891-902`; `rp_ui_matrix.c:420-431` | **HOME overviews are wrong or missing for the Box.** (a) "ENTER held: FOCUS" - the Box has no ENTER; OI-08 asked for "hold DATA" and was closed without changing the text (`rev1/05-home-play.png`, `rev3/01-home-gate.png`). (b) "TABS or < >" - no LEFT/RIGHT on the Box (`rp_ui.c:502`). (c) KEYS, FX, SEQ and MATRIX have no FOCUS row at all. (d) one screen for 4 SEQ tabs: FILL (F2), FOLLOW, CUE/NOW, MUTES mode, LOCK-, LET GO, SHIFT are not explained (`rev2/20-seq-help.png`). (e) SEQ "HOLD A PAD ... LOCK" is false on STEP (R07). (f) Names differ from the screen: PLAY help "scan center, gate decay" vs `CENTER`, `DECAY`; FX help "mix" vs `SPRING` (`rp_fx_params.c:15`). NFR-A11Y-008, -013. | Replace with `"FOCUS", "hold ENTER or DATA 0.6 s: DATA walks, ENTER uses"` and `"TABS", "tap a tab (or < > where fitted)"` everywhere (in the 11-row pages, merge the two PADS rows). SEQ: build the help from the open tab (`UI.tab[RPP_SEQ]`) - four short tables. Use the on-screen abbreviations. |
| R09 | major | Toast `rp_ui.c:85` (1100 ms), `:431-433` (box x 102-382, y 2-35), `:174` | **Toasts too short, cover the header, and carry facts nowhere else shown.** 1.1 s is under the 1.5 s limit. The box hides track badge, sound name / `LOCK Sn`, pattern + cue blink and BPM (`rev2/03-seq-grid-latched.png`). Facts only in a toast: `OCTAVE n` on every page except KEYS (`rev3/11-play-oct-up-toast.png` shows it, `rev3/12-play-after-toast.png` shows nothing), `NO FREE LOCK LANE` (the lock write silently fails, `rp_ui.c:174`), `TRACK / PATTERN / STEP COPIED / PASTED / CLEARED`, `LOCKS CLEARED`, `SONG FULL`. NFR-A11Y-009 (Must). | `toast_until = rpui_ms() + 2200u`. Draw the toast only in x 150-382 (keeps T-badge and BPM visible) and queue a second message instead of overwriting. Show `OCT -1` as a small cream tag at x 340, y 28 when `RP.keys.octave != 0`. Lane-full: draw a yellow `LANES FULL` tag next to `HOLD` while `rp_edit_lock_set` has failed for this step. |
| R10 | major | KEYS `rp_ui_pages.c:441-460` (drawn), `:488-535` (no `VIBE_EV_TOUCH`), `rp_ui.c:554-577` (`global_defaults` returns 1 for every touch) | **The "TOUCH KEYBOARD" does not take touch.** 25 plates, four preset plates and three chips look like buttons (`rev1/40-keys-arp.png`) but a tap does nothing (`rev3/06-keys-touch-plate.png`: tap on a plate, no change). On the Box this is the only on-screen way to play pitches other than F4 STRIKE (last note). | In `keys_event` add a `VIBE_EV_TOUCH` branch: DOWN/UP on x = `BX+11+i*17+...` (same maths as the draw loop) sends `RP_CMD_NOTE_ON/OFF` like pads 13-16 (`:512-523`); plates at `BX+12+i*50, BY+78` call `keys_preset(i)`; chips at `BX+216/294/372, BY+96` call `keys_toggle(0..2)`. |
| R11 | major | Text contrast, see table below: `rp_ui_seq.c:229,289,341,395,400`; `rp_ui.c:389` | **Text pairs under 4.5:1.** Overview track numbers in track colour (blue 4.10, red 4.16, violet 3.95 on `RPC_BG`); black text on track-colour pads in MUTES mode (blue 4.18, red 4.24, violet 4.02); the 14 px bold yellow lock values on the STEP tab (4.09 on `RPC_PANEL`); `RPC_DIM` row numbers / hint on the selected song row (3.67 on `RPC_PANEL_DK`); the cue name in its "off" phase (1.79). `rev2/01-seq-grid.png` (numbers 2 and 6), `rev2/13-seq-pattern-mutes.png`, `rev2/34-seq-step-with-locks.png`, `rev2/17-seq-song.png`, `rev2/12-seq-pattern-cued.png`. The notes claim "no text sits on a track colour". | `:229` use `vg_mix(RPC_TRACK[k], RPC_CREAM, 0.35f)` (6.4-6.8). `:341` draw the number in `RPC_CREAM` on `RPC_CELL` with a 4 px track-colour bar at the left. `:289` use `RPC_CREAM` (the yellow bar at `:287` already marks it). `:395,:400` use `RPC_CREAM` when `sel`. `rp_ui.c:389` off-phase colour `vg_mix(RPC_CREAM, RPC_PANEL, 0.5f)` is still only 2.4: keep the text constant and pulse the frame (`rp_ui.c:387`) instead. |
| R12 | major | Graphics under 3:1: `rp_ui_seq.c:143,366-367,408-409,322`; `rp_ui_matrix.c:93`; `rp_ui.c:232`. | **Essential marks fail 3:1.** Step cells (`0x2B0F0D` / beat `0x4A1D19` on `RPC_BG`: 1.09 / 1.38) - the tap targets of the main control are nearly invisible (`rev2/01-seq-grid.png` rows 17-49). Router OFF rings (blue 2.12 on `RPC_CELL`). Pattern-tab mute dots drawn straight on the red panel: blue 1.40, red 1.42, violet 1.35, green 2.21, orange 2.67; muted ring `RPC_DIM` 2.05 (`rev2/13`). Song dots on the selected row: blue 2.51, red 2.54, violet 2.41. Used pattern cell vs empty: 2.69 (`rev2/11`). Value-bar slot black on panel: 2.99 (0.01 short); selected mixer strip slot 1.67 (`rev1/52-fx-mixer.png`). | Step cell: add `vg_frame(x, y, w, h, 1, vg_mix(RPC_DIM, RPC_BG, 0.3f))` (3.46:1) in `draw_step` when the step is in length. Ring: `vg_mix(col, RPC_BG, 0.1f)` (3.22). Mute dots: add a 1 px `RPC_CREAM` outline (5.5) to both states. Song dots: draw selected-row ground as `RPC_CELL` and mark the row with the cream frame it already has. Used pattern: add a 4 px cream dot. |
| R13 | major | SOURCES `rp_ui_matrix.c:238-240,219-231` | **The scopes scroll by frame, and move while idle.** One sample is pushed per `vibe_on_draw`, so the scroll speed (104 samples) is whatever the host's frame rate is: 3.4 s across at wasmtest's 31 fps, 1.7 s at 60 fps. With transport stopped and no note, the RANDOM scope keeps scrolling: 439 and 564 pixels differ between `rev3/03`, `04`, `05-src-idle-*.png` (nothing else on screen changes). Contradicts "nothing moves in silence" (notes/ui-core.md). | Push a sample every 25 ms of `rpui_ms()` (`if (now - last >= 25) { ...; last += 25; }`) and draw the scope static unless `ST.playing` or a voice sounds. |
| R14 | minor | Soft keys `rp_ui_pages.c:329,647,652,657` (blank), `rp_ui_seq.c:505-519`, `rp_ui_matrix.c:322` | **Blank and cryptic captions.** UI-GUIDE: every F key carries a caption. Blank: F1-F3 on SCAN / TIMBRE / SPRING / MIXER, F3 on LEVELER, F6 on most, F4-F5 on SOURCES / SVS (`rev1/12-sound-scan.png`, `rev1/50-fx-spring.png`). Cryptic: `LOCK-`, `LET GO`, `CPY STP`, `PST STP`, `CLR PAT`, `PAT BPM`, `PER TRK`, `METRO`, `ROW 1`/`ROW 2`, `TOP L`...`BOT R`, `TRIG` (three meanings: cycle trig type on STEP, ENV TRIG source on GATE, STRIKE elsewhere). `PAGE 1` shows the current page, not the action; `CUE` / `NOW` shows the mode, not the action. | Rename (<= 7 chars): `LOCK-` -> `NO LOCK`, `LET GO` -> `RELEASE`, `TRIG` (STEP) -> `TYPE`, `PAT BPM` -> `BPM/PAT`, `PER TRK` -> `TRK LEN`, `CUE`/`NOW` -> `AT END`/`AT ONCE`, `PAGE 1` -> `PG 1>`. Fill blank keys with `STRIKE`/`MUTE` mirrors or a dim `-` so a dead key is visibly dead. |
| R15 | minor | Touch targets: router `rp_ui_matrix.c:86-88,184` (44 x 14 px cells); overview `rp_ui_seq.c:168-169,621` (13 px rows); step cells 16 x 21 (`:165-166`) | **Targets under about 24 px.** A router tap both moves the cursor and toggles the route, so a slip silently changes the patch (`rev2/22-mtx-router-hold-amount.png`). | Router: first tap only moves the cursor, a second tap on the same cell toggles. Overview rows: keep, but ignore taps when `y` is within 2 px of a row edge. |
| R16 | minor | Router amount mark `rp_ui_matrix.c:125-127` | **Sign unreadable for small amounts.** `h = 1 + |a| * 5 / 100` is 1 px for |amount| < 20, so + and - differ by one pixel above or below a 1 px baseline (`rev2/22` crop). | Draw a 5 x 4 px triangle up or down (`vg_tri`) whose height is `3 + |a| * 3 / 100`. |
| R17 | minor | FOLLOW `rp_ui_seq.c:197,505`; CUE/NOW `rp_ui.c:549` | **Weak mode indicators.** FOLLOW = F1 inverted while its caption still says `PAGE 1`, plus a `RPC_DIM` 14 px word at the far right (`rev3/20-seq-follow-on.png`). `NOW` mode only affects pads and touch; DATA always cues (`rp_edit_select_pattern(p, 0)`), so the mode line "CHANGE: AT ONCE" is untrue for DATA. | Caption `FOLLOW` while on (`cap[0]`); make `turn_pattern` pass `now_mode` (export it as `UI.cue_now`). |
| R18 | minor | Muted tabs `rp_ui.c:416-418` | **Strike-through crosses the glyphs.** The 2 px rule at `RPL_TAB_Y+13` runs through the middle of `T1`...`T8` (`rev1/70-play-focus.png`, crop). The X already carries the state. | Delete line 418; draw the label in `RPC_DIM` instead. |
| R19 | minor | `rp_ui_pages.c:612-614` (leveler); `:96` (LOWPASS); `rp_ui_matrix.c:111` | **Overlaps.** The needle runs through `dB` at rest (`rev1/51-fx-leveler.png`). `LOWPASS` (centred at x 346) starts at x 319, one pixel left of its panel (`rev1/71-play-touch-t6-sound.png`). Bold `RANDOM` touches the live bar at x 69 (`rev2/22`). | Leveler: text `GAIN RED.  dB` at x `BX+100`, left of the needle's rest position. LOWPASS: `VG_LEFT` at x 330. Router: bar x 78. |
| R20 | minor | SVS `rp_ui_matrix.c:293` | **Locked slider cap = colour only.** A locked stage turns yellow, which is also stage 4's own cap colour (`rev2/33-svs-locked.png`; the `L` tag only appears on the four encoder cells). | Draw a 6 px `RPC_LOCK` triangle flag on the cap's corner (as `draw_step` does) and keep the cap colour. |
| R21 | minor | PATTERN / SONG identity `rp_ui_seq.c:377-410` | **Song dots have no track numbers.** Eight dots per row identified by colour and position only; the selected track gets a 2 px underline (`rev2/17-seq-song.png`). NFR-A11Y-001 (track identity needs a number). | Print `T3` (14 px) in the SONG panel at (350, 153) while no song is playing, and `1 2 3 ... 8` in `RPC_DIM` above the first row dot column inside the panel. |
| R22 | minor | STRIKE/MUTE absent on SEQ and MATRIX (`rp_ui_seq.c:505-519`, `rp_ui_matrix.c:322`) | The F4 STRIKE / F5 MUTE positions the other pages teach are reused for COPY / PASTE / CLEAR / BOT R, and on ROUTER there is no way to hear an edit without leaving the page. | STEP tab already has `PREVIEW`; give ROUTER `SHIFT+F6` = STRIKE and SOURCES / SVS F4 = STRIKE (blank today). |
| R23 | minor | Test gap | NFR-A11Y-005's verification, `tests/scripts/nopads.json`, does not exist (`ls tests/scripts`). The tour's no-pads path uses ENTER (R01). | Add a Box-profile script (`"device": {"pads": 0, "keys": 0}`): no ENTER, no LEFT/RIGHT; tabs by touch, latch by DATA push. |
| R24 | minor | Header `rp_ui.c:373-374` | Sound names longer than 11 characters are cut silently (no ellipsis). Factory names are <= 10, so only user names are hit. | Append `.` when cut. |

### Notes on the platform checks that came out clean or only partly open

- Start page PLAY shows the sound name large and the four values; RETURN always returns (`rp_ui.c:501`). OK.
- HOME overview exists for all 7 pages (`rev1/05,17,43,53`, `rev2/20,31`, `rev3/01`). It is per page, not per tab (R08).
- Every tab answers a tap (`rpw_tabs_hit_test`, `rp_ui.c:493`) and is a `vf_button`; track badge tap cycles the track (no visual hint). SONG rows and PATTERN cells answer taps. Mixer strips do not (known gap in `notes/ui-core.md`).
- `vibe_led_ring` is set for the four value columns (`rp_ui.c:247`); A, B and DATA never get a ring (nit).
- The HOME overview's own right-hand hint ("HOME / back - HOME 1 s: all firmwares") measures about 3.1:1 (SDK-drawn, not fixable here).

## Contrast table

Ratios are WCAG 2.1 relative luminance, computed from the `rp_ui.h` constants. Large = 22 px (`VG_BIG`). Failing rows are bold.

| Foreground on ground | Ratio | Used for | Need | Result |
|---|---|---|---|---|
| `CREAM` on `PANEL` | 5.50 | panel titles, labels, values | 4.5 | pass |
| `CREAM` on `PANEL_DK` | 9.87 | inactive tabs / soft keys | 4.5 | pass |
| `CREAM` on `BG` / `CELL` | 16.15 / 14.78 | status text, HOME | 4.5 | pass |
| `BLACK` on `CREAM` | 16.46 | open tab, lit key, toast | 4.5 | pass |
| `BLACK` on `YELLOW` | 12.24 | `L` tag, `HOLD`, `LOCK Sn` | 4.5 | pass |
| `YELLOW` on `PANEL` (22 px) | 4.09 | locked value in the four cells (`rp_ui.c:247`) | 3.0 large | pass |
| **`YELLOW` on `PANEL` (14 px bold)** | **4.09** | STEP-tab lock list (`rp_ui_seq.c:289`) | 4.5 | **fail** |
| `DIM` on `BG` / `CELL` | 6.01 / 5.50 | status line, router labels, empty pattern numbers | 4.5 | pass |
| **`DIM` on `PANEL_DK`** | **3.67** | song row number and "end of song" on the selected row (`:395,400`) | 4.5 | **fail** |
| `DIM` on `PANEL` | 2.05 | (not used for text; the muted-dot ring, see below) | - | - |
| **`BLUE` on `BG`** | **4.10** | overview track 1 number (`rp_ui_seq.c:229`) | 4.5 | **fail** |
| **`HI` (track 2 red) on `BG`** | **4.16** | overview track 2 number | 4.5 | **fail** |
| **`VIOLET` on `BG`** | **3.95** | overview track 6 number | 4.5 | **fail** |
| `ORANGE` / `GREEN` / `YELLOW` / `WHITE` / `SILVER` on `BG` | 7.8 / 6.48 / 12.0 / 19.5 / 12.1 | overview numbers 3, 5, 4, 7, 8 | 4.5 | pass |
| **`BLACK` on `BLUE` fill** | **4.18** | MUTES-mode pad 1 (`rp_ui_seq.c:341`) | 4.5 | **fail** |
| **`BLACK` on `HI` fill** | **4.24** | MUTES-mode pad 2 | 4.5 | **fail** |
| **`BLACK` on `VIOLET` fill** | **4.02** | MUTES-mode pad 6 | 4.5 | **fail** |
| `BLACK` on `ORANGE` / `GREEN` / `YELLOW` / `WHITE` / `SILVER` | 7.97 / 6.61 / 12.24 / 19.87 / 12.33 | MUTES-mode pads 3, 5, 4, 7, 8 | 4.5 | pass |
| **`PANEL_DK` on `PANEL`** | **1.79** | cued pattern name, blink-off half (`rp_ui.c:389`) | 4.5 | **fail** |
| SDK HOME labels `#8890A0` on `#182038` | 5.0 | HOME rows (measured) | 4.5 | pass |
| SDK HOME right hint `#586470` on `#081020` | 3.1 | HOME header (measured, platform-owned) | 4.5 | fail (not ours) |
| **Step cell `0x2B0F0D` on `BG`** | **1.09** | off step (`rp_ui_seq.c:143`) | 3.0 | **fail** |
| **Beat-marker cell `0x4A1D19` on `BG`** | **1.38** | steps 1/5/9/13 | 3.0 | **fail** |
| **Router OFF ring, blue, on `CELL`** | **2.12** | `rp_ui_matrix.c:93` | 3.0 | **fail** |
| Router OFF ring, orange, on `CELL` | 3.54 | pulser row | 3.0 | pass |
| **Mute dot `BLUE` on `PANEL`** | **1.40** | PATTERN tab dots (`rp_ui_seq.c:367`) | 3.0 | **fail** |
| **Mute dot `HI` / `VIOLET` / `GREEN` / `ORANGE` on `PANEL`** | **1.42 / 1.35 / 2.21 / 2.67** | same | 3.0 | **fail** |
| Mute dot `YELLOW` / `SILVER` / `WHITE` on `PANEL` | 4.09 / 4.12 / 6.64 | same | 3.0 | pass |
| **Muted ring `DIM` on `PANEL`** | **2.05** | same, muted state (`:366`) | 3.0 | **fail** |
| **Song dot `BLUE` / `HI` / `VIOLET` on `PANEL_DK`** | **2.51 / 2.54 / 2.41** | selected song row (`:409`) | 3.0 | **fail** |
| Song dot `GREEN` on `PANEL_DK`; ring `DIM` on `PANEL_DK` | 3.96; 3.67 | same | 3.0 | pass |
| **Used pattern cell `PANEL` on `CELL`** | **2.69** | used vs empty (`:322`) | 3.0 | **fail** |
| **Value / slider slot `BLACK` on `PANEL`** | **2.99** | four value cells, sliders | 3.0 | **fail (by 0.01)** |
| **Slot `BLACK` on `PANEL_DK`** | **1.67** | selected mixer strip (`rp_ui_pages.c:631`) | 3.0 | **fail** |
| Slider caps `BLUE` / `HI` / `VIOLET` on `BLACK` slot | 4.18 / 4.24 / 4.02 | position marks | 3.0 | pass |
| `FOCUS` cyan on `PANEL` / `BG` | 4.36 / 12.80 | FOCUS frame | 3.0 | pass |
| Transport `GREEN` / `REC` on `BLACK` | 6.61 / 5.95 | play triangle, rec disc | 3.0 | pass |
| `LOCK` yellow frame on `PANEL` | 4.09 | locked cell frame | 3.0 | pass |
| `PANEL_DK` on `BG` | 1.64 | inactive tab / key ground | decorative (text inside is 9.87) | n/a |

## Colour independence audit

Every state below has a second cue unless marked.

- Trig / lock trig / conditional / accent / slide / locked step: block, hollow frame, centre hole, cream cap, tail, corner flag (`rev2/05`, `06`). OK.
- Muted vs live: X on the tab (R18 for legibility), struck overview number, ring vs solid dot, `M` box in the mixer. OK.
- Route on / off: ring vs solid with a pin; sign by bar direction (R16). OK.
- Locked value: frame + `L`. Locked SVS slider: **colour only (R20)**.
- Selected tab / track / strip: inverted + underline, `T3` text, inverted label. OK.
- Play / stop / rec: triangle / square / disc. Cued pattern: frame + arrow + name. OK.
- Track identity on the SONG rows: **colour + position only (R21)**.
- Used vs empty pattern cell: fill and text brightness only (R12).
- Pad LEDs (hardware): trig / locked trig / lock trig differ by colour and brightness only (`rp_ui_seq.c:849-861`); the display mirrors them in shapes, so this is acceptable.

## Verified good

- Blink and toast are time-based from `vibe_frames()` (`rp_ui.c:70-71`), not from the draw rate. The cue blink is 1.25 Hz in a 40 x 24 px field; nothing flashes as a whole.
- No text is smaller than the platform's 14 px; page names and values use BIG (22 px).
- Same skeleton on all 7 pages (header, tab row, body, four values, six soft keys); encoders 1-4 follow the value order left to right; `draw_max_ms` 1.5 / 3.4 / 4.3 ms (NFR-PERF-002 limit 5 ms).
- Glyph design on the grid is shape-first and readable at 16 px; FOLLOW, HOLD and `LOCK Sn` states are visible in the status row / header.
- Open tab (inverted + underline), lit soft key (inverted + dot), switch chips (inverted + dot), transport glyphs, cue frame + arrow, FOCUS frame in a colour used nowhere else.
- Tabs, song rows, pattern cells, mute dots, steps, router jacks, SVS stages and ENV TRIG all answer touch; `vf_clicks(1)` makes values, keys and tabs clickable.
- SEQ is workable without pads for everything except locks (R01): A / B / DATA push, STEP tab, mutes by A + DATA push, patterns by DATA, songs by encoder 4 + F6.
- GATE and KEYS help rows match the code (pad map, F1/F2 meaning); SEQ and MATRIX help rows match except for the points in R07 / R08.
- Idle stability: the possum, lamps and bars rest in silence; the only idle motion found is the RANDOM scope (R13). The spring sways at 0.8 Hz only with signal and is time-based.
