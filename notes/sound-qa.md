# SOUND QA – the factory sounds and the demo, voiced by measurement

Owner files: `firmware/red-panel/rp_factory.c`, `tests/native/test_factory.c`, `tools/render/` (render.c, build.sh, analyse.py,
try.sh), this note. Nothing else was edited. Nobody listened: every statement below is a number from an offline render
of the REAL modules (voice, mod, keys, osc, lpg, seq, edit, spring, comp) – the listening checklist at the end is what
the numbers cannot answer.

**Caveat:** `rp_osc.c` was being re-voiced by another agent while this was done (fold / FM loudness moved by up to
±4 dB between 18:58 and 19:04). The "after" numbers and the levels are against `rp_osc.c` as of 19:04 on 16 Dec.
After any further oscillator change, re-check with `python3 tools/render/analyse.py balance` and re-level with
`python3 tools/render/analyse.py autolevel apply` (it rewrites only RP_LEVEL in rp_factory.c, to the targets below).

## How to measure (tools/render/)

```
sh tools/render/build.sh                               # build/render/render, the real modules + the SDK's vd_* maths
python3 tools/render/analyse.py sounds [idx …]         # every sound: notes 48/60/72 x velocity 0.5/1.0 (+ 60/0.8, pressure, random)
python3 tools/render/analyse.py quick <idx> [notes]    # one line per note; with OVR="fold=0.3,wood=0.7" ROUTES="ENV:LPG:50,ENV:FM:80"
python3 tools/render/analyse.py trace <idx> [note vel hold total]   # level + spectral centroid every 2 .. 150 ms
python3 tools/render/analyse.py spec <idx> [note vel at_ms]         # harmonic levels 1..16 + off-harmonic peaks
python3 tools/render/analyse.py balance | autolevel [apply]         # levels in each sound's own register
python3 tools/render/analyse.py demo [seconds] [pattern] [fill_from] # the mix through spring + leveller (+ build/render/out/demo0.wav)
FX="4:0.45" python3 tools/render/analyse.py demo 36    # try other effect settings (enum rp_fx order)
python3 tools/render/analyse.py wavstats <audio.wav>   # a WAV from sdk/tools/wasmtest.mjs (the real firmware)
```
`render demo` copies main.c's audio path exactly (seq_run spans → keys_run spans → voices → spring(send) → leveller →
smoothed master → soft clip) and also renders each track alone (solo, dry). Confirmed against the real wasm:
`tests/scripts/play.json` through build/red-panel.wasm gives RMS -18.1 dBFS, L/R correlation 0.82 – the native
harness gives -17.9 / 0.83 for the same pattern.

Metrics: **peak** = max |L|,|R|; **RMS** = the loudest 300 ms (what a meter shows for one note); **T60** = from the
peak of a 10 ms moving RMS to -60 dB; **centroid** at +10 / +100 ms after the peak (20 ms Hann); **c(-20 dB)/c(peak)**
= brightness when the level has fallen 20 dB, relative to the brightness at the peak (< 0.5: the gate darkens much
faster than it gets quieter – the vactrol signature); **partials** = harmonics within 40 dB of the strongest line,
85 ms after the peak; **even−odd** = energy of even vs odd harmonics; **off-harmonic** = energy away from the
harmonic series (body modes, FM sidebands) re. the harmonic energy; **PRESSURE** = change in RMS and centroid with
pressure 1; **random spread** = spread of the attack centroid over four successive notes.

## Every sound, note 60, velocity 0.8, key held 0.2 s – before → after

(Note 60 is outside the register of some sounds: BONGO LO, LOG BASS, WOODBLOCK, CLAVE, KALIMBA – see the register
table below for the level that matters. For the slow-attack sounds – FOLD LEAD, BRASS, DRONE, HARM SWEEP, KRELL – the
"partials" column is taken just after the strike, before the envelope has opened the timbre; read their centroid.)

