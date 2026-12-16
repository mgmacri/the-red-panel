# SOUND QA – the factory sounds, the demo and the song, voiced by measurement

Owner files: `firmware/red-panel/rp_factory.c`, `firmware/red-panel/rp_fx_params.c` (defaults only),
`tests/native/test_factory.c`, `tests/native/test_voice.c` (the factory/project checks named below), `tools/render/`
(render.c, build.sh, analyse.py, try.sh), this note. Nobody listened: every statement below is a number from an
offline render of the REAL modules (voice, mod, keys, osc, lpg, seq, edit, spring, comp) or from the real wasm
(sdk/tools/wasmtest.mjs) – the listening checklist at the end is what the numbers cannot answer.

Two passes. **Pass 1** (16 Dec, until 19:09) re-voiced the kit and wrote the 32-step demo. **Pass 2** (16 Dec, 19:25 –
20:10, this version) re-measured everything against the final oscillator, made velocity expressive, set the leveller's
defaults, and restored A02 + the song. Everything below is against `rp_osc.c` of 19:06 (flat-shouldered folder, wood
make-up 1.15) and `rp_voice.c` of 19:14.

## How to measure (tools/render/)

```
sh tools/render/build.sh                               # build/render/render, the real modules + the SDK's vd_* maths
python3 tools/render/analyse.py sounds [idx …]         # every sound: notes 48/60/72 x velocity 0.5/1.0 (+ 60/0.8, pressure, random)
python3 tools/render/analyse.py quick <idx> [notes]    # one line per note; with OVR="fold=0.3,wood=0.7" ROUTES="ENV:LPG:50,ENV:FM:80"
python3 tools/render/analyse.py trace <idx> [note vel hold total]   # level + spectral centroid every 2 .. 150 ms
python3 tools/render/analyse.py spec <idx> [note vel at_ms]         # harmonic levels 1..16 + off-harmonic peaks
python3 tools/render/analyse.py balance | autolevel [apply]         # levels in each sound's own register
python3 tools/render/analyse.py demo [seconds] [pattern] [fill_from] # the mix through spring + leveller (+ build/render/out/demo0.wav)
FX="4:0.45,8:0.8" python3 tools/render/analyse.py demo 36           # try other effect settings (enum rp_fx order)
SONG=1 python3 tools/render/analyse.py demo 26                      # the factory song instead of the pattern
python3 tools/render/analyse.py tour [out.wav]          # every sound, 3 notes at velocity 0.3 then 1.0 (the listening file)
python3 tools/render/analyse.py wavstats <audio.wav>   # a WAV from sdk/tools/wasmtest.mjs (the real firmware)
```
`render demo` copies main.c's audio path exactly (seq_run spans → keys_run spans → voices → spring(send) → leveller →
smoothed master → soft clip) and also renders each track alone (solo, dry).

Metrics: **peak** = max |L|,|R|; **RMS** = the loudest 300 ms (what a meter shows for one note); **T60** = from the
peak of a 10 ms moving RMS to -60 dB; **c(-20 dB)/c(peak)** = brightness when the level has fallen 20 dB, relative to
the brightness at the peak (< 0.5: the gate darkens much faster than it gets quieter – the vactrol signature);
**onset brightness** = spectral centroid of the first 30 ms from the key (independent of where the envelope peak falls);
**partials** = harmonics within 40 dB of the strongest line, 85 ms after the peak.

## 1. What the oscillator change moved: nothing measurable

`analyse.py balance` and `analyse.py sounds` against the final `rp_osc.c` gave **exactly** pass 1's numbers (every
peak, RMS, T60, centroid to the printed digit): pass 1's final table was already taken after the folder replacement
(rp_osc.c 19:06, sound-qa.md 19:09), so the caveat of pass 1 is closed. The levels below moved only because of the
velocity work (section 2) and were then re-levelled (`autolevel apply`; LOG BASS target -8.5 → -9.0 because LEVEL tops
out at 1.0).

