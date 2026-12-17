> **Removed from the firmware on 2026-12-17** at the owner's request; MOTM FULL is the single demo song (ADR 0024).
> This file is kept as a record only; git history has the sounds, patterns and song rows.

# DEMO SONG – "LANTERN", the factory song (bank B)

Owner files: `firmware/red-panel/rp_factory.c` (sounds 23–29, patterns B01–B07, `song()`), `tests/native/test_factory.c`
(section 5), `tools/render/songstyle.py` (style metrics), `tools/render/song-play.json` (the real firmware plays the
song), this note. Nobody listened. Every number below comes from a render: either the native renderer
(`tools/render/render.c`, the real modules) or the real wasm (`sdk/tools/wasmtest.mjs`, `vibe-check.mjs`).

Style reference supplied by the owner: "Everything Ends Here" (a Buchla Music Easel record), 7 min 31 s, a decoded
~107 kbit MP3.

## 1. The style brief: general characteristics of the reference

Method: `python3 tools/render/songstyle.py ref <st.wav> <out>` gives RMS, spectral centroid, 85 % roll-off, L/R
correlation and S/M every 0.5 s. It also gives band shares, crest, the slope of the 3 s RMS, and the pulse. The pulse
is the autocorrelation of an onset curve made from the spectral flux of 85 ms frames. On top of that I made
log-frequency spectrograms at three resolutions (whole piece, 30–1000 Hz for the bass, the last minute) and read them
by eye. I also took a bass track (the lowest strong peak, 35–130 Hz, every 0.1 s) and a pitch-class profile
(100 Hz–4 kHz). Fine detail above ~15 kHz is not trusted.

1. **One continuous texture of one instrument, 7.5 minutes, in mono.** L = R (S/M below −60 dB; the two channels are identical). No drums.
2. **No beat.** The onset autocorrelation is weak: 0.06–0.22 in the first two thirds. There are ~2–2.6 soft events
   per second. A faint ~0.3 s grid (ac 0.34) appears only in the last third.
3. **The harmony is an ostinato.** The bass root changes every ~4.6 s (median of 92 segments), and one short cycle of
   roots repeats from start to end. The form comes from timbre and layering, not from harmonic development.
4. **The register is low.** The bass fundamentals sit at 49–78 Hz. In the first two minutes the band shares are
   −2.4 dB below 120 Hz, −3.9 dB at 120–500 Hz, −16 dB at 0.5–2 kHz and −38 dB at 2–6 kHz. Almost everything is under
   500 Hz.
5. **The colour is major and bright.** The pitch-class energy is concentrated on the notes of one major chord with
   added seventh / ninth colour. The roots move by thirds. There is no minor colour. The tuning is about +28 cents from A440
   (analogue, not trimmed).
6. **The opening is short.** The first sound comes at 0:05. Full level is reached by 0:13: from −54 to −20 dBFS in
   8 s.
7. **The dominant gesture is a slow opening of the spectrum over five minutes.** The median centroid is 140 Hz
   (0:13–1:58), then 440 Hz (1:58–4:42), then 980 Hz (4:42–6:52). Upper partials appear one by one as "ladders" above
   the bass.
8. **Loudness moves from the bass to the mids.** The level holds a plateau of −18.4 dBFS for ~2 minutes. At 1:58 it
   steps down ~6 dB as the bass thins. It then declines slowly while getting brighter: −2.0 dB/min over the whole piece
   (whole-piece RMS −22.9 dBFS).
9. **Air arrives late.** At 4:42 a hiss/noise layer enters. The 6–16 kHz share goes from −59 to −24 dB.
10. **The texture becomes more articulated.** Crest factor is 11 dB early and 16 dB later. The 3 s RMS is steady
    inside each section (about ±2 dB).
11. **The reverb is modest.** When the sound stops, the tail falls 18 dB in 0.8 s and reaches −70 dB in ~4 s: a short
    room, not a wash.
