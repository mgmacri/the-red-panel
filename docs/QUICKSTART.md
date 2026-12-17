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
| 1 | A key, a pad or a MIDI note | Track 1, BONGO LO: a wooden drum pluck. |
| 2 | **PLAY** | The demo "POSSUM STRUT" on all eight tracks. **STOP** stops it. |
| 3 | **Encoders 1–4** on PLAY: TILT, FOLD, DECAY, WOOD | Each changes every sound: darker / thinner, more folds, a longer vactrol ring, more wood. |
| 4 | **A**, then **B** | **A**: the next track; the keys play it. **B**: the next factory sound on it. Tap `UNDO SOUND` to get yours back. |
| 5 | **F5 MUTE** | The track is muted. Its tab shows an X. Press again to unmute. |
| 6 | **K3**, then a pad (or **A**, **B** and the **DATA** push) | A matrix route is plugged. **Encoder 3** sets its amount. |
| 7 | **K6**, **F1 LOCK**, then **encoder 1** | Only the cursor step gets more FOLD. **F1** again lets go. |
| 8 | **HOME** | The list of every control on this page. **HOME** again closes it. |

## Make a kick

1. Choose a track with **A**. Turn **B** to **606 KICK** (sound 31). Press **F4 STRIKE**: it plays.
2. **K2** (GATE), tap the **FUNCTION** tab, press **F2 DEPTHS**.
3. Turn **encoder 1** (F>PITCH): the note starts higher and falls further. Turn **encoder 4** (F.DEC): a longer or shorter fall. The factory kick sits at about +30 st and 200 ms.
4. Manual section 6.10 has the full recipe, and a snare with noise.

## Hear the acid patch

1. **K6**, tap the **PATTERN** tab, turn **DATA** to **A04**, press **F5 BPM/PAT** (its own tempo, 95.9 BPM), then **PLAY**.
2. **K3**, tap the **ROUTER** tab, set the cursor to ENV and LPG (**A**, **B**), then turn **encoder 3**: that one knob sweeps the bass from dark to wide open.
3. **RETURN**, then hold **F6 FILL** for the drums. More: manual section 10.4. (A04 is one bar to sweep by hand. MOTM FULL, below, plays the whole piece.)

## Hear LANTERN (the demo song, 3 min 49 s)

1. **K6**, tap the **SONG** tab, press **STOP** twice (the cursor goes to row 1).
2. Press **F1 SONG** (it lights: SONG PLAYS).
3. Press **PLAY**. It stops by itself. Only in a fresh project: manual section 10.5.

## Hear MOTM FULL (the whole reference segment, 3 min 5 s)

1. **K6**, tap **PATTERN**, press **F5 BPM/PAT** (lit). Tap **SONG**, turn **DATA** to row **08**.
2. Press **F6 GO**.
3. Press **PLAY**. Do not press **STOP** twice first: that goes back to row 1. More: manual section 10.4.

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