| # | sound | peak dBFS | RMS (300 ms) | T60 ms | centroid +10 / +100 ms, Hz | c(-20 dB) / c(peak) | partials | even−odd dB | off-harmonic dB | PRESSURE 0→1 | random spread |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | BONGO LO | -7.1 → -5.5 | -23.8 → -22.1 | 186 → 383 | 325/261 → 1445/357 | – → 0.11 | 5 → 12 | -12.6 → -16.5 | -18.5 → -11.7 | -2.1 dB / +706 Hz → -0.9 dB / +1175 Hz  | 0.5% → 44.8% |
| 1 | BONGO HI | -6.2 → -7.4 | -27.4 → -23.7 | 111 → 320 | 433/253 → 656/357 | – → 0.12 | 6 → 13 | -13.3 → -11.7 | -12.8 → -21.9 | -1.8 dB / +587 Hz → -0.3 dB / +1470 Hz  | 3.1% → 23.4% |
| 2 | WOODBLOCK | -5.7 → -7.9 | -32.6 → -29.3 | 54 → 198 | 537/264 → 359/261 | – → 0.78 | 5 → 9 | -13.4 → -26.5 | -13.2 → -17.2 | +0.0 dB / +0 Hz → +0.0 dB / +0 Hz  | 6.7% → 0.2% |
| 3 | LOG BASS | -8.8 → -8.6 | -20.7 → -19.2 | 256 → 432 | 701/677 → 306/304 | – → 0.85 | 17 → 11 | 9.0 → -20.6 | -32.5 → -29.6 | -2.6 dB / +1206 Hz → -2.1 dB / +348 Hz  | 26.4% → 28.1% |
| 4 | MARIMBA | -8.4 → -7.4 | -20.7 → -22.2 | 241 → 557 | 304/266 → 453/299 | – → 0.36 | 5 → 7 | -14.6 → -13.6 | -32.0 → -29.7 | -0.1 dB / +83 Hz → -0.3 dB / +334 Hz  | 19.2% → 2.4% |
| 5 | KALIMBA | -8.0 → -7.8 | -15.8 → -20.8 | 268 → 778 | 256/261 → 589/283 | – → 0.19 | 2 → 7 | -33.9 → -19.3 | -35.6 → -21.2 | -4.3 dB / +2810 Hz → +2.1 dB / +1142 Hz  | 0.0% → 3.6% |
| 6 | FOLD LEAD | -10.2 → -14.3 | -18.0 → -17.6 | 467 → 387 | 1148/1132 → 859/897 | – → 0.35 | 27 → 25 | 3.4 → 1.5 | -11.6 → -14.6 | -0.7 dB / +286 Hz → -0.8 dB / +533 Hz  | 5.6% → 4.4% |
| 7 | DRONE | -12.0 → -13.6 | -20.7 → -22.2 | 1432 → 1401 | 1555/1598 → 1385/1403 | – → 0.21 | 30 → 28 | -1.3 → -3.4 | -45.2 → -47.4 | -3.8 dB / +2339 Hz → +0.6 dB / +2868 Hz  | 11.7% → 58.0% |
| 8 | HARM SWEEP | -10.7 → -11.7 | -18.8 → -19.9 | 800 → 1152 | 1987/1520 → 1974/1612 | – → 0.24 | 4 → 8 | -4.8 → -1.7 | -44.0 → -44.1 | -3.6 dB / -245 Hz → -2.9 dB / -458 Hz  | 0.2% → 2.2% |
| 9 | BELL 148 | -8.3 → -11.6 | -15.3 → -21.0 | 1267 → 1044 | 3310/2552 → 2310/1306 | – → 0.15 | 35 → 23 | 3.9 → -2.9 | -1.7 → 7.7 | +1.7 dB / +1396 Hz → +1.6 dB / +1655 Hz  | 2.6% → 3.7% |
| 10 | CLAVE | -8.6 → -7.1 | -37.1 → -27.0 | 40 → 161 | 692/695 → 552/517 | – → 0.93 | 9 → 5 | -26.0 → -22.8 | -23.2 → -22.0 | +0.0 dB / +0 Hz → +0.0 dB / +0 Hz  | 0.0% → 0.2% |
| 11 | ZAP | -10.2 → -7.9 | -28.6 → -23.1 | 125 → 121 | 1869/250 → 2297/258 | – → 0.16 | 22 → 20 | -0.4 → -3.5 | 3.5 → 0.7 | +0.0 dB / +0 Hz → +0.0 dB / +0 Hz  | 0.7% → 2.5% |
| 12 | BRASS 259 | -10.6 → -13.0 | -19.1 → -18.2 | 163 → 153 | 624/266 → 253/265 | – → 1.04 | 9 → 2 | 0.9 → -30.6 | -26.4 → -30.5 | -1.8 dB / +1278 Hz → -1.7 dB / +1118 Hz  | 2.0% → 1.5% |
| 13 | SUB PLUCK | -6.8 → -10.2 | -14.1 → -14.6 | 267 → 438 | 180/129 → 147/140 | – → 0.87 | 4 → 8 | -31.2 → -23.1 | -48.8 → -45.6 | -2.1 dB / +480 Hz → -2.2 dB / +453 Hz  | 2.4% → 0.5% |
| 14 | KRELL BLIP | -9.8 → -7.4 | -21.1 → -17.7 | 257 → 331 | 813/384 → 294/298 | – → 0.94 | 8 → 2 | -12.8 → -39.7 | 2.8 → -11.6 | +0.0 dB / +0 Hz → +0.0 dB / +0 Hz  | 29.3% → 43.2% |
| 15 | UNCERTAIN | -12.1 → -7.3 | -30.3 → -21.6 | 243 → 263 | 1587/586 → 570/724 | – → 1.08 | 32 → 18 | 2.3 → -4.3 | 1.6 → -5.6 | +0.0 dB / +0 Hz → +0.0 dB / +0 Hz  | 27.2% → 33.0% |
| 16 | TABLA | -7.5 → -7.6 | -20.7 → -18.8 | 337 → 406 | 488/591 → 392/474 | – → 1.00 | 10 → 10 | -17.0 → -13.2 | -4.1 → -4.8 | +0.3 dB / +65 Hz → +0.4 dB / +59 Hz  | 1.4% → 3.9% |
| 17 | STEP HARM | -7.8 → -6.7 | -22.7 → -18.5 | 213 → 300 | 346/308 → 276/276 | – → 0.97 | 12 → 9 | -13.2 → -24.0 | -39.8 → -39.0 | +0.0 dB / +0 Hz → +0.0 dB / +0 Hz  | 58.0% → 59.1% |
| 18 | POSSUM | -9.6 → -12.1 | -18.3 → -18.5 | 334 → 291 | 442/301 → 286/636 | – → 0.85 | 40 → 38 | -0.7 → 2.0 | -2.0 → -1.9 | +0.9 dB / +103 Hz → +0.6 dB / +145 Hz  | 43.2% → 39.0% |