**FOLD still sweeps mellow → rich** across the range each folded sound's routes reach (gate held open, FOLD set
statically, note in the sound's register; centroid in harmonics / partials within 40 dB / RMS):

| sound | FOLD range (base … base + ENV + PRESSURE) | centroid | partials | RMS |
|---|---|---|---|---|
| FOLD LEAD | 0.30 … 1.0 | 1.5 → 3.0 → 3.2 → 4.2 → 5.5 → 5.1 → 5.6 | 24 → 38 | -15.8 … -18.4 |
| BRASS 259 | 0.25 … 0.9 | 1.3 → 2.0 → 2.9 → 3.3 → 4.2 → 4.8 → 5.3 → 5.9 (monotonic) | 20 → 39 | -16.6 … -20.0 |
| POSSUM | 0.60 … 1.0 | 4.7 → 4.4 → 5.0 → 6.0 → 6.8 → 7.3 → 7.2 | 31 → 39 | -15.4 … -16.2 |
| ZAP | 0.45 … 0.95 | 3.1 → 3.3 → 5.1 → 5.3 → 5.1 → 5.1 → 7.2 → 7.4 | 28 → 34 | -10.4 … -11.8 |
| BONGO LO | 0.20 … 1.0 | 1.3 → 2.2 → 3.6 → 3.5 → 4.2 → 5.2 → 5.4 → 6.1 | 15 → 36 | -10.6 … -13.3 |
| LOG BASS | 0.15 … 0.85 | 1.4 → 1.7 → 3.3 → 4.6 → 5.4 → 5.3 → 6.2 → 7.7 | 13 → 39 | -10.2 … -14.0 |

The new folder rises in steps (it holds while the tone's peak lies on a shoulder): the small dips (≤ 0.5 harmonic,
≤ 9 %) are those plateaus, inside rp_osc.c's own tolerance. Note for the editor: with this folder, folding makes the
saw-like lead/brass slider sets 2 – 3 dB *quieter* (the shoulders sit at 0.77 of full scale) – the gate's level is
what the ear will follow.

## 2. Velocity

**Finding (pass 1: "velocity changes level by only ~2 dB").** Velocity reaches the sound only through `rp_voice.c`:
`vscale = 1 - LPG_VEL * (1 - vel)` scales the strike (the charge poured into the vactrol) and the ENV → LPG route. A
strike at velocity 1 is a charge of 1.0, on top of ENV → LPG: the vactrol sits at x ≈ 1.5 (its clamp), where the COMBO
level law `x² / (x² + 0.45²)` is flat – every velocity above ~0.5 came out the same (and the bongos were even a little
*darker* at velocity 1). Nothing in rp_voice.c needed changing: it also softens the strike by `5 ms / attack` when
ENV → LPG is patched and ENV ATTACK is longer than 5 ms. So, inside rp_factory.c's data:

- **LPG VEL 1.0** on every pluck (0.9 on FOLD LEAD / HARM SWEEP, 1.0 on POSSUM, 0.8 on BRASS);
- **ENV ATTACK 0.22 – 0.28** (5 – 10 ms) on the plucks: the strike is scaled to 0.5 – 0.75, the vactrol peaks at x ≈ 1
  instead of 1.5, in the steep part of the law; the cutoff (∝ x³) follows, so a soft hit is also darker;
- **ENV → LPG 50** where it was 60 – 100 (LOG BASS, ZAP, SUB PLUCK, KRELL, UNCERTAIN, TABLA, STEP HARM);
- the strike's brightness now follows the envelope's few-ms rise, so ENV → FM / FOLD went up a little: BONGO LO FM 0.2,
  ENV→FM 90, ENV→FOLD 45; BONGO HI FM 0.18, 85 / 45; WOODBLOCK ENV→FM 60; MARIMBA ENV→SCAN 55, ENV→FM 35, ENV→FOLD 20;
  CLAVE ENV→FM 45; TABLA FM 0.25, ENV→FM 45; LOG BASS H3 0.6, FOLD 0.15, ENV→FOLD 55, ENV→FM 55;
