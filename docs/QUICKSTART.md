# THE RED PANEL – Quick start

> **In short**
> - Load it. Play a key. Press **PLAY**. Sound in under 60 seconds.
> - **HOME** on any page shows what every control there does.
> - The full manual is [OPERATOR-MANUAL.md](OPERATOR-MANUAL.md).

## Install

| Where | Do this |
|---|---|
| In a DAW (VIBE FM VST: VST3, AU, CLAP) | Drop `red-panel.zip` onto the plugin window. |
| In a browser | Drop `red-panel.wasm` onto the device at `https://play.thefirmwarehub.com/`, or run `sh tools/build.sh emu` and open `http://127.0.0.1:8766`. |
| On the VIBE Box | Hold **HOME** 1 s (or **SHIFT + HOME**), turn **DATA** to THE RED PANEL. Play notes over MIDI. |

Your work saves itself 3 s after each edit, and with the DAW project.

## The eight things to press first

| # | Press | You get |
|---|---|---|
| 1 | A key, a pad or a MIDI note | Track 1, MOTM ACID: an acid bass note. |
| 2 | **PLAY** | The demo, the song MOTM FULL (3 min 5 s). It stops by itself at the end. **STOP** stops it sooner. **STOP** twice goes back to the start. |
| 3 | **Encoders 1–4** on PLAY: TILT, FOLD, DECAY, WOOD | Each changes every sound: darker / thinner, more folds, a longer vactrol ring, more wood. |
| 4 | **A**, then **B** | **A**: the next track; the keys play it. **B**: the next factory sound on it. Tap `UNDO SOUND` to get yours back. |
| 5 | **F5 MUTE** | The track is muted. Its tab shows an X. Press again to unmute. |
| 6 | **K3**, then a pad (or **A**, **B** and the **DATA** push) | A matrix route is plugged. **Encoder 3** sets its amount. |
| 7 | **K6**, **F1 LOCK**, then **encoder 1** | Only the cursor step gets more FOLD. **F1** again lets go. Do this while stopped: while the song plays, the grid shows the song's pattern. |
| 8 | **HOME** | The list of every control on this page. **HOME** again closes it. |

## Make a kick

1. Choose a track with **A**. Turn **B** to **606 KICK** (sound 24). Press **F4 STRIKE**: it plays.
2. **K2** (GATE), tap the **FUNCTION** tab, press **F2 DEPTHS**.
3. Turn **encoder 1** (F>PITCH): the note starts higher and falls further. Turn **encoder 4** (F.DEC): a longer or shorter fall. The factory kick sits at about +30 st and 200 ms.
4. Manual section 6.10 has the full recipe, and a snare with noise.

## The demo: MOTM FULL

1. Press **PLAY**. The song MOTM FULL plays from row 1. It runs 3 min 5 s at 95.9 BPM and stops by itself.
2. Press **STOP** to pause. Press **STOP** again to go back to row 1.
3. Press **PLAY** again. It starts from row 1.

Song mode is on in a fresh project. That is why **PLAY** plays the song. A project you saved before keeps its own song. More: manual sections 10.3 and 10.5.

## Loop one pattern: turn song mode off

1. Press **STOP** twice.
2. **K6**, tap the **SONG** tab, press **F1 SONG**. It goes dark. The toast says `PLAY LOOPS THE PATTERN`.
3. Turn **DATA** to the pattern you want, for example **A01**.
4. Press **PLAY**. That pattern loops.
5. To get the song back: press **F1 SONG** again. It lights. The toast says `PLAY RUNS THE SONG`.

## Hear the acid patch

1. Turn song mode off (above). Turn **DATA** to **A01** "MOTM", then press **PLAY**. It plays at its own tempo, 95.9 BPM.
2. **K3**, tap the **ROUTER** tab, set the cursor to ENV and LPG (**A**, **B**), then turn **encoder 3**: that one knob sweeps the bass from dark to wide open.
3. **RETURN**, then hold **F6 FILL** for the drums. More: manual section 10.4. (A01 is one bar to sweep by hand. MOTM FULL plays the whole piece.)

## Save your song, start a blank one, load it back

1. Tap the **PROJECT** chip above the four values (or **SHIFT + REC**, on any page). Line 2 **SAVE AS**: tap the letters of a name, then **F6 SAVE**. The strip says `SAVED: SLOT 1 …`.
2. Line 5 **NEW (BLANK)**: read the warning, then **hold** the wide key at the bottom (or pad 16) for 1.5 s, or turn **DATA** right until the bar is full and press. A totally blank project: **INIT** on every track.
3. Line 3 **LOAD**, choose slot 1, **F6 LOAD**. Your song is back. (Line 8 or **F6 UNDO** takes back NEW, LOAD or a CLEAR. More: manual chapter 14.)

## Clear every pattern, or every sound

1. Open **PROJECT** (the chip, or SHIFT + REC). Line 6 **CLEAR ALL PATTERNS** (every note and lock, and the song) or line 7 **CLEAR ALL TRACKS** (every sound back to INIT).
2. The warning says what goes and what stays. **F1 CANCEL** is one press.
3. Hold the wide key 1.5 s (or DATA right, then press) to confirm; **UNDO** brings it back. One track only: **SOUND F6 INIT**, pressed twice.

## Cheat sheet: the global controls

| Control | Job |
|---|---|
| **K1 – K6** | SOUND · GATE · MATRIX · KEYS · FX · SEQ |
| **RETURN** | Back to PLAY (first lets go of a latched step) |
| **A / B / DATA** | Track / browse the factory sounds (heard at once; the `UNDO SOUND` chip brings yours back) / pattern |
| **DATA** push | As the legend strip says (`PUSH …`). Hold 0.6 s = FOCUS. |
| **Encoders 1–4** | The four values above the soft keys. SHIFT = fine. |
| **F1 – F6** | As captioned. `SURE?` = press again within 3 s; then `UNDO`. |
| **SHIFT** | Hold = second jobs. Tap = latch (`SHIFT LATCH`). Tap again = off. |
| **HOME** | Tap = this page's controls. Hold 1 s = the firmware library. |
| **PLAY / STOP / REC** | Start / stop (twice = rewind) / arm recording. SHIFT + PLAY continues. |
| **OCT − / +** | Keyboard octave −4 to +4 |
| Pads 1–8 / 9–16 (VIBE FM) | Play / mute tracks 1–8 (default) |
| **F3 MOTION** on PLAY | FULL or CALM (no moving pictures) |
| **PROJECT** chip, **SHIFT + REC**, **MENU** | PROJECT on every page: save, save as, load, new, clear all (`PROJECT *` = changes not in a slot) |