DC is below -59 dB re. peak on every sound (before: below -60), no sample at full scale, no NaN – before and after.

Levels in each sound's own register (velocity 0.8; the demo's notes): plucks by peak, sustained sounds by RMS.

| sound | register | peak dBFS (min … max) | RMS dBFS | target |
|---|---|---|---|---|
| BONGO LO | A2 D3 A3 | -7.1 (-7.2 … -6.9) | -22.1 | peak -7 |
| BONGO HI | A3 D4 E4 | -6.9 (-7.0 … -6.8) | -22.9 | peak -7 |
| WOODBLOCK | D5 G5 A5 | -6.1 (-6.7 … -5.5) | -26.5 | peak -6 |
| LOG BASS | C2 D2 A2 | -8.4 (-8.8 … -8.1) | -20.7 | peak -8.5 |
| MARIMBA | D4 A4 E5 | -7.5 (-8.6 … -6.7) | -21.5 | peak -7.5 |
| KALIMBA | D5 G5 C6 | -7.6 (-8.1 … -7.2) | -20.0 | peak -7.5 |
| FOLD LEAD | G3 D4 A4 | -14.1 (-14.3 … -13.8) | -17.6 | RMS -17.5 |
| DRONE | D2 D3 D4 | -13.4 (-13.9 … -12.9) | -22.1 | RMS -22 |
| HARM SWEEP | C3 C4 C5 | -11.6 (-11.7 … -11.5) | -19.8 | RMS -19.5 |
| BELL 148 | C4 C5 C6 | -11.0 (-11.6 … -10.6) | -20.1 | RMS -20 |
| CLAVE | D4 D5 D6 | -7.0 (-8.2 … -6.1) | -26.0 | peak -7 |
| ZAP | C3 C4 C5 | -7.5 (-8.7 … -5.8) | -22.9 | peak -7.5 |
| BRASS 259 | C3 C4 C5 | -13.1 (-13.6 … -12.9) | -18.5 | RMS -18.5 |
| SUB PLUCK | C2 C3 C4 | -10.1 (-10.5 … -9.6) | -14.7 | peak -10 |
| KRELL BLIP | C3 C4 C5 | -7.6 (-7.9 … -7.4) | -18.3 | peak -7.5 |
| UNCERTAIN | C3 C4 C5 | -7.5 (-7.8 … -7.3) | -22.0 | peak -7.5 |
| TABLA | C3 C4 C5 | -7.0 (-7.6 … -6.5) | -18.5 | peak -7 |
| STEP HARM | C3 C4 C5 | -7.4 (-7.8 … -6.7) | -19.6 | peak -7.5 |
| POSSUM | C2 C3 C4 | -11.9 (-12.1 … -11.7) | -18.5 | RMS -18.5 |