12. **The ending is a collapse, then a coda.** At 6:52 the texture falls back to the bass alone (centroid 140 Hz). It
    stops at 7:01. About 5 s of near silence follow. Then comes a 25 s coda of broadband noise texture (centroid
    1.8 kHz, −33 dBFS) that fades out.

## 2. The piece: "LANTERN"

**3 min 48.9 s** at the project's **108 bpm**. Nothing needs switching on but the song itself: the slowness is in the
per-track speeds and the vactrols, not in the tempo. **A aeolian / dorian.** The bass walks a 64-beat cycle:
**A (12 beats) – F (10) – C (10) – G (8) – A (8) – D (8) – G (8)**, i.e. one harmonic change every 4.4–6.7 s. It plays
the cycle once per pattern, with roots in A1 … D2 (44–73 Hz). Every other note in the piece is drawn from
**A C D E G** only. Those five notes sit well over all five roots, so the free-running tracks can never clash.

Every pattern is per-track, master **64 steps at 1/4x** (one step = one beat = 0.556 s, 35.6 s a pass). The exception
is B07, at 28 steps (15.6 s). Track speeds: 1/4x (a step is a beat) or 1/2x (0.28 s). Track lengths: 64, 20, 23, 29,
so the parts shift against each other within each pass.

| track | sound | speed / length | what it does |
|---|---|---|---|
| T1 | ROOT | 1/4x, 64 | the bass cycle above; velocity 84 → 108 → 86 over the song (the gate opens with it) |
| T2 / T3 | PEDAL ×2 | 1/4x, 64 | A2 held all through (one INF note per pattern). FINE −3 / +3 cents, panned 36 / 64: a slow beat (0.4 Hz at A2, faster on the upper harmonics). Their own LFOs (0.107 / 0.13 Hz) walk the scan windows apart. Every second beat a trigless lock trig moves SCAN CENTER, TILT, FOLD and LEVEL a little: that is the arc. |
| T4 | BLOOM | 1/4x, 20 | three slow swells (E – A – G, 5–6 beats each). The envelope walks a narrow window up the harmonic series as each note opens. An octave lower in EMBER / KINDLE. |
| T5 | GLASS | 1/2x, 23 | the motif: E5 A5 G5 D5 E5 C5 G4 A4 on half-beat steps 0 3 5 9 12 14 18 20, micro-timed (−4 … +9/24), thinned per section by probability (13 % … 100 %) and 1:2 / 2:2 |
| T6 | HOLLOW | 1/2x, 29 | a low wooden answer (A3 E4 G3 D4 C4 E3 A3), GLOW – SMOULDER |
| T7 | AIR | 1/4x, 64 | breath high up (a folded, FM'd note shaken by stepped random at ~35 Hz). It fades in during GLOW, holds through the peak and fades out in SMOULDER (LEVEL lock ramps). |
| T8 | FULL SAW | 1/4x, 64 | the roots an octave up: an additive saw with SERIES on, behind a slow resonant LOWPASS gate. It enters halfway through KINDLE, and GATE LEVEL locks open it towards the peak. |

### Sections and song rows

| row | pattern | bars (4/4) | time | what happens | RMS (native) | centroid |
|---|---|---|---|---|---|---|
| 1 | B01 EMBER | 16 | 0:00–0:35.6 | PEDAL L from 0:00 and PEDAL R from 0:03, each fading in over ~11 s. ROOT enters at 0:02 on A. BLOOM (low) swells only in the 3rd / 4th loop. GLASS only at 13 %. Dark: the window sits on the lowest harmonics. | −21.7 | 108 Hz |
| 2 | B02 KINDLE | 16 | 0:35.6–1:11.1 | BLOOM in every loop, GLASS at 25–67 %, FULL SAW creeps in at 0:53 | −20.0 | 317 Hz |
| 3 | B03 GLOW | 16 | 1:11.1–1:46.7 | BLOOM up an octave, HOLLOW enters, AIR fades in from 1:33, PEDAL FOLD starts | −19.2 | 719 Hz |
| 4 | B04 BLAZE | 16 | 1:46.7–2:22.2 | everything. Windows highest, FOLD 0.08 → 0.22, SAW gate opening, GLASS full with 1:2 / 2:2 turns | −17.4 | 935 Hz |
| 5 | B05 BLAZE II | 16 | 2:22.2–2:57.8 | the peak held, AIR at its loudest, a second GLASS variant | −17.2 | 1053 Hz |
| 6 | B06 SMOULDER | 16 | 2:57.8–3:33.3 | windows close (SCAN CENTER 0.42 → 0.12). AIR and SAW fade out. HOLLOW and GLASS are sparse. | −19.4 | 603 Hz |
| 7 | B07 ASH, **END** | 7 | 3:33.3–3:48.9 | the last A: ROOT for 16 beats sinking, the PEDALs for 22 beats fading (LEVEL 0.46 → 0.12), one BLOOM swell, one last GLASS E5 on a very slow vactrol. All notes end before the row does: the tails ring, then the song stops. | −24.6 | 179 Hz |

`RP.song` holds 7 rows. Each row plays its pattern once, with no mutes. Row 7 carries the END. `song_loop` is 0.
`song_mode` is 0, as before: PLAY still loops A01. Bank A (A01–A04) and sounds 0–22 are bit-identical to before (see
section 4).

### The new sounds (appended: ids 23–29)

| id | name | what |
|---|---|---|
| 23 | ROOT | near-sine log (H1 + a little H2 / H3), big dark WOOD body, dark LOWPASS gate, short swell, out ~2 s |
| 24 | PEDAL | all 8 harmonics behind a scan window. A 0.1 Hz triangle and a smooth random walk move it. 2 s in, ~3 s out. |
| 25 | BLOOM | full slider set, narrow window (WIDTH 0.22). ENV → SCAN 55 makes each note open up the series. |
| 26 | GLASS | soft bell: a touch of FM at the 2.76 bar ratio on the strike, COMBO gate at DECAY 0.9 |
| 27 | HOLLOW | low wooden pluck: odd-leaning sliders, WOOD 0.85, a slow COMBO gate |
| 28 | AIR | SERIES on, FOLD 0.45, FM 0.75 at an inharmonic ratio. Stepped random at ~35 Hz shakes the mod rate and the FM: a band of noise with a pitch in it. |
| 29 | FULL SAW | 1/k saw with SERIES, resonant LOWPASS gate at DECAY 0.85. A 0.09 Hz triangle pans it. |

All of them patch ENV → LPG at 50 or more (`test_voice.c` requires it). Each makes sound alone from one key at a sane
level (`test_factory.c` §2).

## 3. How to play it on the instrument

The factory song only appears in a **fresh project**: the factory content loads only when no saved project exists. A
project saved before this change keeps its old 3-row song.

1. Press **K6** (SEQ).
2. Tap the **SONG** tab, or press **RIGHT** until SONG is open (GRID → STEP → PATTERN → SONG). It lists 01 B01 … 07 B07,
   with END on row 7.
3. Press **STOP** twice. This puts the song cursor on row 1.
4. Press **F1 SONG**. F1 lights and the panel says SONG PLAYS.
5. Press **PLAY**. LANTERN runs for 3:49 and stops by itself after ASH.
6. To go back to looping a pattern, press **F1 SONG** again.

No tempo setting is needed: the song is written for 108 bpm and every pattern stores 108. With F5 BPM/PAT on it plays
the same. `tools/render/song-play.json` does steps 1, 2, 4 and 5 on the real wasm: the screenshot shows SONG PLAYS,
NOW ROW 4.

## 4. Measurements

Renders: the native renderer (`SONG=1 build/render/render demo 236 build/render/out/song`, analysed with
`python3 tools/render/songstyle.py song build/render/out/song <out> 0,35.56,71.11,106.67,142.22,177.78,213.33,228.89`)
and the real wasm (`node sdk/tools/wasmtest.mjs build/red-panel.wasm tools/render/song-play.json <dir>`). The two agree
to 0.1–0.2 dB per section.

| | measured | target |
|---|---|---|
| duration (PLAY → stop) | **228.9 s** (3:48.9), stops exactly at its END (test: ±0.5 s) | 2.5–4 min |
| RMS per row (native / wasm) | −21.7 / −21.6 · −20.0 / −19.9 · −19.2 / −19.1 · **−17.4 / −17.5 · −17.2 / −17.2** · −19.4 / −19.4 · −24.6 / −24.7 | peak section −18 … −16 |
| whole song RMS | −19.2 dBFS | |
| true peak before the soft clip | **−4.0 dBFS** (no sample reaches the 0.9 knee). Wasm output peak −4.2 dBFS. | < −1 dBFS |
| leveller gain reduction | mean 1.6 dB. By row: 0.3 · 0.8 · 1.4 · **3.0 · 3.3** · 1.3 · 0.1 dB. Max 4.5 dB. 59 % of the time between 1 and 5 dB; the rest is the quiet opening and ending, under 1 dB. | mostly 1–5 dB |
| clipping / DC / NaN | none / < 2e-9 / 0 | |
| gaps | none: no 250 ms window under −40 dBFS before the last row (test). The longest stretch under −50 dBFS is 1.2 s, in the ending. | none > 2 s except the end |
| after the END | music audible to 228.0 s; silent after the stop (test: 3 s after the END < −70 dBFS). No stuck notes. | |
| CPU, real wasm, the song (`vibe-check --script tools/render/song-play.json`), two runs | **mean 3.1–3.2 %, 99.9th percentile 7.0–7.7 %** of a 128-frame block | |
| CPU, `sh tools/build.sh check` (its own chords) | mean 4.3 %, 99.9th percentile 8.6 % (before this change: 3.6 / 18.1, run-to-run noise) | |

### The style next to the reference

| metric | reference | LANTERN | comment |
|---|---|---|---|
| beat / pulse (onset autocorrelation, best lag) | 0.06–0.34, faint 0.3 s grid late | 0.09–0.33. The 0.28 s half-beat grid shows faintly at the peak (0.33). | no drums, no audible tempo in either |
| soft events per second | ~2–2.6 | 1.3–3.4 | |
| harmonic rhythm | a root every ~4.6 s, one cycle repeated | a root every 4.4–6.7 s, one 35.6 s cycle repeated | same idea, own cycle |
| bass register | 49–78 Hz | 44–73 Hz | |
| centroid by section | 140 → 440 → 980 Hz, then the collapse | 108 → 317 → 719 → 935 → 1053 → 603 → 179 Hz | same opening gesture, compressed into 3 minutes, then closed again |
| centroid 10 / 50 / 90 % | 136 / 500 / 1112 Hz | 111 / 640 / 1105 Hz | |
| band shares early (< 120 / 120–500 / 0.5–2k / 2–6k / 6–16k, dB) | −2.4 / −3.9 / −16.3 / −38 / −59 | −0.9 / −8.5 / −12.9 / −47 / −67 | bass-heavy, dark |
| band shares late / at the peak | −11.2 / −5.0 / −3.0 / −9.9 / −24.4 | −10.2 / −5.0 / −3.9 / −7.5 / −22.2 | the mids take over, air arrives |
| level shape | plateau, step down, −2 dB/min decline | rise +4.5 dB to the peak, then −7 dB into the end | **differs on purpose**: the brief asked for opening → peak → dissolve |
| crest | 11 → 16 dB | 11.4 → 13.6 dB | |
| stereo | mono (S/M < −60 dB) | L/R correlation 0.90, S/M −12.7 dB | **narrow, not mono**: the beating pair and the random pans use the instrument's stereo |
| ending | collapse, a 0.8 s / 4 s tail, silence, then a noise coda | a 6 s fade (−22 → −48 dBFS, 3:40–3:46), the vactrol and spring tails, stop | no coda: the song stops after ASH |

### Bit-identity of the old content

Sounds 0–22 and patterns A01–A04 are unchanged. This holds for the data (FNV hashes taken before the change, now
checked in `test_factory.c`) and for the renders: `cmp` of the native renders of A01–A04, of sounds 0 / 7 / 13 / 22,
and of plain PLAY (A01) against a renderer built from the old `rp_factory.c` shows identical files.

### Tests

`tests/native/test_factory.c` §5 covers both the data and the render.

- **Data (§5a).** The data hashes above. Sounds 23–29 have their names. There are 7 song rows B01…B07 ×1, with no
  mutes, one END on the last row, and loop / song mode off. Every B pattern is valid: steps, conditions, lanes unique,
  locks only on trig / lock steps. The rule "a lock trig carries every lane in use" holds, since a lock trig replaces
  all of a track's locks. The harmony holds: ROOT / FULL SAW only on A F C G D, all other tracks only on A C D E G.
  Every note of B07 ends at least a beat before the song does. The PEDAL window opens towards BLAZE and closes again.
- **Render (§5b).** All 7 rows are played. It stops at its END. There is no 250 ms window under −40 dBFS before the
  last row. The peak is under −1 dBFS before the clipper. Whole RMS is −23 … −16 dBFS. The BLAZE rows sit at −19 …
  −15.5. The arc holds: the opening and the end are each > 3 dB under the peak. It is silent 3 s after the END, with no
  NaN.

`test_factory`: PASS (16331 checks). `sh tools/test.sh`: **ALL PASSED (27 checks)**. `sh tools/build.sh check`:
**PASSED**. `sh tests/a11y/flash-check.sh`: **PASSED**.

### Listening files (build/listen/, 48 kHz 16-bit stereo)

| file | what |
|---|---|
| `demo-song.wav` (44.5 MB) + `demo-song.m4a` (AAC 128k) | the real wasm, as the instrument plays it: PLAY at 0.5 s, the song ends at 229.4 s, 232 s in all |
| `demo-song-dry.wav` (44.6 MB) + `demo-song-dry.m4a` | native, the voices only (no spring, no leveller), times the default MASTER gain (0.88²) so it does not clip (peak −1.0 dBFS); PLAY at 0.0 s |

## 5. Listening checklist for the owner

Times are in `demo-song.wav`; add 0.5 s to song time.

1. **0:00–0:20: does the opening emerge** rather than start? If no, use a longer fade: raise the PEDAL LEVEL ramp's end
   step (`ramp(s, 3, RP_LEVEL, at, at + 20, …)` in `lantern()`), or lower ROOT's EMBER ramp start (0.25).
2. **Whole song: is the beating of the two PEDALs a slow shimmer, not a wobble?** If too fast or too seasick, change
   PEDAL L / R FINE (0.485 / 0.515 = ±3 cents). Closer to 0.5 is slower.
3. **0:36–1:11: does the song open gradually, or does KINDLE jump in?** If it jumps, lower BLOOM's KINDLE level
   (`BLV[1]`) or the GLASS probabilities in `GC[1]`.
4. **Is the GLASS motif audible but not a lead?** If buried, raise GLASS LEVEL (0.9) or the GLASS velocities (`GV`). If
   too pingy, lower GLASS ENV → FM (22).
5. **1:33–2:58: is AIR breath, or does it read as distortion / crackle?** If crackle, raise AIR R.SMOOTH (0 → 0.3–0.4).
   That makes it smoother but slightly more periodic. Or lower its LEVEL ramp (`0.5f` in BLAZE II).
6. **Peak (1:47–2:58): does FULL SAW glue or buzz?** If it buzzes, lower its GATE LEVEL ramp (`SG`, max 0.12) or its
   RESO (0.4).
7. **The leveller at the peak (3.0–3.3 dB): glued, or pumping on the root changes?** If pumping, lower ROOT's level in
   BLAZE (`RL[3..4]` 0.45) rather than touching the leveller.
8. **Does the bass carry, without booming, on your speakers?** F1 is 43.7 Hz. If it booms, lower ROOT LEVEL (`RL`) or
   its WOOD (0.45).
9. **Root changes: does each new root re-swell smoothly, with no click or gap?** If not, raise ROOT ENV ATTACK (0.6)
   a little, e.g. 0.65.
10. **2:58–3:33: does SMOULDER feel like dissolving, not like a mix fault?** If it thins too fast, slow the AIR / SAW
    fade-outs: AIR's ramp ends at step 30 and SAW's at step 40.
11. **3:40–3:49: does the ending ring out and stop cleanly, or stop too soon?** If too soon, lengthen B07 (`mlen` 28,
    up to 32) or the PEDAL note (88 = 22 beats).
12. **Spring amount (sends 0.08–0.6): a room like the reference's, or too wet?** If too wet, lower the PEDAL / BLOOM /
    AIR SEND (0.4 / 0.45 / 0.6). Do not change the global spring.

## 6. How LANTERN differs from the reference (originality on record)

**The key and mode differ.** The reference sits on a bright major chord. Its roots move by major thirds, a symmetric
cycle. LANTERN is in A aeolian / dorian, with a five-note A C D E G upper pool. Its own bass cycle (A F C G A D G) moves
by fourths, fifths and steps, with unequal durations (12 10 10 8 8 8 8 beats).

**The motif is my own.** It is an eight-note pentatonic figure (E A G D E C G A) over 23 half-beats, thinned by
probability, against a 29-step wooden answer and 20-beat swells. Nothing in it comes from the reference's upper voice.
I did not transcribe that voice.

**The rhythm is polymetric.** Tracks of 20, 23, 29 and 64 steps at two speeds run against each other, and probability
and A:B conditions change them from pass to pass. The reference uses one regular change every ~4.6 s.

**The form is an arch.** LANTERN rises in level and brightness to a peak at 2:00–3:00 and closes again in 3:49. The
reference keeps its level on a plateau or falling for 7.5 minutes, collapses, and ends with a noise coda. LANTERN has
no coda.

**The materials are different.** Nothing is sampled. The title, pattern and sound names are the instrument's own.

What LANTERN shares with the reference is general idiom: no beat, slow root changes under held tones, harmonic
swells, a spectrum that opens over minutes, late air, modest reverb.

## 7. What the engine could not do (worked around)

- **Song rows reset the polymeter.** Every master wrap restarts all tracks, so the coprime track lengths shift
  against each other only within one 35.6 s pass. Each row starts aligned again. Mitigation: different probabilities
  per row, and A:B conditions.
- **No slow parameter glide between song rows.** The kit lives in the pattern, so a row change jumps every sound
  parameter at once. Workaround: the arc is drawn with trigless lock trigs every second beat, and each pattern's ramps
  start where the last one ended. Lock values step every 1.1 s; the steps are 0.05–0.2 dB per harmonic, far under
  audibility. A lock trig replaces all of a track's locks, so `hold_lanes()` copies every lane in use onto every lock
  step.
- **No fade parameter.** Fades are LEVEL lock ramps, one step per beat. The mixer smooths each step over 4 ms; the
  steps are under 1 dB.
- **LFO or random into LPG opens the gate with no note held.** It is a bipolar route, and there is no
  note-gated modulation. FULL SAW therefore breathes through GATE LEVEL locks, not through MOD / RND → LPG.
- **The factory song reaches only fresh projects.** There is no "load factory project" command in the UI.
- **Stale docs.** `docs/OPERATOR-MANUAL.md` §4.8 (and the sound count near line 110) still describe the old 3-row song and "23 sounds to browse". I
  may not edit `docs/`. The integrator should update them: 7 rows B01–B07, 30 sounds.
