# ADR 0028 – Song slots (NEW, SAVE, SAVE AS, LOAD, CLEAR ALL) and one warning with a hold to confirm

> **Summary.** The working project (the "song") stays what it was: autosaved, back after a restart. Beside it there are 7 slots, copies the player saves on purpose and loads back, in the working project's own file format. A PROJECT tab on SEQ (SHIFT + F1 from PLAY) offers NEW, SAVE, SAVE AS, LOAD (a slot or the factory demo), CLEAR ALL PATTERNS, CLEAR ALL TRACKS and UNDO. Everything that erases a song opens one warning panel and needs a steady 1.5 s hold, or DATA turned to full and one press; the previous project stays in memory for one UNDO.

| | |
|---|---|
| Status | accepted by the integrator; proposed to the owner (SRS OI-45: the owner has not tried it yet) |
| Date | 2026-12-19 |
| Deciders | Owner (the request below); Integrator |
| Relates to | SRS B22, F3.3.3 (S3.3.3.1 to S3.3.3.4), REQ-SEQ-025 to 029, REQ-PLATFORM-028, 029, REQ-UI-034 to 036, NFR-A11Y-011, NFR-A11Y-012, OI-37, OI-45, OI-46; ADR 0004 (the kit lives in the pattern), ADR 0012 (versioned files), ADR 0017 (critical commands), ADR 0018 (motion), ADR 0019 (SURE? + UNDO), ADR 0026 (content is data); `rp_store.c`, `rp_proj.c`, `rp_edit.c`, `rp_ui_hold.c`, `rp_ui_proj.c`, `mobile/index.html` |

## Context

The owner, 19 Dec 2026: "Make it easy to initialize a blank song, add a save current song flow like the digitakt. Separately, make it easy to clear all patterns and tracks in current song both with warning and a hold to confirm button". The owner says "song" for the whole project: every pattern, the kits in them, the song rows, the settings.

Facts found before deciding:

1. **The store.** `vibe_store_*` names files of up to 127 characters in up to 4 folders. The SDK states no size limit. Where they live: the microSD (device), IndexedDB (browser), **inside the DAW project per plugin instance** (VIBE FM VST: the host reads every file at `VIBE_EV_SAVE` and gives them back when the DAW project opens). The tightest store is the phone player's: `localStorage`, base64 (x 4/3), 5 MiB counted as UTF-16 by the strictest browsers = 2,621,440 characters.
2. **The size of a song.** One pattern file is 10,848 bytes; the head 349 (368 with the new META block). The factory demo (20 patterns in use) is 217,309 bytes, about 290,500 characters on the phone; a song with all 64 patterns is 694,621 bytes (928,000 characters).
3. **The working project already autosaves** (`rp_store_tick`, ~3 s after the last edit) and comes back after a restart. Before this ADR there was no way to keep a second song, nor to get the factory demo back without deleting the phone's storage (OI-37).
4. **Inputs.** Keys F1 - F6 and pads report press and release. ENTER and DATA pressed never reach a firmware as a hold: the SDK keeps them back and turns a press longer than 0.6 s into FOCUS on / off (`vibe_sdk.c`, `VF_ON_HOLD`). A touch in the display's body (y 40 - 282) arrives only as a drag or as a tap when the finger lifts (`vibe.h`, `VIBE_EV_TOUCH`); a touch on the soft-key row is a held F key (hosts; the phone player does the same).
5. **ADR 0019** rejected "hold to confirm" for the small clears: "A held gesture is an accessibility barrier (NFR-A11Y-011)". NFR-A11Y-011: every held gesture needs a one-control-at-a-time equivalent.
6. **vibe-check's fuzz** sends 0 to 2 random events every 128 frames (2.7 ms) for 60 s, and holds random buttons and pads for random times.

## Decision

**Slots.** `RP_SLOTS` = 7, derived from the phone: (working project + 7 slots + one slot written twice while it is overwritten) x 290,500 characters <= 2,621,440 (`rp.h`). Slot k lives in `rp/s<k>a/` and `rp/s<k>b/`: the same head and pattern files as the working project, written by the same writer, read by the same loader (versioned frames, CRC, every value clamped). A save writes the side that does not hold the slot's copy, the head last, and only then deletes the old side; the valid head with the higher generation is the slot. A failed write (a full store) removes what it wrote and returns STORE FULL: the old copy and the working project are untouched. A load checks every file (frame + CRC) and parses the whole song into a separate project before anything changes.