## What was wrong (the "before" column) and what changed

1. **The bongos were thumps, not bongos.** Centroid 325 Hz at the attack of a 261 Hz note: the source had almost
   nothing above the second harmonic, so the vactrol had nothing to take away – no "brightness falls faster than
   loudness", and T60 186 / 111 ms with an exponential-looking end (ENV → LPG at 100 with a 33 ms envelope dominated
   the gate). Now: a membrane recipe – sliders 1 .5 .35 .25 .15 .1 (.05), FM from the mod oscillator at the drum-head
   ratio 1:1.59 (HI: 1:2.14) and the folder, BOTH opened by the strike (ENV → FM 80 / 70, ENV → FOLD 35, a 50 – 70 ms
   envelope), WOOD 0.75 / 0.7, a small pitch drop (ENV → PITCH 4 – 5 %), COMBO gate, LPG DECAY 0.62 / 0.58, ENV → LPG
   only 50 so the vactrol's own hyperbolic release shapes the tail. Result: 1.3 – 2.5 kHz centroid at the strike,
   ~200 Hz by 20 – 30 ms while the level has dropped only 2 – 4 dB, then a soft tail to -60 dB at 380 / 320 ms.
   c(-20 dB)/c(peak) = 0.11 – 0.15.
2. **KALIMBA was an organ tone.** LOWPASS mode: flat level for 200 ms, attack measured at 184 ms, 2 partials. Now a
   tine: COMBO, LPG DECAY 0.82 (T60 ~600 – 780 ms), a 5.4-ratio FM clang that the envelope takes away within ~30 ms
   (centroid 5 kHz → 700 Hz), sine-like ring after it, WOOD 0.6 bright body.
3. **WOODBLOCK and CLAVE were clicks** (T60 54 / 40 ms, RMS -33 / -37 dBFS – inaudible in a mix). Now hollow odd
   harmonics + the 2.76 bar mode on the strike, WOOD 1.0 / 0.9 small bright body, resonant gate (0.6 / 0.55),
   T60 ~110 – 200 ms (woodblock) / 90 – 160 ms (clave).
4. **MARIMBA**: the tuned-bar recipe (1 + 4th harmonic + a hint of the 6th/8th), WOOD 0.8; the mallet now opens the
   scan window (ENV → SCAN 45) and a little FM / FOLD, so the attack is bright (1.9 kHz at D5) and falls to the
   fundamental + 4th within ~30 ms. LPG DECAY 0.72: T60 400 – 550 ms instead of 240.