- SUB PLUCK went from LOWPASS to **COMBO** (LOWPASS's level law is flat above x = 0.03: no velocity at all), H2 0.35,
  FOLD 0.15, LPG DECAY 0.62 (T60 440 ms).

Result (velocity 0.3 → 1.0, mean over each sound's three register notes; brightness = attack centroid at +10 ms):

| sound | peak dB | RMS dB | brightness Hz | | sound | peak dB | RMS dB | brightness Hz |
|---|---|---|---|---|---|---|---|---|
| BONGO LO | **+9.1** | +10.2 | 753 → 1083 | | CLAVE | **+11.1** | +13.0 | 1351 → 1491 |
| BONGO HI | **+10.3** | +10.0 | 832 → 2241 | | ZAP | **+11.1** | +12.9 | 952 → 2824 |
| WOODBLOCK | **+10.5** | +9.8 | 752 → 1113 | | SUB PLUCK | **+9.0** | +9.7 | 228 → 226 |
| LOG BASS | **+9.0** | +9.5 | 434 → 386 | | KRELL BLIP | **+8.0** | +10.3 | 450 → 451 |
| MARIMBA | **+12.1** | +10.4 | 591 → 790 | | UNCERTAIN | **+10.8** | +11.9 | 537 → 843 |
| KALIMBA | **+12.1** | +11.2 | 807 → 1882 | | TABLA | **+8.6** | +9.9 | 778 → 931 |
| BELL 148 | **+10.6** | +13.0 | 1502 → 3784 | | STEP HARM | **+10.9** | +11.2 | 325 → 332 |
| FOLD LEAD | +3.9 | +6.3 | 984 → 998 | | HARM SWEEP | +5.8 | +6.9 | 2261 → 2275 |
| POSSUM | +5.4 | +8.7 | (pitch drop) | | BRASS 259 / DRONE | +0.5 / +0.3 | | LOWPASS gate: brightness only |

Before: +0 … +4 dB peak, no brightness change. The curve is steep at the bottom and flattens at the top (BONGO LO
0.3 / 0.5 / 0.8 / 1.0 → -16.4 / -10.9 / -7.7 / -7.3 dBFS): the COMBO law still bends over near x = 1; ghost notes are
now really ghostly, accents above ~0.8 differ by ~1 dB. Brightness does not rise on the near-sine sounds (LOG BASS,
SUB PLUCK, KRELL, STEP HARM): their spectrum sits far below even the darkest cutoff, so only their level answers.
BRASS and DRONE keep their LOWPASS gate (a swell, not a pluck).

## 3. Every sound, final (note 60, velocity 0.8, key held 0.2 s)

| # | sound | peak dBFS | RMS (300 ms) | T60 ms | c(-20 dB)/c(peak) | partials | | # | sound | peak dBFS | RMS | T60 ms | c(-20)/c(pk) | partials |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | BONGO LO | -6.3 | -22.3 | 387 | 0.22 | 16 | | 10 | CLAVE | -7.3 | -27.5 | 167 | 0.55 | 4 |
| 1 | BONGO HI | -5.7 | -23.4 | 311 | 0.28 | 12 | | 11 | ZAP | -7.4 | -25.1 | 118 | 0.10 | 18 |
| 2 | WOODBLOCK | -7.3 | -29.4 | 195 | 0.35 | 8 | | 12 | BRASS 259 | -12.9 | -18.3 | 153 | 1.04 | 2 |
| 3 | LOG BASS | -7.1 | -19.2 | 465 | 0.35 | 17 | | 13 | SUB PLUCK | -10.3 | -21.3 | 451 | 0.37 | 15 |
| 4 | MARIMBA | -7.9 | -22.8 | 550 | 0.25 | 7 | | 14 | KRELL BLIP | -7.6 | -18.8 | 319 | 0.50 | 3 |
| 5 | KALIMBA | -9.8 | -22.8 | 784 | 0.15 | 7 | | 15 | UNCERTAIN | -8.0 | -22.9 | 263 | 1.15 | 12 |
| 6 | FOLD LEAD | -14.6 | -17.9 | 393 | 0.35 | 25 | | 16 | TABLA | -7.2 | -20.2 | 398 | 0.36 | 19 |
| 7 | DRONE | -13.6 | -22.2 | 1401 | 0.21 | 28 | | 17 | STEP HARM | -7.1 | -19.5 | 289 | 0.95 | 8 |
| 8 | HARM SWEEP | -11.4 | -19.7 | 1141 | 0.24 | 8 | | 18 | POSSUM | -12.2 | -18.5 | 291 | 0.77 | 40 |
| 9 | BELL 148 | -10.7 | -21.2 | 1033 | 0.13 | 23 | | | | | | | | |

(Note 60 is outside the register of some sounds – the register table below is the level that matters.) The plucks'
"brightness falls faster than loudness" got *stronger* with the velocity work (LOG BASS 0.85 → 0.35, WOODBLOCK
0.78 → 0.35, MARIMBA 0.36 → 0.25, TABLA 1.0 → 0.36): a strike that does not saturate the vactrol lets the cutoff
fall with it. DC is below -59 dB re. peak on every sound, nothing at full scale, no NaN, at 48 / 60 / 72 x 0.5 / 0.8 /
1.0 (`analyse.py sounds`; test_factory.c checks it at note 60).

Levels in each sound's own register (velocity 0.8): plucks by peak, sustained sounds by RMS.

| sound | register | peak dBFS (min … max) | RMS dBFS | target | LEVEL |
|---|---|---|---|---|---|
| BONGO LO | A2 D3 A3 | -6.9 (-7.9 … -5.4) | -22.6 | peak -7 | 0.95 |
| BONGO HI | A3 D4 E4 | -6.7 (-7.0 … -6.3) | -23.7 | peak -7 | 0.88 |
| WOODBLOCK | D5 G5 A5 | -5.9 (-6.7 … -5.3) | -26.8 | peak -6 | 0.79 |
| LOG BASS | C2 D2 A2 | -9.0 (-9.1 … -8.9) | -20.6 | peak -9 | 0.95 |
| MARIMBA | D4 A4 E5 | -7.6 (-8.2 … -7.1) | -22.1 | peak -7.5 | 0.90 |
| KALIMBA | D5 G5 C6 | -7.6 (-7.9 … -7.4) | -21.8 | peak -7.5 | 0.81 |
| FOLD LEAD | G3 D4 A4 | -14.1 | -17.9 | RMS -17.5 | 0.65 |
| DRONE | D2 D3 D4 | -13.4 | -22.1 | RMS -22 | 0.53 |
| HARM SWEEP | C3 C4 C5 | -11.3 | -19.6 | RMS -19.5 | 0.66 |
| BELL 148 | C4 C5 C6 | -9.6 | -20.1 | RMS -20 | 0.72 |
| CLAVE | D4 D5 D6 | -6.9 | -26.4 | peak -7 | 0.85 |
| ZAP | C3 C4 C5 | -7.6 | -25.3 | peak -7.5 | 0.80 |
| BRASS 259 | C3 C4 C5 | -13.1 | -18.5 | RMS -18.5 | 0.62 |
| SUB PLUCK | C2 C3 C4 | -10.0 | -21.4 | peak -10 | 0.81 |
| KRELL BLIP | C3 C4 C5 | -7.6 | -19.4 | peak -7.5 | 0.92 |
| UNCERTAIN | C3 C4 C5 | -7.9 | -23.3 | peak -7.5 | 1.00 (at the top) |
| TABLA | C3 C4 C5 | -7.0 | -20.0 | peak -7 | 0.96 |
| STEP HARM | C3 C4 C5 | -7.6 | -20.6 | peak -7.5 | 0.96 |
| POSSUM | C2 C3 C4 | -11.9 | -18.5 | RMS -18.5 | 0.84 |

SUB PLUCK's RMS fell from -14.7 to -21.4 dBFS: it is a pluck now (COMBO gate), no longer a held LOWPASS tone.

## 4. The leveller's defaults (rp_fx_params.c)

The leveller now sits at **2 – 3 dB** on the demo: **PEAK RD 0.35 → 0.44**. Its make-up had to go to **MASTER
0.80 → 0.88 (+1.66 dB)**, not to GAIN: `tests/native/test_comp.c` pins "PEAK 0 → unity at the default GAIN", so GAIN
stays 0 dB. MASTER sits directly after the leveller in main.c, so the result is the same – except that the leveller's
detector does not see it (with GAIN the peaks were 0.6 dB lower; with MASTER the stacked downbeats of the demo reached
-0.8 dBFS, which is why two velocities and two micro-timings in the patterns changed, see section 5).

| A01, 36 s, native (first second skipped) | old defaults (0.35 / 0 dB / 0.80) | new defaults (0.44 / 0 dB / 0.88) |
|---|---|---|
| mix RMS | -18.4 dBFS | **-18.5 dBFS** |
| peak before the soft clip | -1.5 dBFS | **-1.4 dBFS** (never reaches the 0.9 knee) |
| gain reduction mean / median / 10 – 90 % / max | 0.8 / 0.6 / 0.3 – 1.5 / 3.5 dB | **2.5 / 2.4 / 1.3 – 3.8 / 5.9 dB** |
| A01 with FILL held from 20 s | – | RMS -18.5, peak -1.4 |
| A02 alone | – | RMS -20.3, peak -2.0, GR mean 1.3 dB |
| the song (22.2 s) | – | RMS -19.6, peak -2.4, GR mean 1.9 dB |

**The real wasm agrees** (`tools/build.sh check` PASSED; `tests/scripts/play.json` through build/red-panel.wasm, 1.5 –
8 s): RMS **-18.6 dBFS**, peak -2.5 dBFS, L/R correlation 0.82 (native: -18.5, 0.83). The listening renders below were
made the same way: A01 passes at -19.4 / -17.9 / -19.3 / -18.1 dBFS, the song's five passes at -19.4 / -17.9 / -20.7
(A02) / -19.0 / -18.1, no 250 ms window below -24.4 dBFS while it plays. test_comp.c and test_spring.c pass.

## 5. The demo and the song (for the operator manual)

**A01 "POSSUM STRUT"** – 32 steps (two bars of 4/4 in 16ths), **108 bpm, swing 54 %**, D dorian, all eight tracks.
Because the A:B counter counts loops of the 2-bar pattern, 2:2 means "bars 3 – 4 of every 4".

| track | sound | pan | what it plays |
|---|---|---|---|
| 1 | BONGO LO | L 32 | tresillo on D3 (steps 1, 4, 7 = D D A2), D on 11, a late ghost on 14 (50 %); bar 2 the same with C3 on 27, a 1:2 ghost on 30 and an A2 pickup on 32 (FILL). Ghosts +1 … +4/24 late. |
| 2 | BONGO HI | R 32 | the off-beats around it (A3 / D4 / C4), ghosts on 6, 10 (50 %), 22 played +4 … +5/24 late; accents on 8, 15, 24, 31 ring on a slower vactrol (**LPG DECAY locks 0.72 – 0.8**), the 3 and 19 hits are tighter (0.45); a 2:2 C4 on 26; on **FILL** a 1/32 retrig roll on step 32. |
| 3 | WOODBLOCK | R 52 | a **2-3 son clave** on D5 (steps 5, 9 \| 17, 23, 29); a high A5 ghost on 12 (25 %) and on 32 (2:2). |
| 4 | LOG BASS | C | D2 D2 A2 F2 → slide into G2, a low C2 on 15 (75 %) \| D2 D2 C3 A2 G2 → slide to F2 → slide to E2 (2:2). |
| 5 | MARIMBA | L 40 | a 22-note D minor pentatonic figure with the dorian B4 in bar 2; the **SCAN CENTER lock climbs** from 0.06 to 0.59 through each bar; D5 on 9 and 25 ring long (**LPG DECAY locks 0.82 / 0.85**); off-beats +3/24 late and the two downbeats (1, 17) +2/24 late (they lean back off the bass); 1:2 / 2:2 alternate the last two notes of bar 1, a 67 % note on 31, a FILL pickup on 32. |
| 6 | KALIMBA | R 44 | sparse high answers (A5 F5 C6 G5 D5 …), 50 % / 33 % / 1:2 / 2:2 notes, one brighter folded note (**FOLD lock 0.35** on step 24). |
| 7 | FOLD LEAD | C | silent in bars 1 – 2, then (2:2) D4 – F4 – A4 gliding (slides), C5 – A4 – G4 – F4 in bar 4; **FOLD locks 0.22 → 0.55 → 0.45 → 0.3** open and close the folder across the phrase. |
| 8 | DRONE | C (+ MOD → PAN) | one D3 held for the whole pattern (length ∞), self-cycling swells with a random scan; a **trigless lock** on step 17 moves its harmonic window (SCAN CENTER 0.3 → 0.5) for bar 2. |

85 trigs on 8 tracks + 1 trigless lock step, 37 parameter locks, 27 conditional trigs (FILL, 25 – 75 %, 1:2, 2:2),
28 micro-timed trigs. FILL (hold it) adds the bongo roll and the low-bongo and marimba pickups. Pass 2 changed only
velocities on bar 2's downbeat (woodblock 96, bass 108, marimba 90 → 84, its 2:2 grace note 78 → 66, marimba step 1
104 → 96) and the marimba downbeats' micro timing – the stacked downbeat reached -0.8 dBFS before the clipper.

**A02 "BACKBONE"** – the breakdown: same tempo, swing, key and kit, 36 trigs on 7 tracks (A01: 85 on 8), 30 locks.

| track | sound | what it plays |
|---|---|---|
| 1 | BONGO LO | only the tresillo's downbeats: D3 on 1 and 17, A2 on 7 and 23, a 50 % C3 on 27, a late 1:2 ghost on 30. |
| 2 | BONGO HI | four accents (D4 on 8, 15, 24, E4 on 31) that ring on slow vactrol locks (**LPG DECAY 0.7 – 0.86**), a 33 % ghost on 12. |
| 3 | WOODBLOCK | only the 3-side of the clave (17, 23, 29), a 25 % high ghost on 5. |
| 4 | LOG BASS | long notes: D2 (10/4 steps) on 1, A2 on 8, slide up to G2 on 11 \| D2 on 17, F2 on 23, slide down to E2 on 25 (2:2), C2 on 29. |
| 5 | MARIMBA | a slow arpeggio D4 A4 C5 E5 B4 \| A4 F4 G4 D5 C5 (67 %) A4 (1:2); the **SCAN CENTER locks fall** 0.58 → 0.2 through each bar (the window closes – A01's opens); E5 and D5 ring on **LPG DECAY 0.88 / 0.9**; bar 2 on a darker body (**WOOD TONE locks 0.45**). |
| 6 | KALIMBA | two notes: A5 on 13 (50 %), D6 on 28 ringing long (LPG DECAY lock 0.9). |
| 7 | FOLD LEAD | silent. |
| 8 | DRONE | the same D3; window higher (SCAN CENTER 0.4 → 0.55) and its **folder opening in bar 2** (trigless FOLD lock 0.15 → 0.4 on step 17). |

**The song** (RP.song, 3 rows, `song_loop` 0; **RP.song_mode stays OFF**: PLAY loops A01, the SONG page's switch runs it):

| row | pattern | repeats | mutes | | time from PLAY |
|---|---|---|---|---|---|
| 1 | A01 | 2 | – | the lead enters in the second pass | 0 – 8.9 s |
| 2 | A02 | 1 | WOODBLOCK, KALIMBA | the breakdown: bongos, bass, marimba, drone | 8.9 – 13.3 s |
| 3 | A01 | 2 | – (END) | back in, the lead in the second pass; the song stops | 13.3 – 22.2 s |

## 6. The mix per track (dry, solo, native; RMS dBFS)

> **Correction 2026-12-16** (polish pass, notes/polish.md item 7): section 5 and rp_factory.c called DRONE's swells
> "self-cycling", but its E.MODE was 0.5 = SUSTAINED (one swell, then held). It is now **E.MODE 1.0 = CYCLE**: while the
> note is held (the demo's step has LEN ∞) the envelope restarts at the end of each decay – a swell about every 2 s,
> down to silence between them; the cycle is tied to the gate (rp_mod.c), so STOP / note-off still silence it. Re-measured
> with tools/render (same method as the table, first second skipped): DRONE alone A01 **-21.4 → -23.8**, A02
> **-20.9 → -23.5** dBFS RMS; the mix A01 -18.6 → -18.7, A02 -20.2 → -20.9. test_factory: demo mix -19.1 dBFS, song
> -19.7 dBFS, quietest 250 ms -24.4 dBFS – inside the windows, PASS. The DRONE figures in the table below are the
> SUSTAINED ones.

| | BONGO LO | BONGO HI | WOODBLOCK | LOG BASS | MARIMBA | KALIMBA | FOLD LEAD | DRONE |
|---|---|---|---|---|---|---|---|---|
| A01 | -24.2 | -23.5 | -28.8 | -20.2 | -21.1 | -25.0 | -21.5 (half the time) | -21.3 |
| A02 | -27.0 | -24.5 | -31.3 | -23.1 | -24.5 | -33.7 | – | -20.8 |

A01 spread 8.6 dB (pass 1: 8.1): the kalimba lost ~2.5 dB because its notes are played softly (vel 66 – 88) and
velocity now means something. Stereo: L/R correlation 0.83, side/mid -10.2 dB; spring send -21.4 dBFS RMS.

## 7. Tests

```
sh tests/native/run.sh tests/native/test_factory.c firmware/red-panel/rp_factory.c … (the full line is in the file's header)
sh tests/native/wasmcheck.sh firmware/red-panel/rp_factory.c firmware/red-panel/rp_fx_params.c       # clean
```
test_factory.c (3571 checks, ~12 s with ASan), new in pass 2: **velocity** – the six kit plucks move 7 … 14 dB in
peak from velocity 0.3 to 1.0 in their register, and all but LOG BASS are brighter at 1.0; **A02** – used, named,
trigs on ≥ 3 tracks, < 2/3 of A01's trigs, A01's tempo and kit, every step / lock / lane valid; **the song** – song
mode off, ≥ 2 rows, every row on a used pattern with 1 … 64 repeats, A01 and A02 both in it, an end; **the song
rendered** (seq + spring + leveller + master + soft clip, song mode on): it plays A01 and A02, stops at its END
(22.2 s ± 0.5), no 250 ms window under -40 dBFS while it plays (quietest -23 dBFS), peak before the clipper < -1 dBFS
(-2.4), RMS -23 … -16 (-19.4); the demo's mean gain reduction window is now 1.5 … 4 dB (2.2).
test_voice.c: the three project checks were relaxed as agreed – patterns 2 – 64 no longer have to be empty (every
pattern must be valid; A01 and A02 must be used and named), the song may have rows (each must be valid and on a used
pattern; song mode off), the effects must be valid (0..1), no longer at their defaults. Both documented builds pass.
test_mod, test_comp, test_spring, test_store pass. test_store links a stub factory, so the round trip of the real
factory project (A02, the song, PEAK RD 0.44, MASTER 0.88) was checked separately against rp_store.c: identical after
save → clear → load. `sh tools/test.sh`: **ALL PASSED (26 checks)** – 14 native tests, the wasm32 check, `build.sh check`
(PASSED), 10 scripts (a first run had test_uiseq hang while the UI agent was editing it; the re-run passed).

## 8. Listening files (build/listen/, 48 kHz, 16-bit)

| file | how | length | what |
|---|---|---|---|
| `demo-a01.wav` | the real wasm (PLAY at 0.2 s, STOP after 4 passes) | 20.6 s, stereo | A01 four times: passes start at 0.2 / 4.6 / 9.1 / 13.5 s; the lead plays in passes 2 and 4 |
| `song.wav` | the real wasm, a saved project with song mode ON | 25.4 s, stereo | the song once (rows at 0.2 / 9.1 / 13.5 s), stops at 22.4 s |
| `sounds-tour.wav` | the native renderer, dry voice, mono | 67.7 s | each sound: its 3 register notes at velocity 0.3, then at 1.0 |

Tour start times: BONGO LO 0.0, BONGO HI 3.1, WOODBLOCK 6.2, LOG BASS 9.4, MARIMBA 12.5, KALIMBA 15.6, FOLD LEAD 18.7,
DRONE 23.5, HARM SWEEP 28.3, BELL 148 33.1, CLAVE 36.2, ZAP 39.4, BRASS 259 42.5, SUB PLUCK 47.3, KRELL BLIP 50.4,
UNCERTAIN 53.5, TABLA 56.6, STEP HARM 59.8, POSSUM 62.9 s (the loud half starts 1.3 s later; 2.1 s for the sustained
sounds).

## 9. The owner's listening checklist (yes / no, in this order)

1. `sounds-tour.wav` 0 – 6 s: do the **bongos** sound like skin (a slap, then a soft ring), not like a metallic click?
2. `sounds-tour.wav` 0 – 19 s: in each group, are the three **soft notes clearly quieter and darker** than the three
   loud ones – without the soft ones disappearing?
3. `sounds-tour.wav` 0 – 19 s: does the **strike still feel immediate** (the attack is now 5 – 10 ms so velocity works)?
   If no: the plucks' ENV ATTACK (0.22 – 0.28) is the knob – shorter = snappier but less velocity range.
4. `sounds-tour.wav` 15.6 s: **KALIMBA** – a tine, or glass?
5. `sounds-tour.wav` 18.7 s and 42.5 s: do **FOLD LEAD** and **BRASS** open from mellow to rich as the note goes on (the new
   squarer folder)?
6. `sounds-tour.wav` 47.3 s: **SUB PLUCK** is now a COMBO pluck – still a sub you would use?
7. `demo-a01.wav` 0.2 – 9 s: does the groove **breathe** (swing 54 %, late ghosts) rather than drag?
8. `demo-a01.wav` 2.4 s (bar 2's downbeat): does the downbeat still land, with the marimba leaning back ~9 ms?
9. `demo-a01.wav` 4.6 s: is the **lead's entrance** in tune and at a good level?
10. `demo-a01.wav` whole: is the **woodblock clave** audible (quietest track, -28.8 dBFS RMS)?
11. `demo-a01.wav` whole: does the **leveller** (2 – 3 dB) sound glued, or do you hear it pump on the downbeats?
12. `song.wav` 9.1 s: does the **breakdown** feel like a breakdown (thinner, darker, the marimba window closing)?
13. `song.wav` 13.5 s: does the return to A01 feel like a lift, without a jump in level?
14. `song.wav` 22.4 s: is the **end** an acceptable stop (the tails ring out), or should the song loop?
15. `song.wav` 11.3 s (A02 bar 2): the drone's folder opening via a trigless lock – smooth, no click?
16. Spring amount (~20 dB under the dry mix, sends 0.05 – 0.45): tasteful, or too dry for a Buchla record?

Not auditioned and only measured: BELL 148, HARM SWEEP, KRELL BLIP, UNCERTAIN, STEP HARM, POSSUM beyond the tour.