**The working project's identity.** A META block appended to the head (length first, after the view block; format version stays 1, as for the view block): the slot it belongs to, whether it changed since, a generation, and its name (12 characters, A-Z 0-9 space -). A head without it (every project saved before today) loads as a song in no slot, counted as not saved in one. "Changed" counts content edits only (`rp_edit_changes`); moving the view (track, FOLLOW, router window) is saved but is not a change (`rp_edit_touch_view`). The legend strip shows a lasting UNSAVED chip (a word with a pencil-tip mark, not a colour) on every page; a tap or FOCUS on it opens PROJECT. The header has no room left (page name, track badge, pattern, tempo, transport, mascot); the legend strip is the house place for lasting states (OCT, FILL ON, SHIFT).

**The PROJECT tab** is the fifth tab of SEQ (GRID · STEP · PATTERN · SONG · PROJECT), beside SONG because the owner calls the project the song. From PLAY: SHIFT + F1 (F1's caption reads PROJECT while SHIFT is on; HOME lists it) = 2 presses; or K6 and a tap on the tab. It shows the song's name, its slot and SAVED / UNSAVED, and the seven actions as a list (DATA walks it, DATA pressed / ENTER / a tap / pads 1-7 / FOCUS open it) and on the soft keys (F1 SAVE, F2 SAVE AS, F3 LOAD, F4 NEW, F5 CLR PAT, SHIFT + F5 CLR TRK, F6 UNDO). SAVE goes into the song's own slot, at once (as on a Digitakt); a song in no slot opens SAVE AS. SAVE AS: slot (encoder 1, pads 1-7, a tap), name (encoders 2-3, A, B, DATA, pads 9-13, a keyboard of the name's characters for touch), F6 SAVE; a slot holding another song is replaced only through the warning. LOAD lists the slots with name and pattern count, EMPTY / DAMAGED / NEWER FIRMWARE, and FACTORY DEMO; a song with unsaved changes asks first.

**What NEW keeps.** NEW gives every pattern the empty pattern of `data/factory/blank.txt` (through the normal loader: lengths, speed, swing, tempo, kit), no song rows, song mode and tempo-per-pattern off, the blank tempo, no mutes, no slot. It keeps the two effects and the master level, the keyboard settings (arpeggiator, octave, transpose, presets, legato, MIDI mode), MOTION and the metronome, and every saved slot; the sound library stays to browse. Reason: the effects and the keyboard are how this player likes the instrument to respond, MOTION is an accessibility choice, and a "blank" set of effects would be content in C (only the parameter descriptors hold such values). LOAD (a slot or the factory) keeps MOTION and the MIDI mode for the same reason: they are the player's setup, not the song's.