5. **LOG BASS**: odd-leaning sliders (hollow log), WOOD 0.85 at the darkest body, ENV → FOLD 40 + ENV → FM 45 (1:1,
   harmonic) on the strike; T60 430 – 570 ms instead of 260. In a busy line the vactrol's memory makes the bass peak
   3 – 4 dB hotter than an isolated note: its target is set lower (-8.5 dBFS) for that reason.
6. **BELL 148** used ratio 1:3.5 – a half-integer ratio puts sidebands on the odd multiples of f/2, i.e. an octave-down
   pseudo-harmonic tone, not a bell. Now 1:2.76 (inharmonic), FM 0.25 + ENV → FM 40, a long slow vactrol (0.85).
   Off-harmonic energy +7.7 dB re. harmonic: properly clangorous.
7. **WOOD everywhere it belongs** ("rich woody harmonics"): 0.6 – 1.0 on bongos, blocks, bass, marimba, kalimba,
   tabla; 0.35 – 0.5 on the lead, drone, step harm, uncertain, krell; the wood saturator adds harmonics 6 – 16 at
   -35 … -70 dB that the sliders do not have.
8. **Levels**: the plucks spread from -12.1 to -5.7 dBFS peak and -37 to -16 dBFS RMS. Now plucks -8.4 … -6.1 dBFS
   peak in their register, sustained sounds -22 … -17.5 dBFS RMS (peaks -11 … -14). SUB PLUCK stays the loudest by RMS
   (-14.7; it is nearly a sine) with a peak of -10.
9. **Measurement finding, not a bug:** in COMBO the velocity moves the level only ~1.5 – 2.5 dB between 0.5 and 1.0
   (the vactrol level law saturates); velocity mostly moves brightness. LPG VEL is 0.8 – 0.85 on the plucks so ghost
   notes are at least darker.
10. **Measurement finding:** FM is squared (index = 8 fm²): ENV → FM amounts under ~50 are inaudible on a 50 ms
   envelope. The header of rp_factory.c lists this and the useful ratios / times for whoever edits sounds next.
11. Every sound keeps ENV → LPG ≥ 50 (test_voice.c requires it); on the plucks it is the strike, not the envelope,
   that plays the gate.

## The demo – A01 "POSSUM STRUT" (for the operator manual)

32 steps (two bars of 4/4 in 16ths), **108 bpm, swing 54 %**, D dorian (D E F G A B C), all eight tracks on the kit.
Every condition used was checked against `rp_cond_name()` (rp_seq.c's order is 1:2 2:2 | 1:3 2:3 3:3 | 1:4 … – the
old macro was right; test_factory.c now pins it: the lead's 2:2 and the bongo's 1:2 are read back by name).
Because the A:B counter counts loops of the 2-bar pattern, 2:2 means "bars 3 – 4 of every 4".

| track | sound | pan | what it plays |
|---|---|---|---|
| 1 | BONGO LO | L 32 | tresillo on D3 (steps 1, 4, 7 = D D A2), D on 11, a late ghost on 14 (50 %); bar 2 the same with C3 on 27, a 1:2 ghost on 30 and an A2 pickup on 32 (FILL). Ghosts +1 … +4/24 late. |
| 2 | BONGO HI | R 32 | the off-beats around it (A3 / D4 / C4), ghosts on 6, 10 (50 %), 22 played +4 … +5/24 late; accents on 8, 15, 24, 31 ring on a slower vactrol (**LPG DECAY locks 0.72 – 0.8**), the 3 and 19 hits are tighter (0.45); a 2:2 C4 on 26; on **FILL** a 1/32 retrig roll on step 32. |
| 3 | WOODBLOCK | R 52 | a **2-3 son clave** on D5 (steps 5, 9 | 17, 23, 29); a high A5 ghost on 12 (25 %) and on 32 (2:2). |
| 4 | LOG BASS | C | D2 D2 A2 F2 → slide into G2, a low C2 on 15 (75 %) | D2 D2 C3 A2 G2 → slide to F2 → slide to E2 (2:2). |
| 5 | MARIMBA | L 40 | a 22-note D minor pentatonic figure with the dorian B4 in bar 2; the **SCAN CENTER lock climbs** from 0.06 to 0.59 through each bar (the harmonic window opens as the bar goes on); D5 on 9 and 25 ring long (**LPG DECAY locks 0.82 / 0.85**); off-beats +3/24 late; 1:2 / 2:2 alternate the last two notes of bar 1, a 67 % note on 31, a FILL pickup on 32. |
| 6 | KALIMBA | R 44 | sparse high answers (A5 F5 C6 G5 D5 …), 50 % / 33 % / 1:2 / 2:2 notes, one brighter folded note (**FOLD lock 0.35** on step 24). |
| 7 | FOLD LEAD | C | silent in bars 1 – 2, then (2:2) D4 – F4 – A4 gliding (slides), C5 – A4 – G4 – F4 in bar 4; **FOLD locks 0.22 → 0.55 → 0.45 → 0.3** open and close the 259 across the phrase. |
| 8 | DRONE | C (+ MOD → PAN) | one D3 held for the whole pattern (length ∞), self-cycling swells with a random scan; a **trigless lock** on step 17 moves its harmonic window (SCAN CENTER 0.3 → 0.5) for bar 2. |

