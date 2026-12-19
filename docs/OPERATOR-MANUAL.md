# THE RED PANEL – Operator Manual

Firmware version 0.1.0 · December 2026 · for VIBE FM VST, the browser emulator and the VIBE Box.

> **In short**
> - THE RED PANEL is an instrument with eight tracks. Each track is one West Coast voice.
> - You play it from the keys, from MIDI, from your DAW or from its sequencer.
> - Every control is named here exactly as the screen shows it.
> - Press **HOME** on any page to see what every control on that page does.
> - Each chapter starts with a box like this one. The box tells you the main points.

## Contents

1. [What it is](#1-what-it-is)
2. [Getting it running](#2-getting-it-running)
3. [The panel](#3-the-panel)
4. [A guided first session](#4-a-guided-first-session)
5. [Reference: pages and parameters](#5-reference-pages-and-parameters)
6. [The voice explained](#6-the-voice-explained)
   - [6.9 Noise (after the Buchla 266 Source of Uncertainty)](#69-noise-after-the-buchla-266-source-of-uncertainty)
   - [6.10 Function generator (after the Buchla 281e)](#610-function-generator-after-the-buchla-281e)
7. [The sequencer for Digitakt users](#7-the-sequencer-for-digitakt-users)
8. [The Easel keyboard mode (KEYS)](#8-the-easel-keyboard-mode-keys)
9. [Effects](#9-effects)
10. [Factory sounds, the demo and the song](#10-factory-sounds-the-demo-and-the-song)
11. [Recipes](#11-recipes)
12. [In a DAW](#12-in-a-daw)
13. [Troubleshooting, limits, glossary, credits](#13-troubleshooting-limits-glossary-credits)
14. [Projects (songs): new, save, save as, load, clear](#14-projects-songs-new-save-save-as-load-clear)

## 1. What it is

> **In short**
> - Eight monophonic voices, one per track.
> - One voice: harmonic oscillator, wavefolder, wood body, a noise source, low pass gate.
> - Two envelopes: the Easel-style ENV and a second, faster function generator (FG).
> - An 8 × 8 matrix patches the modulation.
> - A 64-step sequencer plays it, with locks, conditions and a song.
> - A spring reverb and a levelling amplifier finish the sound.

**The instrument in five lines.**

1. THE RED PANEL has eight tracks. Each track plays one note at a time.
2. A track's voice is a harmonic oscillator with eight harmonics, a wavefolder, a "wood" body and a low pass gate with a slow vactrol. A noise source (after the Buchla 266) mixes in beside the oscillator. A second envelope, a function generator (after the Buchla 281e), can bend the pitch, open the gate and open the noise.
3. A matrix of 8 sources × 8 destinations patches envelopes, random voltages and pressure into the voice.
4. A 64-step sequencer with parameter locks, trig conditions, 64 patterns and a song plays the eight tracks.
5. Every track sends into a spring reverb. The whole mix goes through a levelling amplifier.

> **30 seconds to sound**
> 1. Load THE RED PANEL (chapter 2).
> 2. Play a key, a pad or a MIDI note. Track 1 (MOTM ACID, an acid bass) answers at once.
> 3. Press **PLAY**. The demo plays: the song MOTM FULL, 3 minutes 5 seconds. It stops by itself at the end.
> 4. Press **STOP** to stop it sooner. Press **STOP** again to go back to the start of the song.
> 5. Press **HOME** to see every control of the page.

### The signal path

The diagram reads left to right. The list under it says the same thing in order.

```text
 keys / MIDI / DAW / sequencer
          |
          v
 HARMONIC OSC --> SCAN --> AM --> WAVEFOLDER --> WOOD --> (+) --> LOW PASS GATE --> LEVEL, PAN
 (H1 .. H8)      window    ^                     body      ^  ^  strike from       |
        ^                  |                               |  |  the note          | SEND
        | F>PITCH     MOD OSC (FM, AM)         NOISE, N.COLOR |  |                   v
        |                                      (x F>NOISE)   |  ENV through the   SPRING
        |                                           ^        |  matrix; F>GATE        |
        +------------------ FUNCTION GENERATOR -----+--------+  from the FG           |
                            (F.ATK, F.DEC, F.MODE)                                     |
 8 tracks summed + spring return --> LEVELLER --> MASTER --> soft clip --> out L / R
```

1. A note arrives from the keys, MIDI, the DAW or the sequencer.
2. The harmonic oscillator makes eight harmonics. The scan window chooses which ones sound.
3. The mod oscillator can modulate the pitch (FM) and the level (AM).
4. The wavefolder adds bright harmonics. The wood body adds a resonant wooden tone.
5. The noise source (NOISE, N.COLOR) is added to the tone just before the gate. The gate treats it like the oscillator.
6. The function generator runs beside the envelope on the same trigger. It can bend the pitch (F>PITCH), open the gate (F>GATE) and open the noise (F>NOISE). It is not a matrix source.
7. The low pass gate opens on each note (the strike) and closes slowly. The envelope reaches it only through the matrix.
8. Each track has a level, a pan and a send to the spring reverb.
9. The eight tracks and the spring return are summed. The levelling amplifier evens the level.
10. The master level follows. A soft clip above 90 % of full scale protects the output.

## 2. Getting it running

> **In short**
> - In a DAW: drop `red-panel.zip` onto the VIBE FM VST window.
> - In a browser: drop `red-panel.wasm` onto the device in the Playground or the emulator.
> - On the VIBE Box: choose it in the firmware library.
> - It saves itself 3 seconds after each edit. The DAW saves it with the project.

### Build it (only if you start from the source code)

```sh
sh tools/build.sh          # makes build/red-panel.wasm and build/red-panel.zip
sh tools/build.sh check    # the same, then the SDK's vibe-check
sh tools/build.sh emu      # build, check, then the emulator at http://127.0.0.1:8766
```

You need the VIBE FM SDK in a folder named `sdk` and Zig 0.13.0. The project README lists the exact steps.

### Where it runs

| Host | How you load it | Where your work is kept |
|---|---|---|
| VIBE FM VST (VST3, AU, CLAP, standalone) | Drop `build/red-panel.zip` onto the plugin window. A newer zip replaces the old one. | Inside the DAW project, per plugin instance. |
| Browser: the Playground (`https://play.thefirmwarehub.com/`) | Drop `build/red-panel.wasm` onto the device. | In the browser's storage (IndexedDB). |
| Browser: the local emulator | Run `sh tools/build.sh emu`. Open `http://127.0.0.1:8766`. | In the browser's storage (IndexedDB). |
| VIBE Box (hardware) | Open the firmware library: hold **HOME** 1 s, or press **SHIFT + HOME**. Turn **DATA** to THE RED PANEL. | On the microSD card. |

Two plugin instances keep two separate projects. A project travels with the DAW song.

### What happens at start

- The **PLAY** page opens. The keys play the selected track at once.
- The first time, you get the factory project. It has:
  1. 8 sounds on the tracks (29 to browse).
  2. Pattern A01 "MOTM": one bar of acid bass to sweep by hand (section 10.4).
  3. Patterns C01 to C16 and D01 to D03: the song MOTM FULL, 19 rows (section 10.5).
- MOTM FULL is the demo. Song mode is on in the factory project, so **PLAY** plays the song from row 1. It stops by itself after 3 minutes 5 seconds.
- To loop one pattern instead, turn song mode off: **K6**, the **SONG** tab, **F1 SONG** (section 7.6).
- In the factory project, **F5 BPM/PAT** is on. Each pattern plays at the tempo stored in it (section 5.7).
- The factory song and its patterns are in a **fresh** project only. If you saved a project before, it keeps its own song and its own song mode (section 10.5 says how to get a fresh one).

### Saving

| What | When |
|---|---|
| Autosave | 3 seconds after your last edit. A failed write is tried again about 3 seconds later. |
| DAW save | When the DAW saves, the plugin writes the whole project (the host's save event, `VIBE_EV_SAVE`). |
| What is saved | All patterns with their kits, locks and settings; the song; mutes; effects; tempo; the KEYS settings; MOTION; the selected track and some view settings. |
| What is not saved | The open page (start is always on PLAY). REC is always off after loading. |

Your project (the "song": every pattern, its kit, the song rows, the settings) is always the one you see, and it saves
itself. Beside it you can keep up to 7 saved copies, **slots**, and load them back in the **PROJECT** section: tap the
PROJECT chip above the four values, or SHIFT + REC, on any page. Chapter 14 explains NEW, SAVE, SAVE AS, LOAD and the two
big clears. **PROJECT \*** on the chip says your project has changes that its slot does not hold.

### MIDI set-up

| MIDI message | What it does |
|---|---|
| Note on / off | Plays a track. MIDI notes play as sent: OCTAVE and TRANSP on KEYS do not move them. |
| Channel | **MIDI OMNI** (default): every channel plays the selected track. **MIDI MULTI**: channels 1–8 play tracks 1–8; other channels play the selected track. Set it with **F6 MIDI** on KEYS · KEYBOARD. |
| Pitch bend | ±2 semitones (fixed). |
| Channel pressure, poly pressure, CC1 (mod wheel), expression pedal | The PRESS source of the matrix. |
| CC64 (sustain) or a pedal switch | Holds the notes, like a sustain pedal. |
| CC120, CC123 | All notes off. |

- On the VIBE Box, notes come only over MIDI: the DIN socket, USB-C DATA, or a controller on USB-A HOST.
- On the VIBE Box, **SHIFT + K1–K6** also play six notes. The VIBE does this, in its own key and scale.
- When **REC** is armed and the sequencer plays, notes from the keys, MIDI and the DAW are recorded.

## 3. The panel

> **In short**
> - The screen has six zones. They are always in the same place.
> - **K1–K6** open the pages. **RETURN** goes back to PLAY.
> - **A** = track, **B** = browse the factory sounds (UNDO brings yours back), **DATA** = pattern, on every page unless the
>   legend strip says otherwise.
> - **HOME** shows the controls of the open page.
> - **SHIFT** gives a second job. Tap it once to latch it.

### The screen

![The PLAY page of a fresh project, with the sequencer stopped. Top: the header reads PLAY, T1 MOTM ACID, A01, 96 BPM, a square for stopped, and the possum. Under it the tabs T1 to T8. The body shows the harmonic oscillator bars, the name MOTM ACID and the low pass gate panel with the word LOWPASS. Under the body: the legend strip "A TRACK · B BROWSE · DATA PATTERN" with the SHIFT chip at its right end. Then four values: TILT 0, FOLD 0 %, DECAY 66 %, WOOD 0 %. At the bottom six soft keys: HARM, GATE, MOTION, STRIKE, MUTE, FILL.](img/manual/play-idle.png)

The screen is 480 × 320 pixels. From top to bottom:

| Zone | Where | What it shows |
|---|---|---|
| Header | top band | The page name, the track, its sound, the pattern, the tempo, the transport, badges. |
| Tab row | under the header | The tabs of the page. Tap one to open it. |
| Body | middle | The picture of the open tab: sliders, curves, the grid, meters. |
| Legend strip | under the body | What **A**, **B**, **DATA** and the **DATA** push do here. Messages (toasts) appear here for 2.2 s. Chips at the right end. |
| Four values | above the soft keys | The values of **encoders 1–4**, left to right. |
| Soft keys | bottom band | The captions of **F1–F6**, left to right. |

**The header, left to right**

| Item | Example | Meaning |
|---|---|---|
| Page name | `PLAY` | The open page. |
| Track | a colour cap and `T1` | The selected track. Tap it for the next track. |
| Sound | `MOTM ACID` | The sound of the selected track. A name cut short ends in a full stop. A cream `EDITED` tag under the name: the sound is no longer the factory sound of that name (turning **B** would replace it; UNDO can bring it back). |
| Pattern | `A01` | The pattern that plays. A cued pattern has a frame and a pulsing arrow until it takes over. |
| Tempo | `96 BPM` | The tempo in use, rounded to a whole number. A01 stores 95.9 BPM. |
| Transport | a box | A triangle = playing. A square = stopped. A red disc = REC armed. |
| Possum | the mascot: an opossum, hissing, in three-quarter view facing left | It opens its jaws with the sound, from a low hiss to a full gape: rows of small teeth on both jaws, the pink tongue in the lower jaw, and the panel shows through between them. It rests in silence; in MOTION CALM it holds still: mouth closed when idle, wide open while playing. |
| Badge | `LOCK S5` (filled) or `S5 HELD` (outlined) | A sequencer step is latched. Filled: the four values lock that step. Outlined: the values on this page do not lock. |

**The soft keys**

- A lit key is drawn inverted, with a dot. Lit means "on".
- A key with no job shows a dash (`-`).
- A key that waits for a second press reads `SURE?`. After the action it reads `UNDO`.

**The chips** (right end of the legend strip)

| Chip | Meaning |
|---|---|
| SHIFT chip | Off: a dim thin frame. Held: a thick cream frame. Latched: a cream fill and `SHIFT LATCH`. |
| `OCT ±n` | The keyboard octave is not 0. |
| `FILL ON` | FILL is latched on. |
| `LOCKS FULL` (yellow) | The latched step's lock could not be written. All 8 lock lanes of the track are in use. |
| `UNDO SOUND` (cream, a back arrow) | **B** has browsed this track's sound. Tap it (or press it in FOCUS) to get the sound from before the browse back. See "B browses" below. |

### The controls and their global jobs

These jobs hold on every page. A page can take a control for its own job. The legend strip and HOME always say so.

| Control | Job |
|---|---|
| **K1** | SOUND page |
| **K2** | GATE page |
| **K3** | MATRIX page |
| **K4** | KEYS page |
| **K5** | FX page |
| **K6** | SEQ page |
| **RETURN** | Back to PLAY. If a step is latched, the first press only lets it go. |
| **HOME** | Tap: the control overview of the open page. **HOME** again or **RETURN** closes it. Hold 1 s (or **SHIFT + HOME**): the firmware library (the host's job). |
| **A** | The track (1–8). |
| **B** | BROWSE: loads the next or previous factory sound into the track, so you hear it at once. The sound you had is kept: the `UNDO SOUND` chip brings it back. |
| **DATA** | The pattern. It changes at the pattern's end or at once, as SEQ · PATTERN **F2** says. |
| **DATA** push | Its job is shown in the legend strip after `PUSH`. Hold it 0.6 s for FOCUS. |
| **Encoders 1–4** | The four values above the soft keys. **SHIFT** = fine steps (or coarse, where HOME says so). |
| **F1–F6** | As captioned on the screen. |
| **PLAY** | Start from the top. **SHIFT + PLAY** continues from where it stopped. |
| **STOP** | Stop. A second **STOP** goes back to the start (in a song: to row 1). |
| **REC** | Arms or disarms live recording. The toast says `RECORD ARMED` or `RECORD OFF`. |
| **OCT − / OCT +** | The keyboard octave, −4 to +4. On the VIBE Box these are the **−** and **+** keys. |
| **◀ ▶** (VIBE FM only) | The previous or next tab. |
| Pads 1–8 (VIBE FM only) | Play tracks 1–8 (default; some pages give the pads another job). |
| Pads 9–16 (VIBE FM only) | Mute or unmute tracks 1–8 (default). |
| Keys (VIBE FM only) | Play the selected track. |

**B browses.** Turning **B** loads a factory sound into the track as a preview: you hear it on the pads, keys, **F4 STRIKE** and in the
pattern. Your own sound is not lost:

1. The first detent of **B** keeps a copy of the track's sound as it is. The toast shows the new name and `UNDO RESTORES`,
   for example `WOODBLOCK · UNDO RESTORES`.
2. Turn **B** on. Each detent loads the next sound. Play it as long as you like; other pages and other tracks are fine.
3. The `UNDO SOUND` chip in the legend strip stays while the track holds the browsed sound unchanged. Tap the chip (or
   press it in FOCUS) and the sound from before the first detent comes back, exactly as it was. The toast says
   `UNDONE: SOUND AS BEFORE`.
4. Change any value of the browsed sound, or change the pattern, and the chip goes: the browsed sound is now yours. The
   next turn of **B** keeps a copy of it.

Each track keeps its own copy. One UNDO per browse. The `EDITED` tag in the header tells you before you turn **B** that
the track holds a sound of your own.

![The PLAY page with an edited sound: under MOTM ACID in the header a cream tag reads EDITED. FOLD reads 6 %.](img/manual/play-edited.png)

![The PLAY page after two detents of B: the header and the body read 606 SNARE, the toast reads 606 SNARE · UNDO RESTORES and the UNDO SOUND chip with a back arrow sits left of the SHIFT chip.](img/manual/play-browse.png)

![The same page after the toast: the legend strip reads A TRACK · B BROWSE · DATA PATTERN, the UNDO SOUND chip is still there.](img/manual/play-browse-chip.png)

![After a tap on UNDO SOUND: the header reads MOTM ACID with the EDITED tag again, FOLD 6 %, no UNDO SOUND chip.](img/manual/play-browse-undone.png)

**Encoder steps.** One detent moves a continuous value by 1/100 of its range. With **SHIFT** it moves 1/400. A value with named steps (MODE, RANGE …) moves one step per detent.

### HOME: the built-in help

![HOME on the PLAY page: a list titled CONTROLS PLAY with eleven rows, each a control and its job, for example ENCODER 1-4: TILT FOLD DECAY WOOD, on every sound (SHIFT: fine).](img/manual/home-play.png)

- Tap **HOME**. A list of the open page's controls covers the body.
- Each row names a control and says its job, in the words of the screen.
- The VIBE Box way is listed first. Pads and **◀ ▶** come last, marked `(VIBE FM)`.
- Each SEQ tab and each MATRIX tab has its own list.
- Tap **HOME** again, or press **RETURN**, to close it.

![HOME on SEQ GRID: a list titled CONTROLS SEQ · GRID with eleven rows, such as F1 LOCK: latch the cursor step: A walks it, 1-4 lock it.](img/manual/home-seq-grid.png)

### SHIFT and the SHIFT latch

- Hold **SHIFT** and use a control: you get its second job. The soft key captions change while SHIFT is down.
- Tap **SHIFT** (press and let go with nothing in between): SHIFT latches. The chip fills and reads `SHIFT LATCH`.
- Tap **SHIFT** again to let go. You can also tap the chip on the screen.
- The latch is for players who find holding two controls hard.
- On the VIBE, **SHIFT + K1–K6** play notes (the host's PLAY KEYS). This does not latch SHIFT.

![SEQ GRID with SHIFT latched: the chip at the right end of the legend strip is filled and reads SHIFT LATCH. The soft keys read FOLLOW, FILL, COPY P, PASTE P, CLEAR P, TRACK-.](img/manual/seq-grid-shift-latched.png)

### FOCUS: everything with DATA and one button

FOCUS lets you reach every control on the screen with **DATA** alone.

1. Hold the **DATA** push for 0.6 s. A light cyan frame appears.
2. Turn **DATA**. The frame walks: header, tabs, body, the four values, the soft keys, the chips (UNDO SOUND, SHIFT).
3. Press **DATA** on a key or a tab: it is pressed.
4. Press **DATA** on a value: you edit it. Turn **DATA** to change it. Press again to finish.
5. Hold **DATA** 0.6 s again, or press **RETURN**, to end FOCUS.

The header's track, sound and pattern are FOCUS items too (the sound browses like **B**, with the same `UNDO SOUND`). With an MPK mini or another small controller, use its wheel and its wheel press the same way.

![The PLAY page in FOCUS: a thin light cyan frame surrounds the T4 tab.](img/manual/play-focus.png)

### Touch

The VIBE Box screen is a touch screen. The plugin and the browser take mouse clicks the same way.

| Tap or drag | Result |
|---|---|
| A tab | Opens it. |
| The header's track badge | The next track. |
| A value cell | Drag up or down to change it. |
| A soft key | Presses it. |
| The SHIFT chip | Latches SHIFT. |
| The `UNDO SOUND` chip | Brings back the track's sound from before **B** browsed. |
| Page items | As listed in each page's reference (steps, jacks, plates, strips, rows). |

Touch is always a short way. Every job also has a control.

### Without pads and keys (VIBE Box)

The VIBE Box has no pads, no keys, no ENTER and no **◀ ▶**. Every job has another way:

| Job on the VIBE FM | On the VIBE Box |
|---|---|
| Play notes on the keys | A MIDI keyboard; **SHIFT + K1–K6** (the VIBE's six notes); the 25 touch plates on KEYS. |
| Play a track with pads 1–8 | **A** chooses the track, **F4 STRIKE** plays it. |
| Mute with pads 9–16 | **F5 MUTE**, or SEQ · PATTERN **F3 MUTES**, or FX · MIXER. |
| Tabs with **◀ ▶** | Tap the tab, or use FOCUS. |
| Step on / off with a pad | **A** to the step, then the **DATA** push. |
| Lock: hold a pad + turn encoders | **F1 LOCK** latch (7.2). |
| Plug a route with a pad | **A** row, **B** column, **DATA** push (5.4). |
| Choose a preset with pads 1–4 | **F6 PRESET**, or tap a preset plate. |
| ENTER for FOCUS | Hold the **DATA** push 0.6 s. |

### MOTION: FULL or CALM

Press **F3 MOTION** on PLAY to switch between FULL and CALM. The toast says `MOTION: CALM` or `MOTION: FULL`.

| | FULL (default) | CALM |
|---|---|---|
| Possum mouth | moves with the sound, under 1 flash per second (flash check 18 Dec 2026: 0 cycles in 8 s of the demo) | still |
| Vactrol lamp on PLAY | glows with the gate (measured 1.25 per second) | still |
| Scopes on MATRIX · SOURCES | run while playing (2.6 s across) | frozen |
| Cued pattern arrow | pulses 1.25 times per second | steady |
| Leveller needle | moves like a VU meter (300 ms) | moves like a VU meter |
| F3 key and tag | not lit | lit, and a `CALM` tag under the gate mode on PLAY |

MOTION is saved with the project.

![The PLAY page in CALM: the MOTION key is lit with a dot, a cream CALM tag sits under LOWPASS, and the legend strip shows the toast MOTION: CALM.](img/manual/play-calm.png)

### Accessibility

> **In short**
> - Nothing on the screen flashes faster than 2 times per second. CALM stops all motion.
> - Colour is never the only cue. Every state also has a shape, a word or a mark.
> - Actions that destroy work ask first (`SURE?`) and can be undone (`UNDO`). **B** browses and keeps your sound (`UNDO SOUND`).
> - Two-handed moves have one-handed ways: the SHIFT latch, the LOCK latch, FOCUS.

| Feature | What you get |
|---|---|
| Flash limit | No region of the screen flashes faster than 2 Hz. |
| MOTION CALM | Lamps, scopes, the possum and the cue arrow stand still. |
| Not by colour alone | Muted tracks show an X. Locks show a yellow frame **and** an `L`. Lit keys are inverted **and** have a dot. Plugged routes are filled **and** show an amount triangle. Conditional steps have a dot. |
| Toasts | Every message appears in the legend strip for 2.2 s. Important states also have a lasting chip or tag. |
| SURE? / UNDO | See the next table. |
| Latches and FOCUS | The SHIFT latch, the LOCK latch (chapter 7) and FOCUS replace two-handed moves. |

**SURE? and UNDO**

1. Press the key once. It lights and reads `SURE?`. A toast asks, for example `CLEAR TRACK 1?`.
2. Press it again within 3 s. The action happens. The toast says, for example, `CLEARED. AGAIN = UNDO`.
3. The key now reads `UNDO`. Press it to bring back what was there. The toast says `UNDONE: AS BEFORE`.
4. Any other action, or 3 s without a press, cancels `SURE?`.

There is one level of UNDO. These keys use SURE? and UNDO:

| Page | Keys |
|---|---|
| SEQ · GRID | CLEAR, CLEAR P (SHIFT), PASTE, PASTE P (SHIFT), PASTE S, NO LOCK |
| SEQ · STEP | NO LOCK |
| SEQ · SONG | DELETE |
| MATRIX · ROUTER | CLEAR, CLR ALL (SHIFT) |
| wherever the legend says `B BROWSE` | encoder **B**: no SURE? – it only previews; the `UNDO SOUND` chip undoes it (see "B browses" above) |

![SEQ GRID after one press of F5: the key reads SURE? and is lit. The toast in the legend strip reads CLEAR TRACK 1?.](img/manual/seq-grid-clear-sure.png)

![SEQ GRID after the second press: track 1 has no steps, F5 reads UNDO and the toast reads CLEARED. AGAIN = UNDO.](img/manual/seq-grid-cleared-undo.png)

## 4. A guided first session

> **In short**
> - Eight short exercises, about 15 minutes in all.
> - Each step says what to do and what you should see or hear.
> - Without pads (VIBE Box)? Each exercise says the other way.

### 4.1 Play a sound

1. Start THE RED PANEL. **Result:** the PLAY page, `T1 MOTM ACID` in the header.
2. Play a key (or a MIDI note). **Result:** an acid bass note. The LAMP in the LOW PASS GATE panel glows and fades.
3. Turn **A** one detent clockwise. **Result:** the header says `T2 BONGO LO`. The keys now play track 2, a low drum.
4. Turn **A** back to track 1.
5. Turn **encoder 1** (TILT) to the left while you play. **Result:** a darker bass. To the right it gets thinner and
   quieter. Set it back to 0.
6. Turn **B** one detent. **Result:** the header says `606 KICK` – track 1 now plays that sound. The toast says
   `606 KICK · UNDO RESTORES` and the `UNDO SOUND` chip appears. Tap the chip. **Result:** `MOTM ACID` is back.

### 4.2 Change the harmonics

1. Press **F1 HARM**. **Result:** SOUND · HARMONICS opens. Eight sliders H1–H8. The keys `H 1-4` (lit) and `H 5-8`.
2. Turn **encoder 2** (H2) up while you play. **Result:** the octave harmonic gets louder. The sound gets hollow and bright.
3. Press **F2 H 5-8**. Turn **encoder 4** (H8) up. **Result:** a high, glassy overtone.
4. Tap the **SCAN** tab. Turn **encoder 4** (S.MIX) to about 50 %. Then turn **encoder 1** (CENTER). **Result:** the window moves over the harmonics. The tone walks up and down the overtone series.

> CENTER changes the sound only when S.MIX is above 0 %. On MOTM ACID, S.MIX starts at 0 %.

### 4.3 Pluck the gate and lengthen the vactrol tail

1. Press **K2**. **Result:** GATE · LOW PASS GATE. Values MODE (LOWPASS), GATE, DECAY and RESO.
2. Hold **F4 STRIKE**. **Result:** track 1 plays while you hold the key. The LAMP glows.
3. Turn **encoder 3** (DECAY) to 90 % and strike again. **Result:** a long tail. The tone gets darker before it gets quieter.
4. Turn **encoder 3** down to 20 %. **Result:** a dry, short blip.
5. Set **encoder 3** back to 66 %.

### 4.4 Patch a route on the MATRIX

1. Press **K3**. **Result:** MATRIX · ROUTER. Rows ENV … PRESET, columns PITCH … PAN.
2. With pads (VIBE FM): the pads show the framed 4 × 4 window. Tap the pad for a route. **Result:** the jack fills and shows a triangle.
3. Without pads (VIBE Box): turn **A** to the row `RANDOM`. Turn **B** to the column `PAN`. Press the **DATA** push. **Result:** the route is plugged. Values: SOURCE RANDOM, DEST PAN, AMOUNT.
4. Turn **encoder 3** (AMOUNT) up. Play some notes. **Result:** each note lands at a new place in the stereo field.
5. Press the **DATA** push again to unplug it (or tap the pad again).

### 4.5 Play the demo

The demo is the song MOTM FULL. Song mode is on in a fresh project, so **PLAY** alone starts it.

1. Press **RETURN**. **Result:** PLAY.
2. Press **PLAY**. **Result:** a green triangle in the header. The header shows `C01` and `96 BPM`. MOTM FULL plays from row 1.
3. Press pad 9 (VIBE FM), or press **F5 MUTE** on track 1. **Result:** the bass stops. The tab T1 shows an X.
4. Unmute it the same way.
5. Let it play to the end, or press **STOP**. **Result:** the song stops. It stops by itself after row 19 (3 minutes 5 seconds).
6. Press **STOP** once more. **Result:** the song goes back to row 1. The next **PLAY** starts it from the top.

The header may show `EDITED` under MOTM ACID while the song plays. The song's bass is the same sound at another level, so it is not the factory sound of that name.

### 4.6 Turn song mode off and lock one step

While song mode is on, **PLAY** always plays the song. To loop and edit one pattern, turn song mode off first.

1. Press **STOP** twice. **Result:** the sequencer stops and goes back to row 1.
2. Press **K6**. Tap the **SONG** tab. Press **F1 SONG**. **Result:** F1 is no longer lit. The panel says PATTERN PLAYS. The toast says `PLAY LOOPS THE PATTERN`.
3. Tap the **GRID** tab. Turn **DATA** counter-clockwise until the header shows `A01`. **Result:** track 1's steps of A01 "MOTM" are shown.
4. Press **PLAY**. **Result:** A01 loops: one bar of acid bass at 95.9 BPM.
5. With pads: hold pad 5 and turn **encoder 1** (FOLD). Let go. **Result:** step 5 gets a yellow frame. Only step 5 sounds more folded.
6. Without pads (VIBE Box): turn **A** to step 5. Press **F1 LOCK**. **Result:** the header shows `LOCK S5`. Turn **encoder 1** (FOLD). Press **F1** again to let go.
7. Listen. **Result:** one note in the bar is brighter. The rest is unchanged.

![SEQ GRID with step 5 of A01 latched: a yellow LOCK S5 badge in the header, step 5 framed in yellow with corner blocks, the status line HOLD STEP 05 C2 V100 +LOCKS, the toast LOCK S5: TURN 1-4, and the FOLD value 14 % with a yellow frame and an L.](img/manual/seq-grid-lock-s5.png)

### 4.7 Build a small pattern on A02

A02 is empty. An empty pattern takes the sounds of the pattern you came from, so A02 starts with A01's eight sounds.

1. Press **STOP**. Turn **DATA** one detent clockwise. **Result:** the header shows `A02`. The grid is empty. T1 is still MOTM ACID.
2. Put trigs on steps 1, 5, 9 and 13 of track 1. With pads: tap pads 1, 5, 9 and 13. Without pads: turn **A** to each step and press the **DATA** push. **Result:** four blue trigs.
3. Press **PLAY**. **Result:** four bass notes per bar, looped.
4. Lock step 9 as in 4.6: hold pad 9 (or **A** to step 9, **F1 LOCK**) and turn **encoder 4** (DECAY) up. **Result:** the note on step 9 rings longer.
5. Give step 13 a condition. Tap the **STEP** tab. Turn **A** to step 13. Press **F5** (`ROW 1>2`). Turn **encoder 1** (COND) to `1:2`. **Result:** step 13 plays every second time round the pattern. On GRID it has a dot.
6. Press **STOP**.

Chapter 7 explains trigs, locks and conditions in full.

### 4.8 Turn song mode back on

1. Press **K6**. Tap the **SONG** tab.
2. Press **F1 SONG**. **Result:** F1 is lit. The panel says SONG PLAYS. The toast says `PLAY RUNS THE SONG`.
3. Press **PLAY**. **Result:** MOTM FULL plays from row 1 at its own tempo, 95.9 BPM. It stops by itself after row 19.

If you stopped the song part way, **PLAY** starts that row again. Press **STOP** twice to go back to row 1. Section 10.5 tells the whole story of the song.

## 5. Reference: pages and parameters

> **In short**
> - One section per page and tab, in the order K1–K6, after PLAY.
> - Each has a picture, a table of encoders and knobs, a table of soft keys, the pads, and the VIBE Box way.
> - Parameter tables follow at the end: sound, matrix, effects.
> - Every page also has: **F4 STRIKE** (play the track while held) and **F5 MUTE**, unless the table says otherwise.

### 5.1 PLAY (RETURN)

![The PLAY page while the demo plays: a green triangle in the header, the pattern C01 (the song's first row), 96 BPM, and a cream EDITED tag under MOTM ACID (the song's bass is the same sound at another level). The bars, values and keys are as when stopped.](img/manual/play-playing.png)

**What it is for:** playing and performing. It shows the selected track's harmonics and its gate.

**Tabs:** T1–T8, the eight tracks. Tap one, or turn **A**. A muted track shows an X on its tab.

| Control | Job |
|---|---|
| Encoder 1 | TILT (the slope over the eight harmonics) |
| Encoder 2 | FOLD |
| Encoder 3 | DECAY (the low pass gate) |
| Encoder 4 | WOOD |
| A / B / DATA | track / browse sounds / pattern |

**The four knobs act on every sound.** That is the rule of the start page: four fixed parameters, each of which changes
every factory sound. Each one is the sound's own parameter (the same value as on its SOUND or GATE tab), so a latched step
locks it and a DAW sees it like any other value. TILT tilts the harmonics whatever the scan does: at 0 the sliders sound
as set; to the left the upper harmonics drop (darker), to the right the lower ones drop – the fundamental most, so the
sound gets thinner and quieter (at the ends, 6 dB per harmonic). The scan window (CENTER) is on SOUND · SCAN; it is heard
only when S.MIX is above 0 % (6.2).

| Key | Plain | With SHIFT |
|---|---|---|
| F1 | HARM: to SOUND · HARMONICS | – |
| F2 | GATE: to the GATE page | – |
| F3 | MOTION: FULL or CALM | – |
| F4 | STRIKE: plays the track while held | – |
| F5 | MUTE the track | – |
| F6 | FILL while held | FILL stays on (`FILL ON` chip); again to stop |

**Pads (VIBE FM):** 1–8 play the tracks, 9–16 mute them.
**Without pads (VIBE Box):** **A** chooses the track, **F4** plays it, **F5** mutes it.

### 5.2 SOUND (K1)

**What it is for:** the oscillator side of the voice, and its noise. **Tabs:** HARMONICS · SCAN · TIMBRE · MOD OSC · PITCH/MIX · NOISE.

Soft keys on every SOUND tab: F3 `-`, **F4 STRIKE**, **F5 MUTE**, F6 `-`. **F1 / F2** choose which values the encoders show.

| Tab | Encoder 1 | Encoder 2 | Encoder 3 | Encoder 4 | F1 / F2 |
|---|---|---|---|---|---|
| HARMONICS | H1 (H5) | H2 (H6) | H3 (H7) | H4 (H8) | `H 1-4` / `H 5-8` |
| SCAN | CENTER (SERIES) | WIDTH (TILT) | TILT | S.MIX | `SCAN` / `SERIES` |
| TIMBRE | FOLD | SYM | WOOD | W.TONE | – |
| MOD OSC | M.RANGE | M.RATE | M.SHAPE | FM or AM | FM / AM |
| PITCH/MIX | TUNE (LEVEL) | FINE (PAN) | PORTA (SEND) | – | PITCH / MIX |
| NOISE | NOISE | N.COLOR | F>NOISE | – | – |

**Pads (VIBE FM):** 1–8 play the tracks, 9–16 mute them. **Without pads:** nothing is missing.

![SOUND HARMONICS on MOTM ACID: eight Easel-style sliders H1 to H8 with live bars. Values H1 100 %, H2 51 %, H3 39 %, H4 28 %. Keys: H 1-4 (lit), H 5-8, -, STRIKE, MUTE, -.](img/manual/sound-harmonics.png)

![SOUND SCAN: bars for harmonics 1 to 8 with a cream window outline that peaks at harmonic 2. At the top right of the panel: SERIES ON: HARMONICS 9 UP (MOTM ACID uses the series). Values CENTER H 2.4, WIDTH 40 %, TILT 0, S.MIX 0 %. Keys SCAN (lit) and SERIES.](img/manual/sound-scan.png)

**SERIES** sits on the SCAN tab, on **F2**. Press **F2 SERIES**: encoder 1 is SERIES and encoder 2 is TILT, side by side. Press **F1 SCAN** to go back to the scan values. The panel says the state in words, on both F-key pages: `SERIES OFF: 8 HARMONICS` or `SERIES ON: HARMONICS 9 UP`. The encoder shows the amount in %. SHIFT gives fine steps. HOME on the SOUND page lists it. It needs no pads and no keys.

![SOUND SCAN with F2 SERIES pressed: the panel text reads SERIES ON: HARMONICS 9 UP. Two values: SERIES 100 % and TILT 0. Keys SCAN and SERIES (lit).](img/manual/sound-series.png)

![SOUND TIMBRE: a wavefolder curve (in against out) and a WOOD BODY panel with a wood block picture. Values FOLD 0 %, SYM 0, WOOD 0 %, W.TONE 50 %.](img/manual/sound-timbre.png)

![SOUND MOD OSC: a sine wave picture, RANGE HIGH with the words audio rate: ratio, and FM and AM meters. Values M.RANGE HIGH, M.RATE 1:2.00, M.SHAPE 0 %, FM 0 %. Keys FM (lit) and AM.](img/manual/sound-modosc.png)

![SOUND PITCH/MIX: a PITCH panel reading 0 st, FINE -25 ct, PORTAMENTO OFF, and a MIX panel with bars for LEVEL, PAN and SEND. Values TUNE 0 st, FINE -25 ct, PORTA OFF; the fourth cell is empty. Keys PITCH (lit) and MIX. The tab row has six tabs; the last is NOISE.](img/manual/sound-pitch-mix.png)

**NOISE** is the last SOUND tab. Tap it on the VIBE Box (the touch tab row), or use FOCUS, or **◀ ▶** on the VIBE FM. Its three values are **encoder 1 NOISE** (the level; OFF means no noise), **encoder 2 N.COLOR** (LOW, FLAT or HIGH, one step per detent) and **encoder 3 F>NOISE** (how much the function generator opens the noise; 0 % = steady). Encoder 4 and the soft keys F1, F2, F3 and F6 are dim dashes. The panel draws the colour as a line on a chart from 20 Hz to 20 kHz (LOW falls to the right, FLAT is level, HIGH rises) and says the state in words: `NOISE IS ON` or `NOISE IS OFF`, the colour name, `more bass` / `even hiss` / `more top`, and the slope in dB per octave. The picture does not flash. Section 6.9 explains the module.

![SOUND NOISE: a chart of the noise colour from 20 Hz to 20 kHz with an orange line rising to the right, and the word HIGH at the top right. The right panel INTO THE GATE reads LEVEL -8.9 dB, NOISE IS ON, HIGH more top, +3 dB per octave, with the oscillator. Values NOISE -8.9 dB, N.COLOR HIGH, F>NOISE 0 %; the fourth cell is empty. Keys STRIKE and MUTE. The header shows the EDITED tag: the noise was turned up for this picture.](img/manual/sound-noise.png)

![HOME on SOUND, NOISE tab: the controls overview. Rows ENCODER 1-4, TABS (HARMONICS SCAN TIMBRE MOD OSC PITCH/MIX NOISE), F1 / F2, SERIES NOISE (SCAN F2: SERIES; NOISE tab: NOISE, N.COLOR, F>NOISE), F4 / F5, A / B / DATA, LOCK S5, SHIFT, FOCUS, RETURN, PADS / < >.](img/manual/home-sound-noise.png)

### 5.3 GATE (K2)

**What it is for:** the low pass gate and the two envelopes. **Tabs:** LOW PASS GATE · ENVELOPE · FUNCTION.

| Tab | Encoder 1 | Encoder 2 | Encoder 3 | Encoder 4 | F1 / F2 |
|---|---|---|---|---|---|
| LOW PASS GATE | MODE | GATE | DECAY | RESO or VEL | RESO / VEL |
| ENVELOPE | ATTACK | SUSTAIN | E.DECAY | E.MODE or E.TRIG | MODE / TRIG |
| FUNCTION, F1 TIMES | F.ATK | F.DEC | F.MODE | – | TIMES / DEPTHS |
| FUNCTION, F2 DEPTHS | F>PITCH | F>GATE | F>NOISE | F.DEC | TIMES / DEPTHS |

Soft keys: F3 `-`, **F4 STRIKE** (watch the lamp), **F5 MUTE**, F6 `-`.
**Pads (VIBE FM):** 1–8 play the tracks, 9–16 mute them. **Without pads:** nothing is missing.

![GATE LOW PASS GATE while F4 is held: a curve titled VACTROL RESPONSE labelled LOWPASS, and a LAMP panel with a lit lamp and a bar. Values MODE LOWPASS, GATE 2 %, DECAY 66 %, RESO 70 %. RESO and STRIKE are lit.](img/manual/gate-lpg-strike.png)

![GATE ENVELOPE: an attack-hold-decay shape labelled SUSTAINED, a NOW lamp and the word KEY. Values ATTACK 4.6 ms, SUSTAIN 0 ms, E.DECAY 5.0 ms, E.MODE SUSTAINED. Keys MODE (lit) and TRIG.](img/manual/gate-envelope.png)

**FUNCTION** sits beside ENVELOPE, so the two envelopes are found together. Tap the third tab. **F1 TIMES** shows **encoder 1 F.ATK**, **encoder 2 F.DEC** and **encoder 3 F.MODE**. **F2 DEPTHS** shows **encoder 1 F>PITCH**, **encoder 2 F>GATE**, **encoder 3 F>NOISE** and, as a help while you set them, **encoder 4 F.DEC** again. The lit soft key says which set you are on. F3 and F6 are dim dashes. The left panel draws the shape (a straight rise, a curved fall; a repeat when F.MODE is CYCLE, a flat top when it is SUSTAINED) and writes the three depths in words with their signs: `TO PITCH +17.3 st`, `TO GATE 0`, `TO NOISE 53 %`. The picture's time scale is its own, as the ENVELOPE picture's is. The panel **NOW** has a round lamp and a bar. The bar is the true level of the function generator; the lamp follows it slowly and never flashes faster than twice a second. In MOTION CALM the lamp is steady, as the other lamps are. Section 6.10 explains the module.

![GATE FUNCTION with F1 TIMES lit: a green attack-decay shape labelled TRANSIENT, the words TO PITCH 0.00 st, TO GATE 0, TO NOISE 0 %, and a NOW panel with a dark lamp, an empty bar and the label F.GEN. Values F.ATK 1.0 ms, F.DEC 100 ms, F.MODE TRANSIENT; the fourth cell is empty. Keys TIMES (lit), DEPTHS, STRIKE, MUTE.](img/manual/gate-function.png)

![GATE FUNCTION with F2 DEPTHS lit: TO PITCH +17.3 st, TO GATE 0, TO NOISE 53 %. Values F>PITCH +17.3 st (a bar from the centre to the right), F>GATE 0 (centred), F>NOISE 53 %, F.DEC 100 ms. Keys TIMES and DEPTHS (lit).](img/manual/gate-function-depths.png)

![HOME on GATE, FUNCTION tab: rows ENCODER 1-4, TABS (LOW PASS GATE / ENVELOPE / FUNCTION), F1 / F2 (RESO / VEL, E.MODE / E.TRIG, TIMES / DEPTHS), FUNCTION (F.ATK F.DEC F.MODE | F>PITCH F>GATE F>NOISE), F4 / F5, A / B / DATA, LOCK S5, SHIFT, FOCUS, RETURN, PADS / < >.](img/manual/home-gate-function.png)

### 5.4 MATRIX (K3)

**What it is for:** patching modulation. **Tabs:** ROUTER · SOURCES · SVS.

#### ROUTER

![MATRIX ROUTER on MOTM ACID: source rows ENV to PRESET and destination columns PITCH to PAN. ENV to LPG and PRESS to LPG are plugged, each with an up triangle for its amount. A frame marks the 4 by 4 pad window. Legend: A SOURCE · B DEST · DATA PATTERN · PUSH PLUG. Values SOURCE ENV, DEST PITCH, AMOUNT OFF, WIN ROW R1 C1. Keys TOP L (lit), TOP R, BOT L, BOT R, CLEAR, INVERT.](img/manual/matrix-router.png)

A plugged route is a filled jack with a triangle. A triangle pointing up is a positive amount; down is negative. Its height grows with the amount.

| Control | Plain | With SHIFT |
|---|---|---|
| A | source (row) | track |
| B | destination (column) | browse sounds (as on every page) |
| DATA / push | pattern / plug or unplug the cursor route | – |
| Encoder 1 / 2 | as A / B | – |
| Encoder 3 | AMOUNT, −100 to +100, 2 per detent; 0 = off | 1 per detent |
| Encoder 4 | the pad window up / down (WIN ROW) | left / right (WIN COL) |

| Key | Plain | With SHIFT |
|---|---|---|
| F1–F4 | the pad window to a quarter: TOP L, TOP R, BOT L, BOT R | – |
| F5 | CLEAR the cursor route (SURE?/UNDO) | CLR ALL: every route of the track (SURE?/UNDO) |
| F6 | INVERT the amount's sign | STRIKE the track while held |

**Touch:** tap a jack to move the cursor there. Tap it again to plug or unplug it.
**Pads (VIBE FM):** the framed 4 × 4 part of the matrix. Tap a pad = route on or off. Hold a pad and turn **encoder 3** = its amount.
**Without pads (VIBE Box):** **A** and **B** move the cursor, the **DATA** push plugs, **encoder 3** sets the amount.

**The amount a route is plugged with.** The **DATA** push (or a pad, or a second tap) plugs a route at the amount it
keeps. Factory sounds keep +40 on every route they leave unplugged (+8 on PITCH), so on a factory sound a route is heard
at once at +40. A route that was plugged and unplugged keeps its last amount. Only a route whose amount is 0 – turned down
to 0 with **encoder 3**, which also unplugs it – comes back at +50. **Encoder 3** on an unplugged route starts from 0: its
first detent plugs the route at ±2.

#### SOURCES

![MATRIX SOURCES: a PULSER scope reading OFF 2.00 Hz, a RANDOM scope reading STEPPED 1.58 Hz, an ENV TRIG switch on KEY, and an ENVELOPE lamp. Values P.RATE 2.00 Hz, P.MODE OFF, R.RATE 1.58 Hz, SMOOTH 0 %. Keys KEY (lit), PULSER, BOTH, STRIKE, MUTE, TRACK+.](img/manual/matrix-sources.png)

| Control | Job |
|---|---|
| Encoders 1–4 | P.RATE, P.MODE, R.RATE, SMOOTH |
| F1 / F2 / F3 | The envelope is fired by KEY / PULSER / BOTH (this is E.TRIG) |
| F4 / F5 | STRIKE / MUTE |
| F6 | TRACK+ (SHIFT: TRACK-) |

**Touch:** tap KEY, PULSER or BOTH. **Pads (VIBE FM):** pads 1–8 select the track. **Without pads:** **A** or **F6** select the track.

#### SVS (sequential voltage source)

![MATRIX SVS: five stage sliders with the lamp of stage 1 lit, STAGES 3 4 5 with 5 selected, STEPS ON EACH KEY / TRIG, and an OUT meter at 0 %. Values SVS 1 0 %, SVS 2 25 %, SVS 3 50 %, SVS 4 75 %. Keys ROW 1>2, STAGES, CLOCK, STRIKE, MUTE, TRACK+.](img/manual/matrix-svs.png)

| Control | Row 1 | Row 2 (after F1) |
|---|---|---|
| Encoders 1–4 | SVS 1, SVS 2, SVS 3, SVS 4 | SVS 5, STAGES, S.CLOCK, – |

| Key | Job |
|---|---|
| F1 | `ROW 1>2` / `ROW 2>1`: flips the encoder row |
| F2 | STAGES: 3, 4 or 5 |
| F3 | CLOCK: steps on EACH KEY / TRIG, or on THE PULSER |
| F4 / F5 | STRIKE / MUTE |
| F6 | TRACK+ (SHIFT: TRACK-) |

**Touch:** a slider (selects its row), a stage disc, the clock. A locked stage has a yellow corner flag.

### 5.5 KEYS (K4)

**What it is for:** the Easel-style keyboard: arpeggiator, hold, legato, octave, preset voltages. Chapter 8 explains it. **Tabs:** ARP · KEYBOARD · PRESETS.

| Tab | Encoder 1 | Encoder 2 | Encoder 3 | Encoder 4 | F6 |
|---|---|---|---|---|---|
| ARP | MODE | RATE | OCTAVES | GATE | PRESET (next) |
| KEYBOARD | OCTAVE | TRANSP | PORTA | PRESET | MIDI (OMNI / MULTI) |
| PRESETS | PRESET 1 | PRESET 2 | PRESET 3 | PRESET 4 | PRESET (next) |

| Key | Job (lit = on) |
|---|---|
| F1 | ARP |
| F2 | HOLD |
| F3 | LEGATO |
| F4 / F5 | STRIKE / MUTE |

**Touch:** 25 plates play notes; the four preset plates; the ARP, HOLD and LEGATO chips.

| Pads (VIBE FM) | Job |
|---|---|
| 1–4 | preset 1–4 |
| 5 / 6 / 7 | ARP / HOLD / LEGATO |
| 8 | the next arp mode |
| 9 / 10 | octave − / + |
| 11 / 12 | arp rate − / + |
| 13–16 | plates C E G C (notes 60, 64, 67, 72) |

**Without pads (VIBE Box):** the encoders and F1–F3, F6 do every pad job. The touch plates play notes.

![KEYS ARP: a touch keyboard of 25 plates, OCT 0 TRANSPOSE 0, preset plates 1 to 4 with 1 selected, UP · 1/16 · 1 OCT, and chips ARP HOLD LEGATO. Values MODE UP, RATE 1/16, OCTAVES 1, GATE 50 %. Keys ARP, HOLD, LEGATO, STRIKE, MUTE, PRESET.](img/manual/keys-arp.png)

![KEYS KEYBOARD: the same keyboard with the line MIDI OMNI. Values OCTAVE 0, TRANSP 0 st, PORTA OFF, PRESET 1. F6 reads MIDI.](img/manual/keys-keyboard.png)

![KEYS PRESETS: values PRESET 1 0.0 V, PRESET 2 3.3 V, PRESET 3 6.7 V, PRESET 4 10.0 V.](img/manual/keys-presets.png)

### 5.6 FX (K5)

**What it is for:** the spring reverb, the levelling amplifier and the mixer. Chapter 9 explains the effects. **Tabs:** SPRING · LEVELER · MIXER. **F4 STRIKE** and **F5 MUTE** on every tab.

| Tab | Encoder 1 | Encoder 2 | Encoder 3 | Encoder 4 | Keys |
|---|---|---|---|---|---|
| SPRING | SPRING (the return level) | DECAY | TONE | DRIP | F1–F3 `-` |
| LEVELER | PEAK RD | GAIN | MODE | ON | F1 ON, F2 LIMIT |
| MIXER | LEVEL | PAN | SEND | MASTER | F6 SOLO |

On MIXER, encoders 1–3 work on the selected strip. **A**, or a tap on a strip, selects the track.
**Pads (VIBE FM):** 1–8 play the tracks, 9–16 mute them.

![FX SPRING: a tank with three springs. Values SPRING 50 %, DECAY 2.0 s, TONE 0, DRIP 40 %.](img/manual/fx-spring.png)

![FX LEVELER while the demo plays: a cream VU face marked 20 10 7 5 3 1 0 with the needle near 0, labelled GAIN RED. dB; a LEVELLING AMP panel reading IN CIRCUIT with a green LED and -0.1 dB; L and R meters. Values PEAK RD 44, GAIN 0.0 dB, MODE COMPRESS, ON ON. Keys ON (lit), LIMIT.](img/manual/fx-leveler-playing.png)

![FX MIXER: eight channel strips with M and S buttons, faders and pan, strip T1 framed. Values LEVEL -2.8 dB, PAN C, SEND 8 %, MASTER -2.2 dB. F6 reads SOLO.](img/manual/fx-mixer.png)

### 5.7 SEQ (K6)

**What it is for:** the step sequencer, patterns and the song. **Tabs:** GRID · STEP · PATTERN · SONG. Chapter 7 explains the concepts. Saving, loading and NEW are in the PROJECT section (chapter 14).

#### GRID

![SEQ GRID while the demo plays: four rows of 16 steps (steps 1, 17, 33, 49 begin the rows), filled with the blue trigs and lock trigs of the bass, and an overview of the eight tracks on the right. The header reads C01 and 96 BPM. The status line reads STEP 01 OFF and LEN 64 1x. Legend A STEP · B NOTE · DATA PATTERN · PUSH TRIG. Values FOLD 0 %, CENTER H 2.4, FM 0 %, DECAY 66 %. Keys LOCK, FILL, COPY, PASTE, CLEAR, TRACK+.](img/manual/seq-grid-playing.png)

| Control | Plain | With SHIFT |
|---|---|---|
| A | the cursor step | rotate the track's steps |
| B | the cursor step's note | its octave |
| DATA | pattern | – |
| DATA push | cursor step on / off | – |
| Encoders 1–4 | FOLD, CENTER, FM, DECAY of the sound. With a step latched: lock that step. | fine |

| Key | Plain | With SHIFT | A step latched |
|---|---|---|---|
| F1 | LOCK: latch the cursor step | FOLLOW: the view follows the playhead | LOCK (lets go) |
| F2 | FILL while held | FILL stays on | FILL |
| F3 | COPY the track | COPY P: the pattern | COPY S: the step |
| F4 | PASTE the track * | PASTE P * | PASTE S * |
| F5 | CLEAR the track * | CLEAR P: all tracks * | NO LOCK: the step's locks * |
| F6 | TRACK+ | TRACK- | RELEASE |

\* = SURE? / UNDO. COPY and PASTE of a track take its steps and its sound. CLEAR removes the steps and keeps the sound.

**Touch:** tap a step to switch it. Tap a row number to show that row. Tap an overview row to select that track.
**Pads (VIBE FM):** the 16 steps of the shown row. Tap = on / off. Hold a pad and turn encoders 1–4 = lock. Hold a pad and play a key = the step's note.
**Without pads (VIBE Box):** **A** + **DATA** push for steps; **F1 LOCK** for locks (chapter 7).

#### STEP

![SEQ STEP on A01: a strip of 16 steps with step 5 framed. Text: STEP 05 NOTE TRIG C2 VEL 100; 1 LEN 2 MICRO 0; 2 COND - RTG OFF; a LOCKS panel listing TUNE 0 st, FOLD 14 % and H2 39 %. The toast reads STEP RELEASED. Values NOTE C2, VEL 100, LEN 2, MICRO 0/24. Keys LOCK, PREVIEW, NO LOCK, TYPE, ROW 1>2, STEP+.](img/manual/seq-step.png)

| Control | Row 1 | Row 2 (after F5) |
|---|---|---|
| Encoder 1 | NOTE | COND |
| Encoder 2 | VEL (SHIFT: ×10) | RETRIG |
| Encoder 3 | LEN (SHIFT: ×4 quarter steps) | SLIDE |
| Encoder 4 | MICRO, −23 to +23 /24 | ACCENT |
| A / B | the step / its note (SHIFT: octave) | |

| Key | Job |
|---|---|
| F1 | LOCK: latch the step (lock it on GRID or a sound page) |
| F2 | PREVIEW: hear the step with its locks |
| F3 | NO LOCK: clear the step's locks * |
| F4 | TYPE: note trig > lock trig > off |
| F5 | `ROW 1>2` / `ROW 2>1`: flips the encoder rows |
| F6 | STEP+: the next step |

**Touch:** tap the strip to choose a step. The header shows `Sn HELD` (outlined) here: STEP's encoders edit the step, they do not lock.

![SEQ STEP with the second encoder row: values COND -, RETRIG OFF, SLIDE OFF, ACCENT OFF; ROW 2>1 lit.](img/manual/seq-step-row2.png)

#### PATTERN

![SEQ PATTERN in a fresh project: cell A01 has an arrow; A02 to A16 are empty. Text: PADS: PATTERNS; A01 MOTM STOPPED; CHANGE: AT THE PATTERN'S END; TEMPO: THIS PATTERN'S OWN; LENGTH + SCALE: ALL TRACKS; mute dots 1 to 8. Values LENGTH 16, SCALE 1x, SWING 50 %, PAT BPM 95.9. Keys BANK A, AT END, MUTES, CLICK, BPM/PAT (lit), TRK LEN.](img/manual/seq-pattern.png)

| Control | Job |
|---|---|
| Encoder 1 | LENGTH, 1–64 steps (SHIFT: by 16). With TRK LEN: `Tn LEN` of the selected track (SHIFT: M.LEN, the master). |
| Encoder 2 | SCALE: 1/8x 1/4x 1/2x 3/4x 1x 3/2x 2x. With TRK LEN: `Tn SCL` (SHIFT: M.SCALE). |
| Encoder 3 | SWING, 50–80 % |
| Encoder 4 | TEMPO, 30–300 BPM (SHIFT: 0.1 steps). While **BPM/PAT** is lit it reads PAT BPM and sets this pattern's own tempo. |
| DATA | the pattern, AT END or AT ONCE as F2 says |
| A / B | track / browse sounds. In MUTES mode the push mutes the track (SHIFT: solo). |

| Key | Plain | With SHIFT |
|---|---|---|
| F1 | BANK: next bank A–D | previous bank |
| F2 | AT END / AT ONCE: when a new pattern takes over | – |
| F3 | MUTES: the cells become mutes (1–8) and tracks (9–16) | – |
| F4 | CLICK: the metronome | – |
| F5 | BPM/PAT: each pattern keeps its own tempo. Lit in the factory project. | – |
| F6 | TRK LEN: each track has its own length and scale | – |

**BPM/PAT in the factory project.** **F5 BPM/PAT** is lit at first. So each pattern plays at the tempo stored in it: A01 and the song MOTM FULL at 95.9 BPM. Every empty pattern stores 108 BPM. Press **F5** to turn it off. Then every pattern plays at the project's tempo, 108 BPM at first.

**Touch and pads (VIBE FM):** a cell selects that pattern. In MUTES mode: a cell 1–8 mutes (SHIFT: solo), 9–16 selects the track.
**Without pads:** **DATA** selects the pattern; **A** + the **DATA** push in MUTES mode mute.

![SEQ PATTERN in MUTES mode: cells 1 to 8 with track colour bands, TRK 1 to 8 below, the text PADS: MUTES (SHIFT = SOLO), the legend ending PUSH MUTE, and MUTES lit.](img/manual/seq-pattern-mutes.png)

#### SONG

![SEQ SONG after F1 SONG turned song mode off, stopped, row 1 framed: columns ROW, PAT, REP and 1 to 8. Rows 01 to 05 are C01 to C05, each x1, with eight solid dots (no track is muted). The SONG panel: PATTERN PLAYS, STOPS AT END, ROW 1 OF 19, MUTES OF T1, PADS 1-8: MUTES, PADS 9-13: ROWS. Legend A TRACK · B BROWSE · DATA ROW · PUSH GO. Values PATTERN C01, REPEATS x1, MUTES T1 PLAYS, ROW 1/19. Keys SONG (not lit), LOOP, INSERT, DELETE, END, GO.](img/manual/seq-song.png)

| Control | Job |
|---|---|
| DATA, Encoder 4 | the row |
| DATA push | GO: the song goes to this row (switches song mode on) |
| Encoder 1 | PATTERN of the row (SHIFT: by bank) |
| Encoder 2 | REPEATS, 1–64 |
| Encoder 3 | MUTES: the track in bold plays or is muted in this row |
| A / B | the track for MUTES / browse sounds |

| Key | Job |
|---|---|
| F1 | SONG: lit = PLAY runs the song; not lit = PLAY loops the pattern |
| F2 | LOOP: the song starts over at its end |
| F3 | INSERT: a new row after the cursor (the current pattern, ×1) |
| F4 | DELETE the row * |
| F5 | END: the song ends after this row. One END at most: see "What F5 END does" below |
| F6 | GO: the song goes to this row |

**Touch:** tap a row; tap a dot to mute. **Pads (VIBE FM):** 1–8 = the row's mutes; 9–13 = the five rows on the screen,
top to bottom (the lit one is the cursor row, an orange one is playing). Pads 14–16 are dark and do nothing. To reach a row
below the list, turn **DATA** (or **encoder 4**): the list scrolls with the cursor, and the pads follow it.
**Without pads:** **A** chooses the track, **encoder 3** mutes it.

![SEQ SONG while the demo plays: the header reads C01 and 96 BPM with a green triangle; an orange arrow on row 01 C01 with 1/1, the SONG PLAYS lamp lit, NOW ROW 1 REP 1, and the SONG key lit.](img/manual/seq-song-playing.png)

**The factory song has 19 rows.** Only five show at once. Turn **DATA** to scroll. The picture below has the cursor on the last row, 19. It carries the END tag.

![SEQ SONG scrolled to the end: rows 15 C15, 16 C16, 17 D01, 18 D02, and 19 D03 framed, with an END tag. The panel says SONG PLAYS, ROW 19 OF 19, NOW ROW 1 REP 1. Values PATTERN D03, REPEATS x1, MUTES T1 PLAYS, ROW 19/19. The SONG and END keys are lit. The song was played from row 1 and stopped twice, so it is back on row 1; song mode is still on.](img/manual/seq-song-end.png)

**What F5 END does.** I read this from the firmware (`rp_ui_seq.c`, `rp_seq.c`).
1. **F5** works on the row under the cursor.
2. If that row has no END, **F5** removes any other END. Then it puts the END on this row. A song has one END at most.
3. If that row has the END, **F5** removes it.
4. The song stops after the row with the END. Rows after an END are drawn dim. They do not play.
5. With no END, the song stops after its last row.
6. With **F2 LOOP** lit, the song starts over at row 1 instead of stopping.
7. Nothing is deleted. The rows stay. Only the END tag moves.

The factory song has its END on row 19, its last row. So the END changes nothing there. If you add rows after it, move the END with **F5**, or the new rows will not play.

### 5.8 Sound parameters

Every track has these 57 parameters. "Abbr." is the name on the screen. Values in % run 0–100 %.

**Oscillator and scan (SOUND)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Tune | TUNE | −24 to +24 st | 0 st | Coarse pitch in semitones. |
| Fine | FINE | −100 to +100 ct | 0 ct | Fine pitch in cents. |
| Harmonic 1–8 | H1–H8 | 0–100 % | 100, 50, 30, 20, 10, 5, 0, 0 % | The level of each harmonic. H1 is the fundamental. |
| Scan Center | CENTER | H 1.0 to H 8.0 | H 2.4 | Where the scan window sits. Heard only when S.MIX is above 0. |
| Scan Width | WIDTH | 0–100 % | 40 % | How many harmonics the window lets through: one at 0 %, all at 100 %. |
| Scan Tilt | TILT | −100 to +100 | 0 | Leans the spectrum: dark below 0, bright above 0 (the fundamental drops most: thinner and quieter). Up to 6 dB per harmonic. Works at any S.MIX. PLAY encoder 1. |
| Scan Mix | S.MIX | 0–100 % | 0 % | 0 % = the sliders alone; 50 % = sliders × window; 100 % = the window alone. |
| Series | SERIES | 0–100 % | 0 % (off) | Continues the harmonic series above the 8 sliders (harmonics 9 up to 512), so a saw setting becomes a full sawtooth. 0 % = off: the sound is exactly as before. SOUND · SCAN, F2. Follows TILT. Stored with the sound; a DAW automation parameter (`T1 Series`). |

**Noise (SOUND · NOISE)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Noise | NOISE | OFF to 0 dB (0–100 %, square law) | OFF | The level of the noise before the gate. OFF = the noise is not computed at all and the sound is exactly as before. 50 % = −12 dB. Automatable (`T1 Noise`). |
| Noise Color | N.COLOR | LOW / FLAT / HIGH | FLAT | LOW falls 3 dB per octave (more low end). FLAT is white (level). HIGH rises 3 dB per octave (more top). The three have the same loudness. A stepped value. |
| FG > Noise | F>NOISE | 0–100 % | 0 % | How much the function generator opens the noise (GATE · FUNCTION · DEPTHS). 0 % = the noise stays at NOISE. 100 % = the noise follows the function generator. |

**Timbre (SOUND · TIMBRE)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Fold | FOLD | 0–100 % | 15 % | How hard the wavefolder folds. Brighter and buzzier as it rises, in steps. |
| Symmetry | SYM | −100 to +100 | 0 | Off-centre folding. Adds even harmonics: a reedier, hollower buzz. |
| Wood | WOOD | 0–100 % | 30 % | The wooden body: a resonant block and soft saturation. |
| Wood Tone | W.TONE | 0–100 % | 50 % | The size of the body: 0 % = a big log (90 Hz), 100 % = a small block (700 Hz). |

**Mod oscillator (SOUND · MOD OSC)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Mod Range | M.RANGE | LOW / HIGH | HIGH | LOW = an LFO. HIGH = audio rate, a ratio to the note. |
| Mod Rate | M.RATE | LOW: 0.05–50 Hz. HIGH: ratio 1:0.25 to 1:16 | 50 % (HIGH: about 1:2) | The speed. In HIGH it snaps to 0.25 0.5 0.75 1 1.5 2 3 4 5 6 7 8 9 10 12 16 near those values; between them it is inharmonic. |
| Mod Shape | M.SHAPE | 0–100 % | 0 % | Sine, then triangle, saw, square. |
| FM | FM | 0–100 % | 0 % | Frequency modulation depth. Index = 8 × FM². Clangs and bells. |
| AM | AM | 0–100 % | 0 % | Amplitude modulation depth. Tremolo (LOW) or ring-mod tones (HIGH). |

**Low pass gate and envelope (GATE)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Gate Mode | MODE | LOWPASS / COMBO / GATE | COMBO | LOWPASS: tone only. COMBO: tone and level. GATE: level only. |
| Gate Level | GATE | 0–100 % | 0 % | How far the gate stands open without a strike. 0 % = a pure pluck. |
| Gate Decay | DECAY | 0–100 % | 50 % | The vactrol's memory: how long the tail rings. |
| Gate Reso | RESO | 0–100 % | 20 % | Resonance of the filter. Up to +22.6 dB peak. It never self-oscillates. |
| Gate Velocity | VEL | 0–100 % | 60 % | How much the velocity scales the strike. 0 % = every note full. |
| Env Attack | ATTACK | 1 ms – 2 s | 1 ms | Rise time. |
| Env Sustain | SUSTAIN | 0 – 4 s | 0 ms | A time at full level, not a level. |
| Env Decay | E.DECAY | 5 ms – 10 s | about 105 ms | Fall time. |
| Env Mode | E.MODE | TRANSIENT / SUSTAINED / CYCLE | TRANSIENT | See chapter 6. |
| Env Trigger | E.TRIG | KEY / PULSER / BOTH | KEY | What fires the envelope. The function generator follows the same setting. |

**Function generator (GATE · FUNCTION)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| FG Attack | F.ATK | 1 ms – 10 s (exponential scale) | 1 ms | Rise time. The rise is a straight line. |
| FG Decay | F.DEC | 1 ms – 10 s (exponential scale) | 100 ms | Fall time. The fall looks exponential and ends exactly at this time. Automatable (`T1 FG Decay`). |
| FG Mode | F.MODE | TRANSIENT / SUSTAINED / CYCLE | TRANSIENT | TRANSIENT: rise and fall, whatever the key does. SUSTAINED: holds at the top while the key is down. CYCLE: repeats while the key is down. A stepped value. |
| FG > Pitch | F>PITCH | −48 to +48 st at the ends; 0 st at the centre | 0 st | How far the function generator moves the pitch. Positive: the note starts high and falls to its pitch. Negative: it starts low and rises. Fine near the centre (square law). Automatable (`T1 FG Pitch`). |
| FG > Gate | F>GATE | −100 to +100 | 0 | How far the function generator opens (+) or closes (−) the gate, as the matrix's LPG destination does. Automatable (`T1 FG Gate`). |
| FG > Noise | F>NOISE | 0–100 % | 0 % | As above: it is also on SOUND · NOISE. Automatable (`T1 FG Noise`). |


**Sources (MATRIX · SOURCES and SVS)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Pulser Rate | P.RATE | FREE: 0.1–40 Hz. SYNC: 1/1 1/2 1/2T 1/4 1/4T 1/8 1/8T 1/16 1/16T 1/32 | 50 % (2.00 Hz) | The pulser's speed. |
| Pulser Mode | P.MODE | OFF / FREE / SYNC | OFF | SYNC follows the tempo. |
| Random Rate | R.RATE | 0.05–50 Hz | 50 % (1.58 Hz) | How often the random source takes a new value. |
| Random Smooth | SMOOTH | 0–100 % | 0 % | 0 % = steps. 100 % = glides all the way between values. |
| Stage 1–5 | SVS 1–SVS 5 | 0–100 % | 0, 25, 50, 75, 100 % | The five stage voltages. |
| Stages | STAGES | 3 / 4 / 5 | 5 | How many stages run. |
| Stage Clock | S.CLOCK | KEY / PULSER | KEY | What steps the SVS: each note or trig, or the pulser. |

**Pitch and mix (SOUND · PITCH/MIX)**

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Portamento | PORTA | OFF, up to 2 s | OFF | Glide time between notes. |
| Level | LEVEL | OFF to 0 dB | 80 % (−3.9 dB) | Track level (square law: 50 % = −12 dB). |
| Pan | PAN | L 100 to R 100 | C | Stereo position. |
| Spring Send | SEND | 0–100 % | 20 % | How much goes to the spring reverb. |

Each factory sound changes some of these defaults (chapter 10).

### 5.9 Matrix sources and destinations

**Sources** (rows, top to bottom)

| Source | Range | What it is |
|---|---|---|
| ENV | 0 to +1 | The envelope (GATE · ENVELOPE). |
| MOD | −1 to +1 | The mod oscillator's wave. |
| RANDOM | −1 to +1 | The random source (R.RATE, SMOOTH). |
| PULSER | 0 to +1 | The pulser's pulses. |
| PRESS | 0 to +1 | Pressure: aftertouch, CC1, the expression pedal. |
| KEY | −1 to +1 | The note: (note − 60) / 48. Higher notes give more. |
| SVS | 0 to +1 | The sequential voltage source's current stage. |
| PRESET | 0 to +1 | The preset voltage chosen on KEYS (0–10 V shown). |

**Destinations** (columns, left to right). Full scale = the change at amount +100 with the source at 1.

| Destination | Full scale at +100 |
|---|---|
| PITCH | ±24 semitones |
| SCAN | ±100 % of CENTER |
| WIDTH | ±100 % of WIDTH |
| FOLD | ±100 % of FOLD |
| FM | ±100 % of FM |
| LPG | ±100 % of the gate's opening |
| M.RATE | ±4 octaves of the mod rate |
| PAN | ±100 % of the pan range |

Amounts run −100 to +100. An amount of 0 is off.

### 5.10 Effect parameters

These are global, not per track. They sit on FX.

| Name | Abbr. | Range | Default | What it does |
|---|---|---|---|---|
| Spring Mix | SPRING | 0–100 % | 50 % | The spring's return level (square law). |
| Spring Decay | DECAY | 0.5–6 s | 2.0 s | The reverb time (RT60). |
| Spring Tone | TONE | −50 to +50 | 0 | Dark to bright: how fast the highs die, and the output filter. |
| Spring Drip | DRIP | 0–100 % | 40 % | How hard the tank is driven: the wet "splash". |
| Peak Reduction | PEAK RD | 0–100 | 44 | How much levelling. Threshold = +12 − 52 × (PEAK RD / 100) dBFS. 0 = none. |
| Gain | GAIN | 0 to +24 dB | 0 dB | Make-up gain after the leveller. |
| Mode | MODE | COMPRESS / LIMIT | COMPRESS | 3:1 or 12:1. |
| Leveller | ON | OFF / ON | ON | Leveller in or out (a 15 ms crossfade). |
| Master | MASTER | OFF to 0 dB | 88 % (−2.2 dB) | The output level (square law). |

## 6. The voice explained

> **In short**
> - Eight harmonics make the raw tone. The scan window picks which ones sound.
> - FOLD adds bright harmonics. WOOD adds a resonant wooden body.
> - The low pass gate is struck by each note and closes slowly, like a vactrol.
> - The envelope reaches the gate only through the matrix route ENV → LPG.
> - NOISE adds a noise (LOW, FLAT or HIGH) before the gate. The function generator is a second, faster envelope with its own depths for pitch, gate and noise (6.9, 6.10).
> - The sources (envelope, pulser, random, SVS, pressure, key, presets) move everything else through the matrix.

### 6.1 The harmonic oscillator

The oscillator adds eight sine waves. Harmonic 1 is the note. Harmonic 2 is one octave up. Harmonic 3 is an octave and a fifth up, and so on. The sliders H1–H8 set their levels.

| Slider shape | Sound |
|---|---|
| H1 only | A pure, flute-like sine. |
| H1, H3, H5, H7 (odd only) | Hollow, like a clarinet or a woodblock. |
| All falling: 100, 50, 33, 25 … | Bright and buzzy, like a saw wave. |
| H1 and one high harmonic | Organ-like, or bell-like with FM. |

Each track drifts by up to ±1.5 cents, and each harmonic sags a little. This keeps the tone alive.

**SERIES: past the eighth harmonic.** Eight sines make a saw that stops at the 8th harmonic. On a low note that is dark and a little hollow, because a low note has many more harmonics below the top of your hearing. SERIES continues the series above the sliders, harmonic 9, 10, 11 and on up to 512. Each one is a true sine, and each is quieter than the one before it by the saw's rule: level = 1 ÷ its number. The odd ones start from H7's level, the even ones from H8's. Set the eight sliders to a saw shape (100, 50, 33, 25 … %) and turn SERIES up: you get a full sawtooth.

- **When to use it:** when you want a real saw to put through the low pass gate: bass lines, acid, anything the filter has to sweep through. The filter has more to open onto.
- **How much:** 0 % is off and changes nothing. 100 % is the full series. Between is a quieter extension.
- **TILT** carries on into the series. Darker tilt also darkens the extra harmonics.
- **Safe at any pitch:** the series stops short of the highest frequencies, so no harsh false notes appear, and a glide stays smooth.
- **It is a little funky:** this is built from sines, as on the West Coast originals, not from a conventional saw oscillator. A saw made this way can sound slightly different from a plain one. That was a choice (ADR 0022).
- **Cost:** in the offline timing, a 60-second held note of MOTM ACID, which has SERIES on, takes 0.24 s of computing. ACID 292 with the wavefolder took 0.31 s.

### 6.2 The scan: CENTER, WIDTH, TILT, S.MIX

The scan window is a soft bump that sits over the harmonics.

- **CENTER** says where the bump sits: from H 1.0 to H 8.0.
- **WIDTH** says how wide it is. At 0 % only the harmonic under CENTER sounds (two, if CENTER lies between them). At 100 % every harmonic passes.
- **TILT** leans the whole spectrum. Below 0 the low harmonics win. Above 0 the high harmonics win. At the ends the step is 6 dB per harmonic. TILT acts on the sliders too, so it works at every S.MIX, 0 % included – that is why it is PLAY's first knob.
- **S.MIX** says how much the window counts:

| S.MIX | You hear |
|---|---|
| 0 % | The sliders only. CENTER and WIDTH do nothing. |
| 50 % | The sliders, shaped by the window. |
| 100 % | The window only. The sliders do nothing. |

**Sweep the series:** set S.MIX to 100 %, WIDTH to 10–15 %, and patch ENV → SCAN or RANDOM → SCAN. The tone walks up the overtone series.

### 6.3 The wavefolder (FOLD, SYM)

- The folder bends the wave back on itself when it gets too big. Each fold adds bright harmonics.
- **FOLD** sets the drive. The brightness rises in steps, not smoothly. This is how a folder sounds.
- **SYM** moves the folding off centre. It adds even harmonics: a reedier, nasal sound. At FOLD 0 % SYM does nothing.
- Folding makes the tone a little louder.
- Patch **ENV → FOLD** for a brassy "opening" note. Patch **PRESS → FOLD** to open it with your finger.

### 6.4 WOOD: rich woody harmonics

The wood body is four resonances at 1 : 1.58 : 2.76 : 5.40 times a base pitch. These are a plate mode and the partials of a wooden bar. A little soft saturation follows.

- **WOOD** blends the body in. At 0 % it is off.
- **W.TONE** sets the body's size: 0 % = 90 Hz (a big, dark log), 100 % = 700 Hz (a small, bright block).

| Recipe | H1–H8 | FOLD | WOOD | W.TONE | Also |
|---|---|---|---|---|---|
| Log drum | 100, 35, 60, 10, 15, 0, 5, 0 | 15 % | 85 % | 5 % | ENV → FOLD +55 |
| Woodblock | 100, 0, 50, 0, 25, 0, 10, 0 | 10 % | 100 % | 90 % | DECAY 46 %, RESO 60 % |
| Marimba bar | 100, 0, 6, 50, 0, 12, 0, 15 | 6 % | 80 % | 60 % | ENV → SCAN +55 |

WOOD sounds best on short, struck notes. On a long held note it acts like a fixed formant.

### 6.5 The mod oscillator

| M.RANGE | M.RATE | Use |
|---|---|---|
| LOW | 0.05–50 Hz | An LFO: vibrato (MOD → PITCH), tremolo (AM), auto-pan (MOD → PAN). |
| HIGH | ratio 1:0.25 to 1:16 | Audio-rate FM and AM. The rate follows the note. |

In HIGH, the ratio snaps to 0.25, 0.5, 0.75, 1, 1.5, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12 and 16 when you are close to them. Between them, the ratio is free and the result is inharmonic.

| Ratio | Sound with FM |
|---|---|
| 1:1, 1:2 | Harmonic: brighter, brassier. |
| 1:1.59 | A drum head. |
| 1:2.76 | A wooden or metal bar. |
| 1:5.4 | A tine, like a kalimba. |

- **FM** is squared: the index is 8 × FM². Small values are subtle. ENV → FM needs about +50 or more to be heard.
- **AM** goes from tremolo to ring modulation.
- **M.SHAPE** morphs sine → triangle → saw → square.

### 6.6 The low pass gate and its slow vactrol

The low pass gate (LPG) is a filter and a level control in one. A light cell (a vactrol) drives it. The cell lights fast and fades slowly.

**The strike.** Every note strikes the vactrol. It lights for a moment and then fades. That fade is the pluck. The strike's size is:

strike = 1 − VEL × (1 − velocity)

- At VEL 0 % every note strikes fully.
- At VEL 100 % a soft note strikes softly.
- A strike above full is not louder. It stays lit longer, like a natural accent.

**The three modes**

| MODE | What closes | Sound |
|---|---|---|
| LOWPASS | The tone only. | The note stays loud and gets darker. Rings about 1.4 × longer than COMBO. |
| COMBO | Tone and level. | The classic West Coast pluck. Brightness goes first, loudness follows. |
| GATE | The level only. | A clean, plucked level. Little change of tone. |

**The other controls**

| Control | What it does |
|---|---|
| GATE | How far the gate stands open with no strike. 0 % = closed between notes (a pure pluck). Higher = a drone that the strike accents. |
| DECAY | How long the cell takes to fade. |
| RESO | Resonance. From −6 dB (0 %) to a +22.6 dB peak (100 %). It never whistles on its own. Best in LOWPASS and COMBO. |
| VEL | How much velocity matters (see above). |

**Measured ring times (T60, COMBO, a 220 Hz note, full strike)**

| DECAY | 0 % | 25 % | 50 % | 75 % | 100 % |
|---|---|---|---|---|---|
| COMBO | 39 ms | 98 ms | 275 ms | 770 ms | 2.16 s |
| LOWPASS | 52 ms | – | 393 ms | – | 3.15 s |
| GATE | 48 ms | – | 325 ms | – | 2.45 s |

High notes die sooner, as on the analogue original. At DECAY 50 % in COMBO: 55 Hz rings 373 ms, 440 Hz 221 ms, 1760 Hz 137 ms.

**Why it sounds like a vactrol**

- The fade is not a plain exponential. Half the light is gone after a time T. But 10 % is still there after 9 T. So you hear a fast drop and a long, soft tail.
- The cell has a memory. A long or hard strike fills it. A full memory makes the release up to 2.5 × slower.
- Brightness falls before loudness. At DECAY 80 %, the brightness halves in 70 ms, while the level is −6 dB only after 84 ms.

**The bongo pluck**

1. MODE COMBO, GATE 0 %.
2. DECAY 55–65 %, RESO 40 %, VEL 100 %.
3. M.RATE 1:1.59, FM 20 %, and the route ENV → FM +90 for the "skin" on the attack.
4. E.DECAY short (about 50–70 ms), so the envelope does not hide the vactrol.
5. WOOD 70–75 %, W.TONE 45–60 %.

The factory sounds BONGO LO and BONGO HI are built this way.

### 6.7 The Easel-style sources

**The envelope (GATE · ENVELOPE)**

The envelope has three stages: ATTACK (1 ms – 2 s), SUSTAIN (a time, 0 – 4 s, at full level) and E.DECAY (5 ms – 10 s).

| E.MODE | Behaviour |
|---|---|
| TRANSIENT | Plays attack, sustain time and decay, whatever the key does. |
| SUSTAINED | Holds at full while the key is down, then decays. A short trig still completes the attack. |
| CYCLE | Self-cycling: starts again when it ends. Runs only while the note is held. |

**E.TRIG** says what fires the envelope: KEY (each note), PULSER (each pulse), or BOTH.

**The pulser** gives short pulses. P.MODE OFF stops it. FREE runs at 0.1–40 Hz. SYNC runs at a division of the tempo. In SYNC it starts over when you press PLAY. It fires the envelope only while a note is held.

**The random source** takes a new value at R.RATE. It also takes a new value on every note and every envelope firing. SMOOTH sets how much of each period it glides: 0 % = steps, 100 % = a smooth wander.

**The sequential voltage source (SVS)** steps through 3, 4 or 5 stage values.

- With S.CLOCK KEY it moves on with each note or trig. With S.CLOCK PULSER it moves on with each pulse.
- Before the first note it sits on stage 1. The first note plays stage 1, the next stage 2, and so on.
- A slide (legato) note does not step it.
- Patch SVS → PITCH for a short melody, or SVS → SCAN for a timbre sequence.

**Pressure (PRESS)** comes from aftertouch, the mod wheel (CC1) or an expression pedal. All factory sounds have a PRESS route.

**KEY** gives the note as a voltage: higher notes give more, lower notes give less, with C4 (note 60) at 0. Use KEY → FOLD to make high notes brighter, or KEY → SCAN to follow the keyboard with the window.

**PRESET** is one of four voltages chosen on KEYS (chapter 8). Use it to switch a sound between four states with one press.

### 6.8 Why the envelope reaches the gate only through the matrix

- On THE RED PANEL, a note strikes the vactrol by itself. That alone makes a pluck.
- The envelope does **not** open the gate on its own. You patch it: **ENV → LPG**.
- This keeps the two West Coast ideas apart: the pluck (the strike) and the shaped note (the envelope).
- Every factory sound has ENV → LPG patched. Unplug it to hear the bare vactrol.
- The slow sounds (DRONE, FOLD LEAD, BRASS 259) use ENV → LPG at +70 to +100.
- Velocity scales the ENV → LPG route the same way it scales the strike.
- With ENV → LPG plugged and an ATTACK above 5 ms, the strike is made smaller. A slow attack then swells instead of starting with a click.

### 6.9 Noise (after the Buchla 266 Source of Uncertainty)

> **In short**
> - Each track has its own noise source, mixed in beside the oscillator just before the low pass gate.
> - **NOISE** is the level. **N.COLOR** picks LOW (more bass), FLAT (even hiss) or HIGH (more top).
> - **F>NOISE** lets the function generator open the noise on each strike: a snare's snap, a hat's hiss.
> - Where: **SOUND**, the last tab, **NOISE**.

**What it is.** The Buchla 266 Source of Uncertainty has three noise outputs: flat, one with more low end (−3 dB per octave) and one with more top end (+3 dB per octave). Each voice here has the same three as a colour switch. The noise is made by a small repeatable generator. Every track has its own, with its own start value, so two tracks never play the same noise, and a render sounds the same each time. It does not share anything with the RANDOM source, so adding noise does not change any existing random pattern.

**Where the controls are.** Press **K1** (SOUND). Tap the last tab, **NOISE**. Encoder 1 is **NOISE**, encoder 2 is **N.COLOR**, encoder 3 is **F>NOISE** (5.2). The tab needs no pads and no keys.

| Control | Range | What it sounds like |
|---|---|---|
| NOISE | OFF to 0 dB, shown in dB (square law: 50 % = −12 dB) | OFF: nothing, and no cost. Up: a hiss under the tone, then over it. At the top the noise is as loud as 0.25 of full scale before the gate. |
| N.COLOR LOW | −3 dB per octave | A rumble, wind, a breath. A soft "shh" that is dark. |
| N.COLOR FLAT | level (white) | A plain hiss. The snare's snap. |
| N.COLOR HIGH | +3 dB per octave | A bright sizzle. A hat or a cymbal's air. |
| F>NOISE | 0–100 % | 0 %: the noise sits at NOISE. Up: the noise is shaped by the function generator, so it bursts on the strike and dies away. |

The three colours have the same loudness (measured: the same RMS to ±0.001), so changing the colour does not make the track louder or quieter. The slopes were measured in third-octave bands from 50 Hz to 15 kHz and stay within 0.5 dB of −3, 0 and +3 dB per octave.

**How it joins the sound.** The noise is added after the oscillator and the wood body, at the input of the low pass gate. So the gate treats it like the tone: the strike opens it, the vactrol's tail shapes it, and in COMBO or LOWPASS mode the filter darkens it as the gate closes. The wood body does not ring on the noise (this was tried on the snare and it made a boxy shell). With **F>NOISE** the noise level is NOISE × (1 − F>NOISE × (1 − FG)), where FG is the function generator's level from 0 to 1. At 100 % the noise is only as loud as the function generator.

**Per-step locks.** NOISE, N.COLOR and F>NOISE are ordinary parameters. Lock them on a step (7.2) for a noisy accent. NOISE and F>NOISE can be automated from a DAW; N.COLOR cannot.

**What was left out.** The 266 also has random voltages: a smoothed one with a rate and a spread, quantised ones with 2ⁿ states, and a stored one that samples on a pulse. The existing RANDOM source already gives the stored voltage (R.RATE, stepped) and a smoothed one (SMOOTH). What it does not have is a spread control, a quantiser or a second correlated output. They are listed in `docs/FUTURE-MODULES.md`.

### 6.10 Function generator (after the Buchla 281e)

> **In short**
> - A second envelope for each track, faster and more flexible than ENV. It is one channel of a 281e-style function generator.
> - **F.ATK** and **F.DEC** run from 1 ms to 10 s. **F.MODE** is TRANSIENT, SUSTAINED or CYCLE.
> - Three depths of their own: **F>PITCH** (±48 st), **F>GATE**, **F>NOISE**. They can be locked on a step.
> - Where: **GATE**, the last tab, **FUNCTION**, next to ENVELOPE.

**What it is.** The Buchla 281e Quad Function Generator makes a rise and a fall from a trigger. It can also repeat itself and so act as an LFO. Each voice has one channel. It is independent of the Easel-style ENV: a voice has two envelopes now. ENV still goes through the matrix. The function generator goes straight to three places, each with its own depth.

**Where the controls are.** Press **K2** (GATE). Tap the third tab, **FUNCTION**. **F1 TIMES** shows F.ATK, F.DEC, F.MODE. **F2 DEPTHS** shows F>PITCH, F>GATE, F>NOISE and F.DEC (5.3). Without pads and keys: touch the tab and press F1 or F2.

| Control | Range | What it sounds like |
|---|---|---|
| F.ATK | 1 ms – 10 s | 1 ms is a hit. Long makes a swell. The rise is a straight line from wherever the level is now, so a retrigger never clicks. |
| F.DEC | 1 ms – 10 s | The time the effect takes to die. It falls fast and then slowly, like a capacitor discharging, and reaches zero exactly at this time. |
| F.MODE TRANSIENT | – | Rise, then fall, whatever the key does. |
| F.MODE SUSTAINED | – | Rises and holds at the top while the key is down. It falls when you let go. |
| F.MODE CYCLE | – | Rises and falls again and again while the key is down: an LFO or a clock. At F.ATK 50 ms and F.DEC 50 ms it runs 10 times a second. It stops when the key is released. |
| F>PITCH | −48 to +48 st, centre 0 | Positive: each note starts high and falls to its pitch (a kick's "boom", a tom, a laser). Negative: it rises into the pitch. Fine near the centre, wide at the ends. |
| F>GATE | −100 to +100, centre 0 | Opens the low pass gate more (+) or less (−) while the function generator is up. The same as a matrix route to LPG, without using a route. |
| F>NOISE | 0–100 % | Shapes the noise by the function generator (6.9). |

**What fires it.** The function generator starts on the same triggers as ENV: the setting E.TRIG (KEY, PULSER or BOTH). So the two stay in step. ENV's own CYCLE does not fire it.

**Measured.** The 1 ms and 10 s ends are within 10 % of the setting. The rise is straight (half the level at half the time). The fall passes half its level at 12–20 % of its time. With F>PITCH +27.5 st the pitch runs from 223.9 Hz down to 46.25 Hz, and each short step of the sweep (0.67 ms or less) is within 0.002 st of the curve.

**Why its own depths, and not a matrix row?** The matrix stays 8 × 8. A ninth source would have added a ninth row of eight routes to the matrix, to its pad window and to the saved format. The three depths cost three parameters. They also give something the matrix cannot give: a matrix route amount cannot be locked on a step (13.2), but F>PITCH, F>GATE and F>NOISE are ordinary parameters. A kick can have a deeper sweep on one step, a snare a longer burst on the last step of a bar. The lamp on the NOW panel and `ST.fg` show the level.

**What was left out.** The 281e's **quadrature mode**, where two channels pair so that one starts when the other ends, is not built: each voice has one channel. The 266's random voltages are covered by RANDOM (6.9). Both are in `docs/FUTURE-MODULES.md`.

**Three recipes** (starting points; nobody has listened to them yet)

**A kick with F>PITCH.**
1. Load **606 KICK** (sound 24) on a track (turn **B**). Play it with **F4 STRIKE** at the note F#1 (note 30).
2. Or build it: SOUND · HARMONICS H1 100 %, H2–H8 0 %. GATE · LOW PASS GATE MODE GATE, RESO 0 %, VEL 100 %. On the ROUTER plug ENV → LPG +50 and ENV → FM +25 (the click).
3. GATE · FUNCTION · **F2 DEPTHS**: F>PITCH about +30 st, F.DEC about 200 ms (the factory kick: +30.4 st and 196 ms). **Result:** the note starts near 228 Hz and falls to 48 Hz.
4. Less F>PITCH is a softer "dmm"; a shorter F.DEC is a tighter one.

**A snare with a noise burst.**
1. Load **606 SNARE** (sound 25). Or: SOUND · HARMONICS H1 about 55 %, H3 about 20 %, all others 0 %; GATE MODE COMBO.
2. SOUND · **NOISE**: NOISE up to about −1 dB, N.COLOR FLAT.
3. GATE · FUNCTION · **F2 DEPTHS**: F>NOISE about 53 %. **F1 TIMES**: F.ATK 1 ms, F.DEC about 150 ms.
4. **Result:** the tone and a snap of hiss start together, and the hiss dies in about 150 ms. Raise F>NOISE for more snap and less steady hiss.

**A slow CYCLE as an LFO on the gate.**
1. Load any sustained sound, such as DRONE or FOLD LEAD. On KEYS press **F2 HOLD** and play a key, so the gate stays up.
2. GATE · FUNCTION · **F1 TIMES**: F.MODE CYCLE, F.ATK about 250 ms, F.DEC about 250 ms (about 2 cycles a second).
3. **F2 DEPTHS**: F>GATE about +60. **Result:** the gate breathes in and out in time. Add F>PITCH +1 st for a gentle vibrato.
4. Slower times give a swell; faster, a tremolo. Press **F2 HOLD** again to stop.

## 7. The sequencer for Digitakt users

> **In short**
> - It works like a Digitakt: trigs, lock trigs, parameter locks, conditions, FILL, patterns with their own kit.
> - 8 tracks, 64 steps, 64 patterns in banks A–D, a song of up to 64 rows.
> - Without pads, use **F1 LOCK** to latch a step and lock it with encoders 1–4.
> - Destructive keys ask `SURE?` and offer `UNDO`.

### 7.1 Mapping table

| Digitakt concept | THE RED PANEL |
|---|---|
| Trig (note trig) | A step that plays. **DATA** push on the cursor step, a tap, or a pad on SEQ · GRID. Blue on the grid. |
| Lock trig (trigless lock) | **F4 TYPE** on SEQ · STEP: note trig > lock trig > off. A hollow yellow frame on the grid. Also made by locking an empty step. |
| Parameter lock, with pads | Hold the step's pad, turn encoders 1–4. |
| Parameter lock, without pads | **F1 LOCK** latches the cursor step. Turn encoders 1–4 (see 7.2). |
| Lock any parameter | With a step latched, open SOUND, GATE, MATRIX · SOURCES / SVS or FX · MIXER. Their values lock the step. |
| Clear locks | **F3 NO LOCK** on STEP, or **F5 NO LOCK** on GRID with a step latched. SURE? / UNDO. |
| Note, velocity, length | STEP row 1: NOTE, VEL, LEN. **B** sets the note on GRID. |
| Micro timing | STEP row 1: MICRO, −23 to +23 /24 of a step. |
| PROJECT menu: save, save as, load, new | The PROJECT section: the chip above the four values, SHIFT + REC or MENU, on every page. 7 slots. See chapter 14. |
| Trig conditions | STEP row 2: COND (see 7.3). |
| Retrig | STEP row 2: RETRIG. |
| Slide | STEP row 2: SLIDE. |
| Accent | STEP row 2: ACCENT (velocity + 25 %). |
| Pattern length / scale | SEQ · PATTERN: LENGTH, SCALE. |
| Per-track length / scale | SEQ · PATTERN **F6 TRK LEN**, then `Tn LEN`, `Tn SCL`; SHIFT = M.LEN, M.SCALE. |
| Swing | SEQ · PATTERN: SWING 50–80 %. |
| FILL | **F6** on PLAY or **F2** on GRID while held. SHIFT + the key latches it (`FILL ON`). |
| Mute / solo | **F5 MUTE**; pads 9–16; SEQ · PATTERN **F3 MUTES** (SHIFT solo); FX · MIXER M / S and **F6 SOLO**. |
| Copy / paste / clear | GRID **F3 / F4 / F5**: the track. SHIFT: the pattern. Step latched: the step. |
| Pattern select | **DATA** on every page; a cell or pad on SEQ · PATTERN. |
| Change at end / at once | SEQ · PATTERN **F2**: AT END or AT ONCE. |
| Banks | SEQ · PATTERN **F1 BANK**: A–D, 16 patterns each. |
| Kit per pattern | Yes. Each pattern keeps its own 8 sounds and routes. |
| Live recording | **REC**, then **PLAY**. Play keys, MIDI or the DAW. |
| Metronome | SEQ · PATTERN **F4 CLICK**. |
| Tempo per pattern | SEQ · PATTERN **F5 BPM/PAT**. |
| Song mode / chain | SEQ · SONG (see 7.6). |

### 7.2 Parameter locks without pads (the LOCK latch)

This is the VIBE Box way. It also works on the VIBE FM and in the plugin.

1. Press **K6** (SEQ). The GRID tab opens.
2. Turn **A** to the step you want. The cream bar under the step moves. The status line says, for example, `STEP 05`.
3. Press **F1 LOCK**. The key lights. The step gets a thick yellow frame with corner blocks. The header shows `LOCK S5`.
4. Turn **encoders 1–4**. Each writes a lock on that step (FOLD, CENTER, FM, DECAY on GRID). The value cell gets a yellow frame and an `L`. An empty step becomes a lock trig (a hollow yellow frame).
5. To lock any other parameter, open its page: **K1** SOUND, **K2** GATE, **K3** MATRIX · SOURCES or SVS, **K5** FX · MIXER. The header still says `LOCK S5`. The four values lock the step.
6. Turn **A** to move the latch to the next step. The **DATA** push still switches the latched step on and off. Switching it off removes its locks too.
7. Let go with **F1** again, with **RETURN** (the first press only lets go), or with **F6 RELEASE** on GRID. The locks stay.

Where the values do not lock (SEQ · STEP / PATTERN / SONG, MATRIX · ROUTER, FX · SPRING / LEVELER, KEYS), the header shows an outlined `S5 HELD`.

![SOUND HARMONICS with step 5 latched: the header shows LOCK S5 and the H2 value 39 % has a yellow frame and an L.](img/manual/sound-locked-step.png)

**Limits.** A track has 8 lock lanes: 8 different parameters can be locked across its steps. When all 8 are used, a new parameter cannot be locked. The yellow `LOCKS FULL` chip shows this.

### 7.3 Trig conditions

Set COND on SEQ · STEP, row 2. A step with a condition shows a dot on the grid.

| COND | The step plays … |
|---|---|
| `-` | always. |
| FILL | only while FILL is on. |
| !FILL | only while FILL is off. |
| PRE | if the last condition on this track was true. |
| !PRE | if the last condition on this track was false. |
| NEI | if the last condition on the track above (the neighbour) was true. Always false on track 1. |
| !NEI | if the last condition on the track above was false. |
| 1ST | only on the first pass of the pattern. |
| !1ST | on every pass except the first. |
| 1% … 99% | with this probability. Steps: 1 2 4 6 9 13 19 25 33 41 50 59 67 75 81 87 91 94 96 98 99 %. |
| A:B | on pass A of every B passes, for B = 2 to 8. 1:2 = every odd pass; 2:2 = every even pass; 1:4 = the first of every four. |

- PRE and NEI look at the last step that had a condition. Steps without a condition, and PRE or NEI steps themselves, do not count.
- Conditions are checked even on a muted track. So PRE and NEI stay correct when you mute.
- The pass count starts again on PLAY from the top, and at each pattern or song row change.

### 7.4 Step settings

| Setting | Range | Notes |
|---|---|---|
| NOTE | MIDI note 0–127 | C4 = 60. The grid status shows note names (D3, A3 …). |
| VEL | 1–127 | SHIFT: steps of 10. |
| LEN | ¼ step up to 63.5 steps, or INF | In quarter steps. SHIFT: whole steps. INF holds until the next trig. |
| MICRO | −23 to +23 /24 | Early or late, in 24ths of a step. |
| RETRIG | OFF, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64, 1/64T | Repeats the strike for the note's length. All repeats have the same velocity. |
| SLIDE | OFF / ON | Glides from the last note without a new strike. With PORTA OFF the glide takes 60 ms. A slide onto a silent voice strikes. |
| ACCENT | OFF / ON | Velocity + 25 %. |

### 7.5 Patterns, banks, tempo

- 64 patterns: banks A, B, C, D with 16 each. A01 is the MOTM loop for sweeping by hand. C01–C16 and D01–D03 are the song MOTM FULL, the demo (their names are MF 01 to MF 19). The factory project uses 20 patterns. The rest, A02 to A16 and bank B included, are empty.
- An unused pattern takes the kit of the pattern you came from when you first select it.
- **AT END** (default): a new pattern waits for the end of the playing one. The header shows it framed with an arrow.
- **AT ONCE**: it changes at once and keeps the position, so you stay in time.
- While stopped, a new pattern is selected at once.
- Tempo order: a playing host's tempo wins; then the pattern's own tempo (if BPM/PAT is on, as in the factory project); then the project tempo.
- Swing delays every second step by (SWING − 50) % of two steps.
- **STOP** pauses. **SHIFT + PLAY** continues. A second **STOP** rewinds.

**Polymeter.** Press **F6 TRK LEN** on SEQ · PATTERN. Each track now has its own length (`Tn LEN`) and scale (`Tn SCL`). SHIFT shows the master length and scale (M.LEN, M.SCALE). The master length decides when the pattern ends and when a cued pattern takes over.

### 7.6 Song mode

The keys are listed in 5.7 · SONG. How it behaves:

- A song has up to 64 rows. Each row has a pattern, REPEATS (1–64) and mutes for tracks 1–8.
- With **F1 SONG** lit, **PLAY** starts at the cursor row (row 1 after a rewind). **F1 SONG** is lit in a fresh project, so **PLAY** plays the demo song (10.3).
- Rows change at the end of the master length, after their repeats. END or the last row stops the song, or starts it over when LOOP is lit.
- **GO** while playing jumps at the end of the pattern. GO switches song mode on.
- When the song stops by itself at its END, it is rewound to row 1.
- A host transport (the DAW's PLAY) starts the song from row 1 and stops at the first END. It cannot reach rows after the first END. Use **GO** and **PLAY** on the device for those.
- Each row starts all eight tracks again from their first step.
- Choosing a pattern by hand while the song plays leaves the song until the next **PLAY**.

### 7.7 Live recording

1. Press **REC**. The red disc shows in the header.
2. Press **PLAY**.
3. Play keys, pads, MIDI or DAW notes. They are recorded into the selected track.

- Each note goes to the nearest step, with its micro timing. It is not quantised.
- A new trig is one step long. A note recorded on an existing trig keeps that trig's length and condition.
- Press **REC** again to stop recording.

### 7.8 Host and DAW sync

- While the DAW plays, its tempo and position lead. THE RED PANEL follows them, also inside a song.
- DAW stop = **STOP**. **PLAY** while the DAW plays joins it at its position.
- DAW loops are followed sample-exactly. The step on the loop start plays on time.

### 7.9 What differs from a Digitakt

| Topic | THE RED PANEL |
|---|---|
| Voices | One monophonic synth voice per track. No samples. |
| Steps | 64 per track, shown as 4 rows of 16. |
| Lock lanes | 8 different parameters per track. |
| Retrig | No velocity ramp (fade) on retrigs. |
| Conditions | PRE and NEI look at the last condition on the track. NEI means the track above. |
| Recording | Recorded trigs are one step long. There is no note-length recording. |
| Arp and pulser | Follow the tempo, but are not locked to the step position. |
| Copy / paste | One clipboard each for step, track and pattern. Copying a track copies its sound too. |
| UNDO | One level, only for the keys marked SURE?. |
| Song | Rows with repeats, mutes, END and LOOP. No per-row tempo. |
| Sound select | **B** browses the factory sounds; `UNDO SOUND` brings back the sound you had. There is no sound library of your own. |

## 8. The Easel keyboard mode (KEYS)

> **In short**
> - KEYS sets how your keys play the selected track: arpeggio, hold, legato, octave, transpose, glide.
> - Four preset voltages give the matrix a PRESET source you change by hand.
> - The screen has 25 touch plates.
> - **F6 MIDI** on KEYBOARD chooses OMNI or MULTI.

### 8.1 Arpeggiator (ARP tab)

- **F1 ARP** switches it on (lit). Held keys then play one after the other.
- MODE: UP, DOWN, UP-DOWN, RANDOM, PLAYED (the order you pressed them).
- RATE: 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64.
- OCTAVES: 1–4.
- GATE: 5–100 % of the step (steps of 5 %; SHIFT: 1 %).
- Defaults: UP, 1/16, 1 octave, 50 %.
- UP-DOWN does not repeat the top and bottom notes. RANDOM never plays the same note twice in a row.
- The arp starts the moment you press the first key. It follows the tempo but not the step grid.
- When you let go of all keys, the last arp note finishes its gate.

### 8.2 Hold and legato

- **F2 HOLD**: keys stay down after you let go. The first key after all keys were up starts a new chord. HOLD off drops the held notes.
- A sustain pedal (CC64) or a pedal switch holds notes too. It works apart from HOLD.
- **F3 LEGATO**: overlapping notes glide without a new strike. Off by default.

> With LEGATO on and a plucked sound (GATE 0 %), overlapping notes make no new strike. They can be silent. Turn LEGATO on for sustained sounds.

### 8.3 Octave, transpose, portamento (KEYBOARD tab)

| Value | Range | Note |
|---|---|---|
| OCTAVE | −4 to +4 | The same as **OCT − / +**. The `OCT ±n` chip shows it on every page. |
| TRANSP | −12 to +12 st | Moves the device keys and touch plates. |
| PORTA | OFF to 2 s | The selected track's glide time (the PORTA parameter). |
| PRESET | 1–4 | Which preset voltage is active. |

OCTAVE and TRANSP move the VIBE's own keys, the pads and the touch plates. They do not move MIDI or DAW notes.

### 8.4 The four preset voltages (PRESETS tab)

- PRESET 1–4 are four voltages, shown 0–10 V. The factory values are 0.0, 3.3, 6.7 and 10.0 V.
- Choose the active one with **F6 PRESET** (next), pads 1–4, a tap on a preset plate, or encoder 4 on KEYBOARD.
- The matrix source PRESET gives the active voltage (0–10 V = 0 to +1).
- Example: PRESET → SCAN +50 on FOLD LEAD. Each preset moves the window to a new place.
- The preset voltages are saved with each sound.

### 8.5 Pressure

- Pressure comes from MIDI aftertouch (channel or poly), the mod wheel (CC1) or an expression pedal.
- Poly aftertouch is folded into one pressure value per track.
- Patch **PRESS → FOLD**, **PRESS → FM** or **PRESS → PITCH** to play the sound with your fingers.

### 8.6 The touch plates

- KEYS shows 25 plates. A tap plays note 48 + the plate number (plus OCTAVE and TRANSP) on the selected track.
- A tapped note lasts at least 300 ms, so a quick tap is heard.
- The ARP, HOLD and LEGATO chips and the preset plates answer a tap too.
- On the VIBE Box the plates are a way to play without a MIDI keyboard.

### 8.7 MIDI mode

On KEYS · KEYBOARD, **F6 MIDI** toggles OMNI (not lit, toast `MIDI OMNI: ALL CH`) and MULTI (lit, toast `MIDI MULTI: CH 1-8`). Chapter 2 explains the channels.

## 9. Effects

> **In short**
> - Each track sends into one spring reverb (SEND).
> - The whole mix then passes a levelling amplifier.
> - Start with the defaults: SPRING 50 %, DECAY 2.0 s; PEAK RD 44, COMPRESS.
> - The VU needle shows gain reduction in dB. Around 2–3 dB is gentle.

### 9.1 The spring reverb (FX · SPRING)

A tank with three springs. Each echo chirps more than the last, as in a real spring.

| Control | What it does | Start here |
|---|---|---|
| SPRING | The return level. Square law: 50 % = a quarter of full level. 0 % adds nothing at all. | 50 % |
| DECAY | The reverb time, 0.5–6 s. Measured within ±2 % at mid TONE. | 2.0 s |
| TONE | −50 = dark, highs die fast. +50 = bright, with a quiet high "sizzle". | 0 |
| DRIP | Drive into the tank. More = the wet splash of a struck spring. | 40 % |

- The amount per track is SEND (SOUND · PITCH/MIX, or FX · MIXER).
- A longer DECAY makes the reverb louder, but only by half as many dB as it would by itself.

| Starting point | SPRING | DECAY | TONE | DRIP | SEND |
|---|---|---|---|---|---|
| A little room on drums | 35 % | 1.2 s | −10 | 30 % | 15–25 % |
| Surf splash on a pluck | 60 % | 2.5 s | +10 | 80 % | 50 % |
| Long dub tail | 60 % | 5 s | −25 | 50 % | 40 % on one track |

### 9.2 The levelling amplifier (FX · LEVELER)

An optical levelling amplifier on the whole mix, in the tradition of the LA-2A. Left and right are linked.

| Control | What it does | Start here |
|---|---|---|
| PEAK RD | How much it levels. 0 = none. 44 puts the threshold at about −11 dBFS. | 44 |
| GAIN | Make-up gain, 0 to +24 dB, after the levelling. | 0 dB |
| MODE | COMPRESS (3:1, soft) or LIMIT (12:1). | COMPRESS |
| ON | In or out (a 15 ms crossfade, no click). | ON |

**F1 ON** and **F2 LIMIT** are the same switches as keys.

**How it moves.** It acts in about 9–11 ms. It lets go in two parts: 50 % in 80 ms, 90 % in 3.7 s (after 1 s at 15 dB). The longer and harder it worked, the slower it lets go. After a short burst (100 ms) it recovers 90 % in 0.22 s; after 3 s, in 4.5 s.

**The valve.** A soft valve curve follows the levelling. It adds a little warmth at high levels (1.9 % distortion just under full scale).

### 9.3 Reading the VU meter

- The cream VU face shows **gain reduction** in dB: 0, 1, 3, 5, 7, 10, 20.
- The needle at 0 = no levelling. The needle at 3 = the mix is 3 dB quieter at its peaks.
- The `IN CIRCUIT` panel shows the same number in dB, and a green LED when the leveller is in.
- The L and R meters show the output level.
- The needle moves like a VU meter (300 ms). It never flashes, in FULL or CALM.

| Needle | Meaning | What to do |
|---|---|---|
| 0–1 dB | Barely touching. | Raise PEAK RD for more glue. |
| 2–4 dB | Gentle levelling. Good for most mixes. | Keep it. |
| 6–10 dB | Strong pumping. | Use it on purpose (recipe 11.8), or lower PEAK RD. |
| above 10 dB | Squashed. | Lower PEAK RD or the track levels. |

### 9.4 The mixer and the output

The FX · MIXER tab is described in 5.6. MASTER is a square law: 88 % = −2.2 dB, the default. After MASTER, a soft clip catches anything above 90 % of full scale.

## 10. Factory sounds, the demo and the song

> **In short**
> - 30 factory sounds: 29 and, last, INIT, the plain init sound (chapter 14). The first 8 were the default kit on tracks 1–8; an empty pattern now holds INIT on every track. Sounds 20–23 are the acid sounds (section 10.4). Sounds 24–29 are a 606-style drum kit made from the additive oscillator, the noise source and the function generator (10.6).
> - **B** browses all 29 on the selected track: each detent loads one, and `UNDO SOUND` brings back the sound you had (3, "B browses").
> - The demo is the factory song MOTM FULL: 19 rows, the whole segment of a reference recording, 3 minutes 5 seconds (10.5). It is the only demo.
> - Song mode is on in a fresh project. So **PLAY** plays MOTM FULL from row 1, and it stops by itself at the end (10.3).
> - Pattern A01 "MOTM" is one bar of the song's acid bass, to sweep by hand (10.4). Every other pattern of banks A and B is empty.
> - The song and its patterns are in a fresh project only. **F5 BPM/PAT** is on, so every pattern plays at its own tempo.
> - The sounds and the song were voiced by measurement. The owner has not yet listened to them and accepted them.

**Numbering.** This manual counts the factory sounds from 1. The screen shows names only. The notes in the source tree count from 0, so their "sound 22" is sound 23 here.

### 10.1 The sounds

Every sound patches ENV → LPG. "Register" is where the sound was levelled and works best. Amounts are as the ROUTER shows them.

| # | Name | Character | Register | Routes patched |
|---|---|---|---|---|
| 1 | BONGO LO | Low skin slap: FM at the drum-head ratio 1:1.59, then a soft vactrol tail. | A2–A3 | ENV→LPG +50, ENV→FM +90, ENV→FOLD +45, ENV→PITCH +4, PRESS→FOLD +40 |
| 2 | BONGO HI | Higher, tighter bongo (ratio 1:2.14), a touch of random colour. | A3–E4 | ENV→LPG +50, ENV→FM +85, ENV→FOLD +45, ENV→PITCH +5, RANDOM→SCAN +15, PRESS→FOLD +40 |
| 3 | WOODBLOCK | Hollow odd harmonics, a small bright body, a resonant gate. | D5–A5 | ENV→LPG +50, ENV→FM +60, ENV→PITCH +6, RANDOM→PAN +15 |
| 4 | LOG BASS | A big hollow log. The strike folds it. | C2–A2 | ENV→LPG +50, ENV→FOLD +55, ENV→FM +55, PRESS→FOLD +40, ENV→PITCH +2 |
| 5 | MARIMBA | A tuned bar. The mallet opens the scan window. | D4–E5 | ENV→LPG +50, ENV→SCAN +55, ENV→FM +35, ENV→FOLD +20, RANDOM→PAN +20, PRESS→FM +30 |
| 6 | KALIMBA | A tine: a short clang (ratio 1:5.4) over a long, pure ring. | D5–C6 | ENV→LPG +50, ENV→FM +60, RANDOM→SCAN +10, PRESS→FOLD +30 |
| 7 | FOLD LEAD | A saw-like lead into the folder. Sustained, with glide and slow vibrato. | G3–A4 | ENV→LPG +100, ENV→FOLD +35, PRESS→FOLD +50, MOD→PITCH +1, PRESET→SCAN +50 |
| 8 | DRONE | Self-cycling swells (E.MODE CYCLE): while a note is held it breathes by itself, a swell about every 2 s, down to silence between them. Letting go of the note (or STOP) ends it. A wandering random scan, slow auto-pan. LOWPASS gate. | D2–D4 | ENV→LPG +70, RANDOM→SCAN +50, MOD→WIDTH +20, MOD→PAN +40, PRESS→FOLD +50 |
| 9 | HARM SWEEP | A narrow window walks up the harmonic series and back. | C3–C5 | ENV→LPG +100, ENV→SCAN +100, MOD→WIDTH +20, PRESS→WIDTH +60, KEY→SCAN −20 |
| 10 | BELL 148 | An inharmonic bell (ratio 1:2.76), long vactrol. | C4–C6 | ENV→LPG +60, ENV→FM +40, PRESS→FM +40, RANDOM→PAN +25 |
| 11 | CLAVE | A hard little stick, an octave up. | D4–D6 | ENV→LPG +50, ENV→FM +45, ENV→PITCH +3 |
| 12 | ZAP | A pitch-drop laser with fold. | C3–C5 | ENV→LPG +50, ENV→PITCH +100, ENV→FOLD +50, PRESS→M.RATE +50 |
| 13 | BRASS 259 | A slow envelope opens the folder after the note. | C3–C5 | ENV→LPG +100, ENV→FOLD +50, PRESS→FOLD +40, MOD→PITCH +1 |
| 14 | SUB PLUCK | Nearly a sine, an octave down. The loudest by RMS. | C2–C4 | ENV→LPG +50, ENV→FOLD +30, PRESS→FOLD +50 |
| 15 | KRELL BLIP | The envelope cycles; each cycle draws a new random pitch, scan and pan. Hold the key. | C3–C5 | ENV→LPG +50, RANDOM→PITCH +40, RANDOM→PAN +60, RANDOM→SCAN +50, ENV→FOLD +25 |
| 16 | UNCERTAIN | The pulser (SYNC) fires the envelope; random moves the rest. Hold the key. | C3–C5 | ENV→LPG +50, RANDOM→SCAN +80, RANDOM→FOLD +40, RANDOM→M.RATE +30, RANDOM→PAN +50 |
| 17 | TABLA | The pitch rises as the head relaxes. Pressure bends it. | C3–C5 | ENV→LPG +50, ENV→PITCH −5, PRESS→PITCH +12, ENV→FM +45 |
| 18 | STEP HARM | The SVS steps the scan window: each note a new harmonic. | C3–C5 | ENV→LPG +50, SVS→SCAN +100, PRESET→FOLD +40, RANDOM→PAN +20 |
| 19 | POSSUM | A low, folded growl with AM. | C2–C4 | ENV→LPG +100, ENV→FOLD +30, PRESS→FOLD +40, ENV→PITCH −4, RANDOM→M.RATE +20 |
| 20 | ACID 292 | An acid bass. A saw from the eight sliders (the folder only extends it) into a resonant LOWPASS gate. Plain notes squelch, accents open wide. | F#1–C3 | ENV→LPG +50, PRESS→LPG +40, RANDOM→FOLD +3 |
| 21 | ACID COMBO | The same saw through COMBO: the gate closes tone and level, so it is plucky. | F#1–C3 | ENV→LPG +50, PRESS→LPG +40, RANDOM→FOLD +3 |
| 22 | ACID SLOW | A very slow vactrol: long vowel-like sweeps that overlap and stack. | F#1–C3 | ENV→LPG +60, PRESS→LPG +40, RANDOM→FOLD +3 |
| 23 | MOTM ACID | A full sawtooth (SERIES on) into a LOWPASS gate with the resonance of the measured reference. One knob sweeps it: the ENV→LPG amount. | F#1–C3 | ENV→LPG +32, PRESS→LPG +40 |
| 24 | 606 KICK | A sine whose pitch the function generator pulls down 30 semitones (F>PITCH). The gate is in GATE mode, so it works as an amplifier. | F#1 (note 30) | ENV→LPG +50, ENV→FM +25 |
| 25 | 606 SNARE | A tone (H1 and H3, FM'd) under a FLAT noise burst that the function generator opens on the strike (F>NOISE 53 %). | G3 (note 55) | ENV→LPG +50, PRESS→FM +30 |
| 26 | 606 HAT | The additive metal body (SERIES, folded, FM'd and AM'd) plus HIGH noise as the sizzle. Very short. | F#4 (note 66) | ENV→LPG +100, PRESS→FM +30 |
| 27 | 606 OPENHAT | Heavy FM and AM: a peak near 5.8 kHz with skirts. Longer than the hat. Its name is spelt this way because names have at most 11 letters. | F#4 (note 66) | ENV→LPG +50, PRESS→FM +30 |
| 28 | 606 CYMBAL | The series twelve semitones up, folded and FM'd at a non-integer ratio, over HIGH noise that the function generator lifts on the strike. | F#3 (note 54) | ENV→LPG +50, PRESS→FM +30 |
| 29 | 606 TOM | The kick's recipe with a smaller fall (F>PITCH +14 st over about 100 ms) and a little wood body. Not used in the factory song. | any | ENV→LPG +50, ENV→FM +18 |

Routes that are not patched still carry an amount (+40, PITCH +8). Plug one and you hear it at once. The PRESS routes of the 606 sounds do nothing in the sequencer, where pressure is 0. Played from the keys with pressure, they make the metal dirtier.

### 10.2 What a fresh project contains

A fresh project has 20 patterns in use: A01 and the 19 patterns of the song (C01 to C16, D01 to D03). The rest are empty.

| Pattern | Name | What it is | Stored tempo |
|---|---|---|---|
| A01 | MOTM | One bar of the song's acid bass, to sweep by hand (10.4). Drums only while you hold **FILL**. | 95.9 BPM |
| C01–D03 | MF 01 – MF 19 | The song MOTM FULL, the demo (10.5). | 95.9 BPM |

**The sounds of A01.** Every track has a sound, so every pad and key plays at once.

| Track | Sound |
|---|---|
| 1 | MOTM ACID (the acid bass) |
| 2 | BONGO LO, at a lower level (the kick on FILL) |
| 3 | WOODBLOCK, at a lower level (the hat on FILL) |
| 4 | LOG BASS |
| 5 | MARIMBA |
| 6 | KALIMBA |
| 7 | FOLD LEAD |
| 8 | DRONE |

**Empty patterns.** The first time you select an empty pattern, it takes the eight sounds of the pattern you came from. From A01, A02 starts with the sounds above. From a song pattern, it starts with the song's sounds (the bass and the 606-style kit; tracks 7 and 8 are at level 0 there).

The first demo groove A01 "POSSUM STRUT", its breakdown A02 "BACKBONE" and the first acid pattern A03 "ACID" were removed at the owner's request on 17 December 2026 (ADR 0025). Their sounds stay: all 29 of those factory sounds are still in the firmware (INIT came later, the 30th).

### 10.3 Song mode is on: what that means

Song mode is on in a fresh project, so the demo plays with one key. This changes some things you may expect from a pattern sequencer.

| You do | What happens |
|---|---|
| **PLAY** | MOTM FULL plays from the song cursor, row 1 in a fresh project. The pattern you selected does not matter. |
| **STOP** once | The song pauses. **SHIFT + PLAY** goes on from there. **PLAY** starts that row again. |
| **STOP** twice | The song goes back to row 1. |
| Wait for the END | The song stops by itself after row 19 and goes back to row 1. The header still shows D03. The next **PLAY** starts the song from the top. |
| Turn **DATA** while the song plays | The song stops following its rows. The chosen pattern takes over (at the pattern's end, or at once with **AT ONCE**) and loops. The next **PLAY** runs the song again. |
| Edit on GRID or record while the song plays | You edit the pattern on screen, which is the song's pattern that plays now. Your edit changes MOTM FULL. |
| Play in a DAW | The host's position places the song: bar 1 of the DAW is row 1. The song runs at the host's tempo. Past the END (about 296 quarter notes) it is silent. A DAW loop inside the song plays that part of the song. |

**To loop and edit one pattern,** turn song mode off.

1. Press **K6**. Tap the **SONG** tab.
2. Press **F1 SONG**. **Result:** F1 is not lit. The toast says `PLAY LOOPS THE PATTERN`.
3. Turn **DATA** to the pattern you want. **PLAY** now loops it.

**To turn song mode on again,** press **F1 SONG** once more (the toast says `PLAY RUNS THE SONG`), or press **F6 GO** on a row.

Song mode is saved with your project. A project you saved before this change keeps the song mode it had.

### 10.4 Acid and the MOTM patch

> **In short**
> - Four acid sounds (20–23) and one pattern: A01 "MOTM", a one-bar loop for sweeping by hand.
> - MOTM ACID is matched to a measured recording of a resonant low pass gate with a slow vactrol: the owner's reference recording.
> - One knob sweeps it: the **ENV → LPG** amount on the MATRIX page. **DECAY** on the GATE page is the second knob.
> - Each pattern plays at its own stored tempo, because **F5 BPM/PAT** is on in the factory project.
> - **MOTM FULL**, the factory song, plays the whole segment of the reference, 3 minutes 5 seconds, with the sweep written into the notes and a 606-style drum kit (section 10.5).

**The four sounds.** All four put a saw through a resonant low pass gate. All four have PRESS → LPG +40: pressure (or the mod wheel) opens the gate further.

| Sound | What to expect |
|---|---|
| ACID 292 | The classic squelch. A short vactrol tail. Accents jump out. |
| ACID COMBO | Plucky. Brightness and loudness both fall. |
| ACID SLOW | Long, overlapping vowel-like sweeps. Repeated notes open the gate further. |
| MOTM ACID | A full sawtooth: SERIES is on and the sliders are set to the measured shape. The gate is LOWPASS at RESO 70 %, DECAY 66 %, a small GATE LEVEL floor (0.024), envelope attack 4.6 ms. It is a bare gate: E.DECAY is 0, so a note has no strike. The gate opens by its own slow turn-on. |

**The pattern A01 "MOTM".** MOTM ACID on track 1 plays an 8-note pitch loop: F#1, C3, F#1, F#2, C2, F#2, F#2, D#1. The gate opens on only some steps (1010110111010110), so the other steps change the pitch without a new note. T2 (a low bongo, on the quarters) and T3 (a woodblock hat) play only while you hold **FILL**. It plays at its stored 95.9 BPM. Until 17 December 2026 it was A04; it moved to A01 unchanged.

The other three acid sounds have no pattern of their own. Load them with **B** on any track.

**Play A01**
1. Turn song mode off: **K6**, the **SONG** tab, **F1 SONG** (10.3).
2. Turn **DATA** to **A01**. **Result:** the header shows `A01`.
3. Press **PLAY**. **Result:** A01 loops at 95.9 BPM.
4. Press **RETURN** to go to PLAY and hold **F6 FILL**. **Result:** the drums join. Let go: the bass is alone again.

**Tempo.** **F5 BPM/PAT** is lit in the factory project, so each pattern plays at its stored tempo. If you turn it off, every pattern plays at the project's tempo, 108 BPM at first. A playing host's tempo wins over both (section 7.5).

**The one-knob sweep (MOTM ACID).**
1. Press **K3** to open MATRIX, then tap the **ROUTER** tab.
2. Move to the ENV row and the LPG column. (**A** = source, **B** = destination.)
3. Turn **encoder 3**. This is AMOUNT. **Result:** the bass opens and closes while the pattern plays.

| ENV → LPG amount | You hear | Where the gate opens on each struck step |
|---|---|---|
| 5 – 8 | The dark, gated range. The peaks sit near the fundamental. On the rests the gate closes 20 dB or more, and each note swells in over about 0.1 s. | near the fundamental |
| 20 | Darker than the sound's own setting. | about 640 Hz |
| 32 (the sound's own setting) | Medium. | about 2 kHz (the rests sit near 160 Hz) |
| 45 – 55 | Bright. | 5 – 9 kHz |
| 70 and up | Wide open. | up to about 15 kHz |

These are measured on the sound at its factory settings (ENV→LPG 25 gives about 1.1 kHz, 36 about 2.7 kHz, 48 about 5.4 kHz, 70 about 15 kHz). Those figures, and the 20 and 32 rows, were measured before the dark-range pass of 17 December, and they were not measured again. Treat them as a guide. The dark row is from the pass itself. Pressure adds on top of the amount.

**The dark range is narrow.** The dark swell lives at about 5 to 8. At 10 the swell is already down to 3.5 dB. The reference's player stayed in that range. A hand on your knob may not. Turn slowly there.

**The second knob: DECAY.** On GATE · LOW PASS GATE, DECAY sets how long each step's brightness takes to fall back. MOTM ACID's DECAY is 66 %. Lower is snappier. Higher gives a longer, slower fall.

**Why the loudness stays up while the filter moves.** In LOWPASS the filter only takes away brightness. The bass note's main part is its low fundamental, and that sits below where the filter closes, so it keeps playing at the same loudness. You hear the tone get darker and brighter, not quieter. The recording does the same. Only when you turn the sweep far down (amount about 8) does the filter close down to the fundamental itself, and then the level falls too, so the gate really gates. The gate in LOWPASS keeps the level flat up to a resonance (RESO) of about 72 %. Above that, the level follows the gate more, as in COMBO. MOTM ACID stays at 70 % on purpose.

**What was measured, and what is still open.** On the open and tail sections of the reference, the match was measured: the resonance, the roll-off, the harmonic shape and the overall tone. A dark-range pass on 17 December closed the dark section. These are the numbers, ours first and the reference's second:

| Dark section | Ours | Reference |
|---|---|---|
| Rests: how deep the gate closes | 23.2 dB | 21.9 dB |
| Rests: time to fall 20 dB | 68.5 ms | 54 ms |
| Notes: the swell as the gate opens | 10.9 dB | 9.5 dB |
| Tail section: how fast the cutoff falls | −18.9 oct/s | −23.0 oct/s |

What still differs: the tail falls more slowly than the reference's. The reference's dark passages carry steady hiss that a clean render cannot match. Whether it sounds right to you is for your ears to say (SRS OI-01). Nobody has listened.

### 10.5 The factory song: MOTM FULL

> **In short**
> - MOTM FULL is the factory song: rows 1–19 (patterns C01 to D03), 3 minutes 5 seconds, 95.9 BPM. It is the only factory song.
> - A01 is one bar of the reference recording. MOTM FULL is all of it: 74 bars of the synth segment, with the sweep written into the notes and a 606-style drum kit (section 10.6).
> - It is the demo. Song mode is on in a fresh project, so **PLAY** alone plays it from row 1. It stops by itself. No tempo setting is needed.
> - It is in a **fresh** project only.
> - The owner has not yet listened to it and accepted it as the demo. Everything below is measured.

**What it is.** The bass plays in three ways: held, gated and pinging (a short note on every step). The player's hand on the filter is in the notes. The drums enter in row 7 and stop in row 16. A dark, quiet passage comes in row 17. Row 19 is the tail.

| Row | Pattern | Name | What happens |
|---|---|---|---|
| 01 | C01 | MF 01 | The bass enters, bright and held. |
| 02 | C02 | MF 02 | Held notes turn into gated notes. |
| 03–05 | C03–C05 | MF 03–05 | Gated sweeps. Pings from bar 17. |
| 06 | C06 | MF 06 | Pings. |
| 07 | C07 | MF 07 | The drums enter. |
| 08–10 | C08–C10 | MF 08–10 | Kick and hat. Gated again from bar 35. A snare pickup. |
| 11 | C11 | MF 11 | The snare joins. |
| 12 | C12 | MF 12 | An open-hat pickup, then the full kit. |
| 13–14 | C13–C14 | MF 13–14 | The full kit. |
| 15 | C15 | MF 15 | The full kit, then the kick alone. |
| 16 | C16 | MF 16 | Four on the floor. The drums stop. |
| 17 | D01 | MF 17 | The dark, quiet passage. |
| 18 | D02 | MF 18 | It opens again. |
| 19 | D03 | MF 19 | The tail. **END**: the song stops. |

Every row plays its pattern once, with no mutes. LOOP is off. Song mode is on in a fresh project.

**Play it.**
1. Press **PLAY**. **Result:** MOTM FULL plays from row 1. The header shows C01 and 96 BPM (95.9, rounded). It runs for 3 minutes 5 seconds and stops by itself after row 19. The last notes ring out.
2. To play it again, press **PLAY**. It starts from row 1.
3. To see the rows, press **K6** and tap the **SONG** tab. **Result:** rows 01 C01, 02 C02 and on. F1 SONG is lit.
4. To loop one pattern instead, press **F1 SONG** so it is not lit (10.3).

**Stop and go on.**
- One **STOP** pauses. **SHIFT + PLAY** goes on from there. **PLAY** starts the paused row again.
- A second **STOP** goes back to row 1, the start of MOTM FULL.
- To start from another row: turn **DATA** to it and press **F6 GO**, then **PLAY**.

**Tempo.** No tempo key is needed. MOTM FULL stores 95.9 BPM in each of its patterns, and **F5 BPM/PAT** is lit in the factory project. If you turned **F5 BPM/PAT** off, the song runs at the project's 108 BPM, which is too fast. Press **F5 BPM/PAT** on SEQ · PATTERN to light it again.

**END.** Row 19 carries the END tag. The song stops after it. **F5 END** on the SONG tab moves the tag to another row (section 5.7). The song then stops after that row.

**A01 is the loop for your hand.** A01 "MOTM" is the plain one-bar loop for sweeping by hand. Turn song mode off, select A01, press **PLAY**, and turn the ENV → LPG amount of track 1 yourself (the one-knob sweep above). Hold **FILL** for its old kick and hat.

**How the sweep plays itself.** In A01 you turn the ENV → LPG knob. A song row cannot lock that knob, because locks hold sound settings and not matrix amounts. So MOTM FULL does something else. Its bass is MOTM ACID with LPG VEL set to 100 % and ENV → LPG set to 72. With LPG VEL at 100 %, each note's velocity sets how much of that 72 reaches the gate. Velocity 127 gives all of it. About half the velocity gives about half. The velocities run from 7 to 118, and they were fitted step by step against the reference, so the cutoff follows the player's hand. The error is 0.027 octave on average (rms) over every step where the reference can be measured. The worst step is 0.11 octave off. Because the gate is a bare gate, velocity changes nothing else. So in MOTM FULL, **velocity is the sweep knob**. If you change a velocity on the STEP tab, you change the sweep on that step.

**If it is too quiet.** The loudest part of MOTM FULL measures −19.1 dBFS RMS. The target was −17. The kit is already at full level. The notes say that raising **MASTER** by 2 dB gives the target, and that the soft clip then takes the tips of the kick. MASTER is a square law, so 2 dB up is about 99 % (the default is 88 %). This is a measurement. Nobody has listened.

**It appears only in a fresh project.** The factory project loads only when no saved project exists. A project you saved earlier keeps its own song, its own song mode and its own bank A. That may be an older song: three rows, or two pieces with a song called LANTERN before MOTM FULL. LANTERN was removed from the firmware on 17 December 2026. Since 19 December 2026 there is a key for it: **PROJECT › FACTORY DEMO** (chapter 14). It asks first if your project has unsaved changes, and **UNDO** brings your project back. Other ways:

| Where you play | How to get a fresh project |
|---|---|
| The phone player | PROJECT › FACTORY DEMO keeps your slots. Or open its help sheet, press **DELETE EVERYTHING SAVED…** and hold **HOLD TO DELETE** for 1.5 s (or tick the box and press DELETE): this deletes your project **and every slot** on that phone. |
| A DAW | Add a new plugin instance. Each instance has its own project, and a new one starts with the factory project. |
| The browser (the emulator or the Playground) | Clear the site's saved data in your browser. This deletes your project. |
| The VIBE Box | The project is a set of small files on the card, in a folder named `rp` (`head.bin` and one `pNN.bin` per used pattern). Deleting them gives a fresh project. The firmware has no key for this, and this was not tried on a Box. |

If you do not want to reset, build the rows by hand. On SEQ · SONG, press **F3 INSERT** for a new row, turn **encoder 1** to choose its pattern (C01, then C02 and on to D03), and press **F5 END** on row 19. Patterns that were never saved should still hold their factory content, but this was not checked on a saved project: look at SEQ · PATTERN, banks C and D.

**What was measured.** Measured by rendering the real firmware, not by ear.

| Quantity | Measured |
|---|---|
| Length | 185.2 s. It stops at its END. |
| Start | Row 1, at 95.9 BPM, with no key but **PLAY**. Checked in the scripted host: a fresh project, one **PLAY**; the last sound above −60 dBFS is at 186.0 s and it stops by itself. |
| Whole song | RMS −19.7 dBFS |
| Highest peak before the soft clip | −1.8 dBFS |
| Gaps | None longer than 1 s under −40 dBFS. |
| After the END | The tails ring out (−23 dBFS in the first half second). 3 s later it is silent (−89 dBFS). |

### 10.6 The 606-style kit

> **In short**
> - Six drum sounds, 24–29: 606 KICK, 606 SNARE, 606 HAT, 606 OPENHAT, 606 CYMBAL and 606 TOM.
> - They are made from the harmonic oscillator, the mod oscillator, the folder, WOOD and the gate, with the **noise source** (6.9) and the **function generator** (6.10). There are **no samples**.
> - The kick, snare, hat and cymbal were rebuilt with the noise and the function generator. The open hat is unchanged. The tom was rebuilt with the function generator.
> - The factory song MOTM FULL plays them. You can use them in any pattern.
> - They are close to the reference, not equal to it. The tables below say what changed and where each one still misses. Nobody has listened to the kit yet.

**How they are made.**
- **Kick and tom:** a sine wave (harmonic 1 alone). The function generator pulls its pitch down quickly (F>PITCH), so the pitch sweep and the click no longer share one envelope. The kick: F>PITCH about +30.4 st, F.DEC about 196 ms at note 30. The click is ENV → FM 25 on a 36 ms envelope. The tom: F>PITCH +14 st, F.DEC about 100 ms, a little WOOD.
- **Snare:** a tone (H1 and H3, FM'd at an inharmonic ratio) plus FLAT noise at about −1 dB that the function generator opens on the strike (F>NOISE 53 %, F.DEC about 150 ms), through the COMBO gate. COMBO filters the noise tail.
- **Hat:** the additive metal body (SERIES, fold, FM and AM by a bent square), as before, plus HIGH noise as the sizzle. The additive identity stays.
- **Cymbal:** the additive series at TUNE +12 st (21 semitones above the old cymbal), with less fold, plus HIGH noise lifted by the function generator on the strike, RESO 30 %.
- **Open hat:** the old additive recipe, unchanged (see below).
- **The gate:** the low pass gate in GATE mode, with its cutoff above 10 kHz, so it acts as an amplifier. LPG VEL is 100 %.

**Use them in a pattern.**
1. Choose a track with **A**. Turn **B** to a 606 sound. **Result:** the name shows in a toast and you can play it at once. **B** replaces the track's sound and keeps no undo except the `UNDO SOUND` chip (chapter 3).
2. Press **K6**. Place trigs on GRID (a pad, or **A** and the **DATA** push without pads).
3. Set the note on the STEP tab. The note is the pitch of the drum. The factory song uses F#1 (note 30) for the kick, G3 (note 55) for the snare, F#4 (note 66) for both hats and F#3 (note 54) for the cymbal.
4. Use one drum per track. A track plays one note at a time.
5. Keep trigs short. The song uses half a step for the hat, one step for the kick, snare and open hat, and two steps for the cymbal (LEN on the STEP tab).
6. Velocity matters. With LPG VEL at 100 %, velocity sets how far the gate opens. The song plays almost every drum at 127. The open hat is at 100. Two of the cymbal's four hits are at 90 (the soft ones).
7. To make a kit that sounds like a drum machine, put the kick on T2, the snare on T3, the hat on T4, the open hat on T5 and the cymbal on T6, as the song does.
8. The function generator's depths can be locked per step (7.2). Lock F>PITCH or F>NOISE on one step for a deeper kick or a longer snare burst.

**What changed: before and after.** Each voice was scored against the reference drums with the same measurements as before (the shape in third-octave bands, the centre of the sound, the decay times, the peak). The combined score (the "cost") is lower when closer; it adds the band shape, the centre, the decay and the line contrast.

| Voice | The miss | Before | After | Reference |
|---|---|---|---|---|
| 606 KICK | Started too low; the click was too long | Pitch 165 161 150 135 104 73 57 49 Hz. The high part of the click was still 6, 10 and 20 dB down at 12, 16 and 26 ms. Decay 22, 32, 78 ms. | Pitch 228 223 198 171 119 76 56 48 Hz. Click −12.2 dB, the high part gone in 4, 6 and 8 ms. Decay 18, 30, 64 ms. | Pitch 226 217 202 150 100 85 56 47 Hz. Click −12 dB, 5, 6.5 and 10 ms. Decay 17, 20, 84 ms. |
| 606 SNARE | Too much sound at 1–2 kHz | At 1131, 1425 and 1795 Hz: −3.0, −4.9, −4.2 dB. Shape 2.14. Cost 0.907. | −9.4, −9.7, −9.6 dB. Shape 1.61. Centre 3761 Hz. −20 dB at 128 ms. Cost 0.937. | −8.5, −9.5, −8.3 dB. Centre 3.8 kHz. About 125 ms. |
| 606 HAT | The band was too narrow | From 2.85 to 11.4 kHz: −23.4 −15.8 −10.9 −9.9 −9.7 −2.8 −8.3 dB (one peak at 9 kHz). Cost 0.951. | −16.1 −9.0 −6.2 −4.3 −2.1 −2.1 −5.0 dB. Centre 5881 Hz. −20 dB at 38 ms. Cost 0.767. | −19 −11.2 −8.1 −4.4 −2.8 −0.2 −3.5 dB |
| 606 OPENHAT | The skirts | Cost 0.972 | Unchanged | – |
| 606 CYMBAL | Too strong at 3–4.5 kHz | At 2.85, 3.59 and 4.53 kHz: −5.2, −3.5, −2.6 dB. Shape 4.07. Cost 1.518. | −17.4, −15.7, −7.9 dB. Shape 1.36. Centre 5702 Hz. Cost 0.943. | −13.3, −12.5, −6.2 dB |
| 606 TOM | (no reference) | 196 to 93 Hz. −20 dB at 72 ms. | 188 to 93 Hz (14 st by the function generator). −20 dB at 56 ms. | 606 toms: a short falling sine |

**What still misses.**
- **606 OPENHAT is unchanged.** A search with noise found a better shape (cost 0.877), but only at a peak of −17 dBFS, 10 dB quieter, too quiet even at LEVEL 100 %. The old recipe was kept. It plays as a quiet tick in the chain.
- **606 SNARE:** the main miss (the 1–2 kHz band) is fixed, but the overall score is level with the old snare (0.94 against 0.91), and the decay is a little longer at −6 dB.
- **606 HAT:** the lowest three bands are 2–3 dB hot.
- **606 CYMBAL:** now 1–4 dB under the reference at 2.8–4.5 kHz. The metallic lines still fall where our partials fall, not where the reference's do.
- **606 KICK:** the decay times are 18, 30 and 64 ms against the reference's 17, 20 and 84 ms.
- **MOTM FULL is still about 2 dB quiet.** Only the drum tracks changed. The drums now sit 1.9–2.3 dB under the bass in the drum sections (target 2 dB), and 370 of 370 drum bars match the reference, with onsets within 2.2 ms of the grid. The loudest section is still −19.2 dBFS RMS against a target of −17. The true peak before the clipper is −1.8 dBFS, set by kick and snare hits that land together. The kick is already at LEVEL 100 %, and the bass sets the balance, so the last 2 dB is the master level's job. MASTER +2 dB would put only about 0.2 dB of the coincident peaks into the clipper. Sounds 1–30 and the bass are bit for bit unchanged.
- **No high-pass.** The gate is a low pass. Nothing removes the low end of a hat except the sound's own shape.

**If you want to change one.** For a heavier kick, raise F>PITCH or F.DEC on 606 KICK. For a softer click, lower its ENV → FM (25). For a snappier snare, raise F>NOISE or NOISE. For a hat with more sizzle, raise NOISE; for brighter hats, raise TILT. Nobody has listened to the kit yet.

## 11. Recipes

> **In short**
> - Eleven short patches. Each starts from a factory sound. 11.9 to 11.11 use the noise and the function generator.
> - Numbers are starting points. Change them by ear.

**11.1 Bongo kit**
1. Track 1: BONGO LO. Track 2: BONGO HI. Track 3: CLAVE (turn **B** on track 3 to sound 11).
2. On GRID, put BONGO LO on steps 1, 4, 7, 11; BONGO HI on 3, 6, 8, 12, 15.
3. Give some BONGO HI steps a DECAY lock of 75 %: those notes ring.
4. Give ghost notes VEL 60 and MICRO +3: they sit back and sound darker.

**11.2 Log bass**
1. Track 4: LOG BASS. Play C2–A2.
2. GATE: DECAY 66 %, RESO 30 %. TIMBRE: WOOD 85 %, W.TONE 5 %.
3. For more knock: ROUTER ENV → FOLD +70.
4. In the sequencer, set SLIDE on a few steps for walking glides.

**11.3 Krell-style self-playing patch**
1. Load KRELL BLIP (sound 15). It has E.MODE CYCLE.
2. On KEYS press **F2 HOLD**. Play one key. The voice now plays by itself, with a random pitch, scan and pan on each cycle.
3. Lengthen E.DECAY to slow it down. Raise SEND to 60 % for space.
4. Patch RANDOM → M.RATE +30 for changing colours. Press **F2 HOLD** again to stop.

**11.4 Harmonic scan drone**
1. Load DRONE or HARM SWEEP.
2. SCAN: S.MIX 100 %, WIDTH 10 %, TILT +20.
3. Patch MOD → SCAN +40 with M.RANGE LOW and M.RATE about 0.1 Hz. The window walks slowly up and down.
4. Hold a note with **F2 HOLD**, or set a step's LEN to INF.

**11.5 Wood block with FILL rolls**
1. Track 3: WOODBLOCK. Put trigs on steps 5, 9, 13.
2. On step 16 add a trig with COND FILL, RETRIG 1/32, LEN 1 step.
3. On step 15 add a trig with COND FILL, RETRIG 1/16.
4. Hold **F6 FILL** on PLAY: the roll plays. Let go: the plain pattern plays.

**11.6 A polymetric pattern**
1. On SEQ · PATTERN press **F6 TRK LEN**.
2. Track 1: `T1 LEN` 16. Track 2: 12. Track 3: 10. Track 5: 7.
3. Keep M.LEN 16 (SHIFT on encoder 1).
4. The tracks drift against each other and meet again after many bars.

**11.7 Random-voltage melodies with the SVS**
1. Load STEP HARM, or any pluck. On ROUTER patch SVS → PITCH +50 (then stage 100 % = +12 st).
2. On SVS set the stages for a D minor shape: 0 %, 25 % (3 st), 42 % (5 st), 58 % (7 st), 83 % (10 st).
3. Set STAGES 5 and CLOCK EACH KEY / TRIG. Each trig plays the next stage.
4. Patch RANDOM → SCAN +40 for colour. For a melody that changes, lock SVS stages on some steps (with LOCK latched, open MATRIX · SVS).
5. The SVS is not quantised. Small changes give notes between the semitones.

**11.8 A compressor-pumped spring**
1. Give track 4 (LOG BASS) SEND 0 %. Give tracks 5 and 6 SEND 70 %.
2. SPRING: SPRING 70 %, DECAY 4 s, DRIP 60 %.
3. LEVELER: MODE LIMIT, PEAK RD 80, GAIN +6 dB.
4. Each bass note ducks the whole mix. The spring tail swells back between the notes. Watch the needle swing 6–10 dB.

**11.9 A kick with F>PITCH**
Load 606 KICK, set GATE · FUNCTION · DEPTHS F>PITCH about +30 st and F.DEC about 200 ms. The full steps are in 6.10.

**11.10 A snare with a noise burst**
Set SOUND · NOISE to about −1 dB FLAT, and F>NOISE about 53 % with F.DEC about 150 ms. The full steps are in 6.10.

**11.11 A slow CYCLE as an LFO on the gate**
GATE · FUNCTION: F.MODE CYCLE, F.ATK and F.DEC about 250 ms, F>GATE about +60, with a held note. The full steps are in 6.10.

## 12. In a DAW

> **In short**
> - 187 parameters can be automated: 18 per track, the mixer, the effects and the tempo.
> - The DAW's tempo, transport and loops lead.
> - The project is saved inside the DAW project.

### 12.1 Automation parameters

| Group | DAW names (track 1 shown) | Count |
|---|---|---|
| Per track (×8) | T1 Scan Center, T1 Scan Width, T1 Scan Tilt, T1 Fold, T1 Wood, T1 Mod Rate, T1 FM, T1 Gate Level, T1 Gate Decay, T1 Gate Reso, T1 Env Decay, T1 Spring Send, T1 Series, T1 Noise, T1 FG Decay, T1 FG Pitch, T1 FG Gate, T1 FG Noise | 144 |
| Mixer (×8) | T1 Level, T1 Pan, T1 Mute, T1 Solo | 32 |
| Selected track | Track (1–8) | 1 |
| Effects | Spring Mix, Spring Decay, Spring Tone, Spring Drip, Peak Reduction, Gain, Mode, Leveller, Master | 9 |
| Tempo | Tempo (30–300 BPM) | 1 |

- The parameter ids are permanent: `t1_scan_center` … `t8_fg_noise`, `mix_1_level` … `mix_8_solo`, `mix_select`, `fx_spring_mix` … `fx_master`, `tempo`.
- Turning a knob on the panel moves the DAW's parameter too.
- The plugin's Editor view has tabs T1–T8 and MASTER (cards SPRING, LEVELLER, OUTPUT). T1 Noise and T1 FG Noise are on the SOURCES card, and the FG parameters are on the ENV card. The step parameters (N.COLOR, F.MODE) and F.ATK are not automatable; they are stored with the sound.

> **Known limit.** Track parameters act on the kit of the pattern that is open. When the pattern or song row changes, automation writes into the new pattern's sound, and that is saved. Automate effects and mixer freely. For track sounds, use parameter locks or one pattern.

### 12.2 Mixer mapping

The plugin reports a mixer with eight channels. A mixer controller or the DAW's control surface sees: level, pan, mute and solo of each track, and the selected track. Recording is not per track, so no "arm" button is reported.

### 12.3 MIDI channels

- **MIDI OMNI**: put one MIDI track on any channel. It plays the selected track.
- **MIDI MULTI**: use eight DAW MIDI tracks on channels 1–8 for tracks 1–8.
- DAW notes play as written. OCTAVE and TRANSP do not move them.
- With **REC** armed and the sequencer playing, DAW notes are recorded too.

### 12.4 Transport and loops

- DAW play starts the sequencer at the DAW's position. DAW stop stops it.
- The DAW's tempo wins while it plays. The `Tempo` parameter sets the project tempo when it does not. The project tempo is used only while **BPM/PAT** is off. In the factory project it is on (section 5.7).
- DAW loops are followed exactly, also inside a song.
- **PLAY** on the panel while the DAW plays joins the DAW's position.
- Song mode is on in a fresh project. So DAW play runs the song MOTM FULL from the DAW's position, at the DAW's tempo. After the song's END (about 296 quarter notes, at bar 75 in 4/4) it is silent. To loop one pattern from the DAW, turn song mode off (10.3).

## 13. Troubleshooting, limits, glossary, credits

> **In short**
> - Most "no sound" cases are a mute, a closed gate or a source that needs a held note.
> - The known limits are listed honestly. Some are design choices, some are not done yet.

### 13.1 Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| No sound from the keys. | The track is muted (X on its tab), or its LEVEL is OFF. | Press **F5 MUTE** or pad 9–16. Check LEVEL on FX · MIXER. |
| Turning CENTER (SOUND · SCAN, GRID encoder 2) changes nothing. | S.MIX is 0 %: the window is not used. | Raise S.MIX on SOUND · SCAN. PLAY's first knob is TILT, which works on every sound. |
| Overlapping notes are silent. | LEGATO is on with a plucked sound. | Press **F3 LEGATO** on KEYS to turn it off. |
| CYCLE or the pulser does nothing. | They run only while a note is held. | Hold the key, press **F2 HOLD**, or set the step's LEN to INF. |
| A sustained sound ends at once. | ENV → LPG is unplugged; only the strike opens the gate. | Plug ENV → LPG on the ROUTER, or raise GATE. |
| My sound edits are gone. | **B** was turned, and then the browsed sound was changed (or the pattern): the `UNDO SOUND` offer ends there. | While `UNDO SOUND` shows, tap it. To keep a sound for good, copy the track (GRID **F3 COPY**; paste back with **F4**). |
| Encoders do not lock the step. | The page shows `Sn HELD`: its values cannot lock. | Go to GRID, SOUND, GATE, MATRIX · SOURCES / SVS or FX · MIXER. |
| A lock is not written. | All 8 lock lanes of the track are used (`LOCKS FULL`). | Clear locks you do not need (**NO LOCK**). |
| The pattern does not change. | AT END: it waits for the pattern's end. | Wait, or set **F2 AT ONCE** on SEQ · PATTERN. |
| PLAY loops one pattern, not the song. | Song mode is off. | Press **F1 SONG** on SEQ · SONG. |
| PLAY plays the song, not the pattern I chose or edited. | Song mode is on (it is on in a fresh project). | Press **F1 SONG** on SEQ · SONG so it is not lit. Then choose the pattern and press **PLAY** (10.3). |
| My edit changed the song. | You edited on GRID while the song played: the grid shows the song's pattern. | Turn song mode off before you edit (10.3). To get the factory song back, get a fresh project (10.5). |
| The song starts in the middle, not at row 1. | One **STOP** pauses: **PLAY** starts the paused row again. | Press **STOP** twice. Then press **PLAY**. |
| MOTM FULL sounds too fast. | **BPM/PAT** is off, so the project's 108 BPM is used. | Press **F5 BPM/PAT** on SEQ · PATTERN so it is lit, then **PLAY**. |
| The song stops early. | The END tag is on an earlier row. | On SEQ · SONG go to that row and press **F5** to remove it. |
| The song list is an older song (three rows, or LANTERN first), or banks C and D are empty. | A project you saved earlier has its own song. | Get a fresh project (10.5), or build the rows by hand. |
| The tempo knob does nothing. | The DAW plays and leads the tempo; or BPM/PAT is on. | Change it in the DAW, or on SEQ · PATTERN. |
| A MIDI channel plays the wrong track. | MULTI is on: channels 1–8 = tracks 1–8. | Choose OMNI on KEYS · KEYBOARD **F6**. |
| The mix pumps hard. | PEAK RD is high or MODE is LIMIT. | Lower PEAK RD; use COMPRESS. |

### 13.2 Known limitations

| Area | Limit |
|---|---|
| Listening | Sounds, effects, the demo MOTM FULL and the 606-style kit were tuned by measurement. Nobody has tuned them by ear yet, and the owner has not yet accepted the demo. |
| Factory song | It loads only into a fresh project. There is no key on the device to load it again (10.5). |
| END | A song holds one END at most. Rows after it do not play (5.7). |
| Song start | A DAW transport starts the song at row 1 and stops at the END. |
| Song rows | Every row starts all eight tracks again from step 1. A row change jumps all sound settings at once. |
| Sweep | A matrix amount cannot be locked on a step. MOTM FULL sweeps by velocity instead (10.5). The function generator's depths F>PITCH, F>GATE and F>NOISE can be locked. |
| 606-style kit | The open hat is unchanged and plays quiet; MOTM FULL's loudest section is still about 2 dB under its target (the master level's job). The gate is a low pass only, with no high-pass. Each voice's miss is in 10.6. |
| Noise | The 266's random voltages (spread, quantised, correlated outputs) are not built; RANDOM gives the stored and smoothed ones (6.9). |
| Function generator | One channel per voice. The 281e's quadrature mode is not built (6.10). |
| B (sound) | One copy per track: `UNDO SOUND` brings back the sound from before the browse until you change the browsed sound or the pattern. There is no user sound library. |
| DAW | Track parameter automation writes into the open pattern's kit (see 12.1). |
| Arp and pulser | Tempo-locked but not phase-locked to the sequencer's steps. |
| Retrig | No velocity ramp. |
| Recording | Recorded trigs are one step long. A just-recorded note with negative micro timing can sound twice once. |
| STOP | A note due in the last 0–31 samples before STOP can sound very briefly. |
| Pitch bend | Fixed at ±2 semitones. |
| Pressure | Poly aftertouch is folded into one value per track. |
| Mixer | No per-track record arm. |
| Leveller | No high-frequency sidechain switch. LIMIT is a ratio change, not a circuit model. |
| Spring | At 48 kHz the chirp is about 10 % shorter. Small aliases around 3.7 kHz at −42 dB. |
| LPG | One vactrol model, not two mismatched cells. GATE mode with high RESO rings above 10 kHz. |
| Folder | Folding makes the tone louder; brightness rises only roughly evenly. |
| Safety net | After four broken audio blocks in a row the effects are reset; that block can take long. |

### 13.3 Glossary

| Term | Meaning |
|---|---|
| Track | One of eight voices, each with its own sound and steps. |
| Sound | The 57 parameters, the routes and the preset voltages of one track. |
| Kit | The eight sounds of a pattern. |
| Pattern | Up to 64 steps for 8 tracks, with its kit, length, scale, swing and tempo. |
| Bank | A group of 16 patterns: A, B, C or D. |
| Step | One place in a track's sequence. |
| Trig | A step that plays a note. |
| Lock trig | A step that plays no note but changes locked parameters. |
| Lock | A parameter value stored on one step. |
| Latch | To hold a state without holding a key: the SHIFT latch, the LOCK latch. |
| Condition | A rule that decides whether a trig plays. |
| Cue | A pattern waiting to take over. |
| Strike | The flash of light a note gives the vactrol. |
| Vactrol | A lamp and a light-dependent resistor. It makes the gate's slow, soft fade. |
| LPG | The low pass gate: a filter and a level control in one. |
| Route | A connection from a source to a destination in the matrix, with an amount. |
| Source | A modulation signal: ENV, MOD, RANDOM, PULSER, PRESS, KEY, SVS, PRESET. |
| Destination | What a route changes: PITCH, SCAN, WIDTH, FOLD, FM, LPG, M.RATE, PAN. |
| Amount | How strong a route is, −100 to +100. |
| SVS | The sequential voltage source: 3–5 stages that step on each note or pulse. |
| Toast | A short message in the legend strip (2.2 s). |
| Chip | A lasting small label at the right end of the legend strip. |
| Badge | A label in the header: `LOCK Sn` or `Sn HELD`. |
| Browse | What **B** does: load the factory sounds one by one into the track as a preview; `UNDO SOUND` brings back the sound from before. |
| EDITED | The tag under the sound name in the header: the track's sound is not the factory sound of that name. |
| P.RATE, P.MODE, R.RATE | The pulser's rate and mode, the random source's rate – the names on the screen and in HOME. |
| FOCUS | The mode where **DATA** walks over every control. |
| END (song) | A tag on a song row: the song stops after that row. **F5 END** keeps one at most (5.7). |
| Additive synthesis | Making a sound by adding sine waves (harmonics). This instrument's oscillator works this way. |
| Sideband | A new partial that FM or AM makes next to an existing one. |
| Noise colour | The slope of the noise spectrum: LOW (−3 dB per octave), FLAT, HIGH (+3 dB per octave). N.COLOR (6.9). |
| Function generator (FG) | A second envelope for each track, after one channel of the Buchla 281e: F.ATK, F.DEC, F.MODE and the depths F>PITCH, F>GATE, F>NOISE (6.10). |
| Depth | How much the function generator moves one destination. Bipolar depths run from the centre (0) up and down. |
| 266 | The Buchla 266 Source of Uncertainty: the model for the noise colours (6.9). |
| 281e | The Buchla 281e Quad Function Generator: the model for the function generator (6.10). |
| Ping | A short note on every step. MOTM FULL's bass plays this way for a while. |
| Fresh project | A project with nothing saved: it loads the factory content, including the factory song (10.5). |

### 13.4 Credits and inspirations

THE RED PANEL is an original design, written for the VIBE Box Challenge, December 2026. It is built with the VIBE FM SDK. It names these as inspirations only. No code, schematics or artwork were copied. None of these companies is affiliated with it or endorses it.

- Don Buchla's instruments: the Music Easel, the complex oscillator and its wavefolder, the low pass gate, the source of uncertainty, the sequential voltage source, and the red panels that gave it its name.
- Verbos Electronics (the harmonic oscillator idea) and Make Noise.
- The Teletronix LA-2A (optical levelling) and spring reverb tanks.
- Elektron's Digitakt (how a step sequencer with locks, conditions and a kit per pattern feels).
- OberVave 3 in the SDK, read for how a firmware talks to a DAW.

"VIBE FM" is a trademark of its owner. THE RED PANEL is a firmware built with the VIBE FM SDK.

### 13.5 Licence

- The firmware is free software under the **GPL-3.0-or-later** licence.
- The VIBE FM SDK is Apache-2.0. It belongs to its authors and is not part of this project.
- This manual is part of the project and shares its licence.

## 14. Projects (songs): new, save, save as, load, clear

> **In short**
> - Your project is the song you play: every pattern, the kit in each, the song rows, the settings. It saves itself.
> - **PROJECT** is a section of its own. Open it from any page: tap the **PROJECT** chip above the four values, or press **SHIFT + REC**, or **MENU**.
> - It keeps up to 7 saved copies, called slots, with a name. Load one back at any time.
> - **NEW (BLANK)** gives a totally blank project: **INIT** on every track, no notes, no song. Only MOTION and the MIDI mode stay.
> - Everything that erases asks first. You **hold** a key for 1.5 seconds, or turn DATA and press. **UNDO** takes it back until you restart.

### 14.1 Where it is

The **PROJECT** chip sits in the strip above the four values, left of the SHIFT chip, on every page and always in the
same place. Tap it to open the section; tap it again to go back. **SHIFT + REC** does the same on every page (hold
SHIFT and the chip reads REC: PROJECT), and so does **MENU** on a VIBE FM or a controller. A star, **PROJECT \***, with a
pencil tip, means the project has changes that no slot holds yet.

![PLAY: the PROJECT chip.](img/manual/project-play-chip.png)

![SEQ with SHIFT held: the chip shows its key, REC.](img/manual/project-seq-shift.png)

![The PROJECT section.](img/manual/project-section.png)

At the top: the project's name, its slot (or NO SLOT YET) and its state: a tick and SAVED IN ITS SLOT, or a pencil tip and
UNSAVED CHANGES. Then one line per action, each with a few words on what it does. Below the list, the chosen line in
plain words.

| Line (pad) | What it does |
|---|---|
| 1 SAVE | Into the project's own slot, at once. A project in no slot opens SAVE AS. Also **F5**. |
| 2 SAVE AS... | Choose a slot 1–7 and type a name (14.2). |
| 3 LOAD... | Load one of your slots (14.3). |
| 4 FACTORY DEMO... | Load the song a fresh instrument plays. Your slots stay. |
| 5 NEW (BLANK)... | A blank project (14.4). |
| 6 CLEAR ALL PATTERNS... | Every note and lock, and the song (14.4). |
| 7 CLEAR ALL TRACKS... | Every sound back to INIT; the notes stay (14.4). |
| 8 UNDO / REDO | Take back the last NEW, LOAD or CLEAR; again puts it back. Also **F6**. |

| Control | What it does here |
|---|---|
| DATA, encoder 1, F2 UP, F3 DOWN | Choose a line |
| DATA pressed, ENTER, F4 OPEN, a tap on the line, pads 1–8, FOCUS | Open it |
| F1 BACK, RETURN | Back one level; from the list, to the page you came from |

### 14.2 SAVE AS: a slot and a name

![SAVE AS: the seven slots, the name, and a keyboard of its characters.](img/manual/project-saveas-named.png)

1. **Encoder 1** (or pads 1–7, or a tap) chooses the slot. A dot marks a slot that holds a project.
2. Type the name, up to 12 characters (A–Z, 0–9, space, -). Tap a key on the screen, or turn **encoder 3**, **B** or
   **DATA** to change the letter and **encoder 2** or **A** to move. **DATA pressed** or **ENTER** goes to the next place.
   **F2 <** and **F3 >** move, **F4 DELETE** removes a letter, **F5 CLEAR** empties the name.
3. **F6 SAVE**. The strip says **SAVED: SLOT 1 GROOVE**.

A slot that holds another project is replaced only after the warning (14.5), **REPLACE SLOT 1**, which says that the old
copy cannot be brought back. If the store is full, the strip says **STORE FULL: NOT SAVED**; the slot and your project
stay as they were.

### 14.3 LOAD

![LOAD: the slots with names and patterns, EMPTY ones, the factory demo.](img/manual/project-load.png)

Choose a row with **DATA** or **encoder 1** (pads 1–8), then **F6 LOAD** (or DATA pressed, or a second tap). If your project
has unsaved changes, the warning comes first. A slot that does not load says why (EMPTY, DAMAGED, NEWER FIRMWARE); nothing
changes then. Loading keeps MOTION and the MIDI mode: they are your set-up, not the song's.

### 14.4 NEW (BLANK), CLEAR ALL PATTERNS, CLEAR ALL TRACKS, and INIT

| Action | Erased | Kept |
|---|---|---|
| **NEW (BLANK)** | Everything: all 64 patterns (each becomes the empty pattern with **INIT** on all 8 tracks, no trigs, no locks), the song, the effects (the spring silent, the leveller off), the keyboard settings, mutes, the metronome. Tempo 120. | MOTION, the MIDI mode, your saved slots. |
| **CLEAR ALL PATTERNS** | Every trig, every lock, every lock lane in all 64 patterns; the song rows. | Every sound, length, speed, swing and pattern tempo, the effects, the mutes, the slots. |
| **CLEAR ALL TRACKS** | Every track's sound in all 64 patterns becomes **INIT**. | Every note and lock, the song, the tempos, the effects, the slots. |

**INIT** is the plainest sound of the instrument, like a synth's init patch: the fundamental alone, no fold, no wood, no
noise, no routes, no spring send, the gate in COMBO with a medium decay. It is audible at once. It is the last sound of
the browser (**B**), and **SOUND F6 INIT** puts it on the selected track: press twice (SURE?), and a third press is UNDO,
as for the other small edits. The smaller clears stay where they were: SEQ · GRID **F5 CLEAR** and **SHIFT + F5** (5.7).

![The NEW warning: what is erased, what is kept.](img/manual/project-warn-new.png)

![A blank project on SOUND: INIT on every track.](img/manual/project-new-sound.png)

![CLEAR ALL PATTERNS.](img/manual/project-warn-clear-patterns.png)

![CLEAR ALL TRACKS.](img/manual/project-warn-clear-tracks.png)

### 14.5 The warning and the hold

Every action that erases a song opens the same warning: its name, what is erased, what is kept, and whether UNDO brings
it back. **CANCEL** is always first: **F1**, **pad 1**, the CANCEL button, **RETURN**, or **ENTER** / **DATA pressed**
while the bar is empty. One press.

To confirm, **hold** the wide key at the bottom of the screen (any of **F2–F6**, or a finger on it) or **pad 16** for
**1.5 seconds**. The bar fills steadily and the line counts down. If you let go early, nothing happens. You can take as
long as you like before you start: the warning waits a full minute.

![Half way through the hold.](img/manual/project-hold-half.png)

**No hold needed.** Turn **DATA** to the right until the bar is full (12 steps, at any speed), then press **DATA**,
**ENTER** or the wide key once. This is also the way with FOCUS (one knob and one button).

![The bar filled by DATA: one press now confirms.](img/manual/project-turn-full.png)

Anything else closes the warning with nothing done. When it is done, the result stays until you move on: **OK** and,
where it can be taken back, **UNDO**.

![Done: the result with OK and UNDO.](img/manual/project-done-new.png)

**Sound.** NEW, LOAD and the clears stop the sequencer first. The notes ring out through their gates, with no click.

**MOTION CALM.** The bar moves in three still steps and the countdown in half seconds. Nothing blinks.

![The same warning in MOTION CALM.](img/manual/project-calm-hold-half.png)

![REPLACE SLOT: this cannot be undone, said plainly.](img/manual/project-warn-replace.png)

### 14.6 UNDO

UNDO (line 8, F6 on the list, or the result screen) brings back the song from before the last NEW, LOAD, FACTORY DEMO or
CLEAR ALL. Press it again to go forward (REDO). It is kept in memory: it is gone when the instrument restarts. Replacing
a slot with SAVE AS cannot be undone.

### 14.7 Where slots live

| Where you play | Where the slots are |
|---|---|
| A DAW (VIBE FM VST) | Inside the DAW project, with the working project, per plugin instance. Kept when you save the DAW project. Not DAW parameters. |
| The browser | In the browser's storage for the site. |
| The phone player | On the phone, in this browser. About 7 projects the size of the factory demo fit. A fuller phone says STORE FULL and keeps what it had. DELETE EVERYTHING SAVED in the help sheet deletes the slots too. |
| The VIBE Box | On the card, in `rp/s1a` … `rp/s7b`. Not tried on a Box. |