**What the clears erase.** CLEAR ALL PATTERNS erases every trig, lock and lock lane in all 64 patterns, and the song's rows (a song that points at empty patterns plays silence, and would look like a bug), and turns song mode off. It keeps every kit, length, speed, swing, pattern tempo and name, the effects, the mutes and the slots. CLEAR ALL TRACKS sets every track's sound in **all 64 patterns** to the blank kit (the kit lives in the pattern, ADR 0004; "all tracks in the current song" means every pattern's) and keeps every note, lock, the song and the tempos. The warning says exactly this. The smaller clears (CLEAR track, SHIFT + CLEAR pattern, PASTE, NO LOCK, song DELETE, the router clears) stay as they are: SURE? + UNDO (ADR 0019).

**One warning, one hold** (`rp_ui_hold.c`, used by NEW, CLEAR ALL PATTERNS, CLEAR ALL TRACKS, LOAD over unsaved changes, SAVE AS over another song's slot):

- A full-width panel over body, values and legend: a warning shape, the action's name in capitals, three plain lines (erased / kept / UNDO or "this cannot be undone"), a state line in words, and CANCEL first and default (F1, pad 1, its button, RETURN, ENTER or DATA pressed on an empty bar).
- The confirm is a HOLD of `RPUI_HOLD_MS` = 1500 ms of **audio time** (`rpui_ms`, never frames) on the wide key F2 - F6 of the soft-key row (one key for a hand that cannot aim; by touch, the row is where a held finger reaches the firmware) or pad 16. A bar fills steadily and the state line counts down ("KEEP HOLDING: 0.7 SECONDS LEFT"). Letting go early: back to the start, nothing done ("LET GO TOO SOON: NOTHING DONE. HOLD AGAIN"). The action runs exactly once: the state is DONE before it runs; a release that arrives after the time is up completes it.
- **Without a hold** (NFR-A11Y-011; FOCUS, which cannot deliver a held ENTER): DATA turned right `RPUI_HOLD_TURNS` = 12 detents, at any speed, fills the bar; then one press of DATA, ENTER or the wide key confirms. Left turns empty it. One knob and one button do everything: press alone = CANCEL, turn then press = confirm. FOCUS is off while the panel is open, so FOCUS's own press-and-release cannot touch the confirm control.
- Anything else (another key, pad, encoder, a tap outside, a page key) closes it with nothing done; page keys and PLAY / STOP then do what they always do. During a hold every press counts as "something else". A panel left alone for `RPUI_HOLD_IDLE_MS` = 60 s closes: no pressure before the hold starts.
- No blinking. MOTION CALM: the bar moves in three still steps and the countdown in half seconds. Text and shape carry every state.
- The result stays on the screen with OK and UNDO (no timer takes it away).

**UNDO.** Before an action replaces or erases the working song, the song is copied into RAM (`rp_proj.c`, one `rp_project`, about 700 KB of the wasm's 64 MB; zero-filled, so the `.wasm` does not grow). UNDO swaps it back; a second UNDO swaps again (REDO). It covers NEW, LOAD, LOAD FACTORY and both clears; it is lost at a restart, like the ADR 0019 UNDO. A slot's old copy replaced by SAVE AS is not kept: that warning says "this cannot be undone".

**Sound.** Every action that replaces or erases stops the sequencer: STOP and ALL OFF go through the command ring (critical commands, never dropped, ADR 0017); the notes that sound are released and ring out through their gates. The new song is handed over in one bulk edit from the control flow (`rp_edit_project_apply`): every track's seqlock is odd for the whole copy, floats move as whole words, the song shrinks before its rows change (the established bulk-edit pattern of `rp_edit.c`); the open pattern follows through the ring. Measured in the scripted tour: when NEW stops a playing song, the largest sample step in the next quarter second is 0.027 (0.198 while playing), falling smoothly to silence.

**The host.** Slots are files of the same store, so in a DAW they live in the DAW project with the working song, per plugin instance, and travel with it; the host's save (`VIBE_EV_SAVE`) writes the working song, a SAVE / SAVE AS writes the slot at once, and the DAW keeps both when its project is saved. Slots are not DAW parameters and are not exposed to the host: automating a LOAD would erase work, and a DAW preset already holds every file.

**The phone player** reports a refused `localStorage` write to the firmware as a failed write (it used to keep the file in memory and say "ok", so a full phone lost the file at the next visit without a word). Its own DELETE EVERYTHING (was RESET PROJECT; it deletes the working song and every slot) follows the same rule: CANCEL first, a 1.5 s hold with a bar, or a tick and DELETE.

## Consequences

| Good | Bad or costly |
|---|---|
| A song can be kept, named and loaded back; the factory demo can be loaded without deleting anything (OI-37) | Two confirm behaviours remain: SURE? + UNDO inside a pattern, the hold for the song (OI-46) |
| A full store, a failed write or a damaged slot never costs the working song or a slot's old copy (tested) | A slot save needs room for two copies of that slot for a moment |
| NEW comes from the blank data; no content in C | NEW keeps the effects: a "blank" song sounds through this player's effects (OI-45) |
| The hold works with keys, pads, touch, DATA alone and FOCUS; random input never completes it (measured) | The hold in the body cannot be held by touch on any SDK host: the confirm control had to move to the soft-key row |
| One UNDO for every song-wide action, and a REDO | UNDO is RAM only: lost at a restart; 1.4 MB of static memory (stage + kept) |
| The old saved projects load (no META: a song in no slot) | Older firmware ignores the META block, so a song saved now and loaded by an older build forgets its slot and name |
| Every action stops the sequencer the same way: predictable, no click | A song-wide action under a DAW's playing transport stops the instrument's sequencer; the DAW may start it again |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Slots as one file each (a container) | A second format and a second reader; the brief asks for the same code path as saved projects |
| One folder per slot, overwritten in place | A full store in the middle of an overwrite would leave a slot that is neither the old song nor the new one |
| Count slots by the device (microSD: hundreds) | The phone would fill after two or three; the brief asks for the number from the tightest store |
| UNDO by a copy in the store | Costs the phone another whole song; the RAM copy is free in a 64 MB memory |
| A dedicated PROJECT page (K-key) | All six K keys are pages and SHIFT + K is the host's; a SEQ tab beside SONG keeps the house layout |
| The unsaved mark in the header | No free room; a lasting chip in the legend strip is where every lasting state already lives |
| A hold on an on-screen button in the body | No SDK host delivers a held finger there (fact 4) |
| A hold on ENTER or DATA pressed | The SDK takes a long press for FOCUS (fact 4) |
| A time limit on the warning shorter than a minute | Time pressure before the hold; the owner builds for players who need time |
| Hold to confirm for the small clears too ("one behaviour") | The owner asked to keep them unchanged; a 1.5 s hold on every CLEAR TRACK would slow editing that UNDO already protects (OI-46) |
| Expose LOAD / SAVE to the DAW | Automation could erase a song; the host already keeps every file |