Counts: 85 trigs on 8 tracks + 1 trigless lock trig, 37 parameter locks, 27 conditional trigs (FILL, 25 – 75 %, 1:2, 2:2), 26 micro-timed trigs.
FILL (hold it) adds the bongo roll, the low-bongo and marimba pickups.

What was there before: 16 steps, the lead entering every other bar, the woodblock only on 5 and 13 (RMS -33 dBFS,
buried), a 12.9 dB per-track RMS spread.

**Not done (conflict with an existing test):** an A02 variation and a two-row song. `tests/native/test_voice.c`
(VOICE's file) requires patterns 2 – 64 to be the empty default, `RP.song_len == 0` and every `RP.fx[]` at its
default after `rp_factory_load`. A tested A02 "BACKBONE" (A01 with marimba only on the downbeats, no kalimba / lead,
woodblock only on the 3-side of the clave: RMS -20.6 dBFS, peak -2.4) and a song (A01 x2, A02 x1, loop) are easy to
add back once VOICE relaxes those three checks – the code was written and measured, then taken out.

## The mix (native render of main.c's path, 36 s, first second skipped; real wasm agrees)

| | before (old kit + 16-step demo) | after |
|---|---|---|
| integrated RMS | -18.1 dBFS | **-17.9 dBFS** (wasm play.json: -18.1) |
| peak before the soft clip | -2.6 dBFS | **-1.8 dBFS** (never reaches the 0.9 knee) |
| leveller gain reduction | mean 0.8 dB, 10 – 90 % 0.3 – 1.6, max 2.8 | **mean 1.0 dB, 10 – 90 % 0.4 – 1.8, max 3.4** |
| per-track RMS (dry, solo) | -33.2 … -20.3 (spread 12.9 dB) | **-28.1 … -20.0 (spread 8.1 dB)** |
| stereo | L/R correlation 0.86, side/mid -11.1 dB | **0.83, -10.2 dB** |
| spring send bus | -19.8 dBFS RMS | -20.7 dBFS RMS (return at MIX 0.5 ≈ -33 dBFS, ~20 dB under the dry mix) |
| 1-second RMS over 36 s | – | -20 … -17 dBFS (breathes with the 2-bar phrase, no drop-outs) |

Per track (after): BONGO LO -23.6, BONGO HI -22.0, WOODBLOCK -28.1, LOG BASS -20.0, MARIMBA -20.2, KALIMBA -22.6,
FOLD LEAD -21.0 (only half the time), DRONE -21.3 dBFS RMS. Centroids 160 Hz (bass) … 1.7 kHz (kalimba): the kit spans
the range without two tracks in the same place.

**Request to FX (rp_fx_params.c, not mine):** with the default PEAK REDUCTION 0.35 the leveller only touches the
demo (mean ~1 dB). PEAK RD **0.45** gives mean 2.5 – 3.0 dB, 10 – 90 % 1.4 – 4.4 dB, RMS -20.2 dBFS, peak -3.0 dBFS;
add GAIN 0.07 (+1.7 dB) for RMS -19.1 / peak -2.1. I could not set it in `rp_factory_load` because test_voice.c checks
that every `RP.fx[]` is at its default. Measured with `FX="4:0.45,5:0.07" python3 tools/render/analyse.py demo 36`.

## Tests

```
sh tests/native/run.sh tests/native/test_factory.c firmware/red-panel/rp_factory.c … (the full line is in the file's header)
sh tests/native/wasmcheck.sh firmware/red-panel/rp_factory.c                      # clean
```
test_factory.c (≈3100 checks, ~11 s with ASan): all names unique, ≤ 11 characters, all parameters in 0..1, all route
amounts in ±100, ENV → LPG on every sound, eight distinct kit sounds; every sound at note 60 / velocity 0.8 with a
0.2 s key: peak -18 … -4 dBFS, loudest 200 ms ≥ -32 dBFS, DC < -40 dB re. peak, nothing at full scale, no NaN; the
demo: trigs on ≥ 6 tracks, every step / lock / lane valid, the A:B conditions read back as "2:2" / "1:2" by name,
the FILL roll present, ≥ 6 conditions / ≥ 10 locks / ≥ 6 micro-timed trigs; the rendered demo (two passes through
seq + spring + leveller + master + soft clip): RMS -22 … -16 dBFS, peak before the clipper < -1 dBFS, mean gain
reduction 0.3 … 5 dB, per-track RMS spread ≤ 10 dB. test_voice.c (both builds) and test_mod.c still pass.
tools/test.sh picks test_factory.c up from its header.

## What still needs human ears (the listening checklist for the owner)

1. **The bongo strike.** 15 – 25 ms of FM (1:1.59 / 1:2.14) + folds at 1.3 – 2.5 kHz centroid, then the vactrol tail.
   Is it a skin slap or a metallic click? Knobs: ENV → FM (80 / 70), ENV DECAY (0.35 / 0.3), MOD RATE.
2. **The slow vactrol tail.** Bongos ring to -60 dB in ~380 / 320 ms, marimba 400 – 550, kalimba 600 – 780. Does the
   tail sound "long and soft" in the groove or does it smear the 16ths? (LPG DECAY on the kit sounds and the locks.)
3. **KALIMBA's clang** (FM 1:5.4 for ~30 ms): tine or glass? Try MOD RATE 0.70 – 0.77.
4. **Is the woodblock clave audible?** It is the quietest track (-28 dBFS RMS) by nature (a 150 ms sound); if it is
   lost, raise its LEVEL or LPG DECAY, not the others.
5. **The log bass on small speakers**: centroid ~160 Hz in the mix; the wood body + fold give it a knock – enough?
6. **Marimba SCAN CENTER locks**: heard as a phrase that brightens through the bar, or as random tone changes?
7. **The fold lead's entrance** in bars 3 – 4 (2:2) and its glides: in tune, musical, too loud/quiet (-21 dBFS RMS)?
8. **The drone's trigless SCAN lock on step 17**: a smooth change or an audible step/click?
9. **Velocity feel**: in COMBO, velocity 0.5 vs 1.0 is only ~2 dB louder (mostly darker). Are ghost notes ghostly
   enough? If not, it is a gate-law question for LPG (`COMBO_A`), not a factory one.
10. **Spring amount**: return ~20 dB under the dry mix at MIX 0.5 with sends 0.05 (bass) … 0.45 (drone, bell). Tasteful
    or too dry for a Buchla record?
11. **Leveller**: with the current default it barely works on the demo; listen to PEAK RD 0.45 (see the request above).
12. **Swing 54 % + late ghosts**: does it breathe or drag?
13. The rest of the pool (not in the demo): BELL 148 at 1:2.76, HARM SWEEP, KRELL BLIP, UNCERTAIN, STEP HARM, POSSUM –
    measured sane (level, DC, response to pressure / random), never auditioned.
