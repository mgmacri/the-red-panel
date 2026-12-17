# Acid tuning: MOTM ACID and A04 against the measured reference

Traceability: SRS OI-01 (the gate against the owner's reference video), notes/acid.md (the first pass), and
notes/reference-analysis.md (the TARGETS table, which is the specification here). Everything below was measured, not
listened to. The scorer is `score.py` in the session scratchpad's `ref/` folder (it is not in the tree). Its step is
forced to 156.45 ms. It was used as it is: I made no change to score.py.

Tools:
* `tools/render/motm.py` has these commands: `golden`/`cmpgolden`, `render`, `score`, `steps`, `excerpt`, `probe` and
  `listen`.
* `tools/render/motm_knobs.py` holds the knob positions for each excerpt.
* `tools/render/render.c` gained `SND=`, `AUTO=` (the key `env_lpg` is the ENV -> LPG amount), `GLOW=` and `NOSOLO`.
* `tools/render/build.sh` accepts `XCFLAGS` for grid builds.

## 1. Baseline (ACID 292 in the A04 loop, before any change)

| quantity | ref-open | ours | ref-tail | ours | ref-dark | ours |
|---|---|---|---|---|---|---|
| Q (scorer fit) | 4.76 | 4.00 | 5.66 | 4.00 | – | – |
| roll-off 2–8 fc, dB/oct | −16.6 | −13.7 | −18.0 | −12.8 | – | – |
| H1 dB per octave of fc (level follows gate?) | 0.14 | **5.0** | 0.38 | **5.0** | 5.45 | 5.0 |
| harmonics k2–24 rms diff | – | 10.6 dB | – | 9.7 dB | – | – |
| cutoff decay, oct/s | −24.4 | −21.2 | −23.0 | −21.0 | – | – |
| per-step max / rest median, Hz | 2877 / 1812 | 1142 / 404 | | | 135 / 113 | 1110 / 404 |
| LTAS rms diff 40 Hz–12 kHz | – | 3.8 dB | – | 3.6 dB | – | 29.9 dB |

There were three gaps:
* The level followed the gate, because COMBO's law applies in LOWPASS above RESO 0.6.
* The 8-slider source with the folder was 10 dB off in its harmonic profile.
* The dark setting could not be reached at all: the rests sat at 400 Hz and the gate could not close.

## 2. Changes, each with the measurement behind it

### Gate (firmware/red-panel/rp_lpg.c)

1. **Level law starts at RESO 0.72**, not 0.6 (`LP_RES_R0`). Q 4.8 as the scorer fits it needs RESO 0.70 in our
   model: 0.61 fitted 3.36, 0.66 fitted 4.0/4.76 and 0.70 fitted 4.76/4.76. At 0.70 with the old law, H1 moved
   +1.5 dB/oct against the reference's +0.14. With the law at 0.72 it is 0.02–0.05 dB/oct.
   * The fix for very high resonance is kept: RESO 0.9 is still the full law.
   * Accents stay meaningful (test_factory: ACID 292 accent +6..+8 dB; RESO 0.9 strike 0.25→0.6 = +9.3 dB).
2. **A skirt pole at 2.5 × fc in LOWPASS.** The reference's roll-off from 2 to 8 × fc is −16..−18 dB/oct in every
   cutoff band (150 Hz to 6 kHz). A bare 2-pole measures −13 by the same method.
   * Tried at 2 × fc: −16.3..−16.9, but DRONE moved 0.52 dB.
   * Chosen, 2.5 × fc: −15.8..−16.7, with DRONE and BRASS within 0.5 dB / 5 %.
   * Q fits are unchanged.
   * It crossfades with the mode and is clamped to ±2. Without the clamp the bilinear pole near Nyquist overshot
     to 2.04 in the torture test.
3. **Acid cutoff law.** Between RESO 0.6 and 0.7, LOWPASS's linear cutoff term goes from 1500·x to 1000·x. This is
   needed because the cutoff ∝ x at low light made the closing in the bass about −7 oct/s, so the dark setting could
   not gate.
   * With LP_F1 1500, the dark gate depth (ON peak to OFF minimum) was 6–10 dB. At 1000 it is 15–21 dB; the
     reference is 21.6.
   * A global change would have moved DRONE and BRASS by 0.6–0.8 dB, so it is tied to the acid RESO range.
4. **Creep on the turn-on**, for all sounds. A share κ of a rise in cv arrives with a 50–60 ms time constant.
   * κ = 0.15 up to DECAY 0.46, then rises along a smoothstep to 0.30 at DECAY ≥ 0.50. "A slower cell creeps more."
   * κ 0.3 for every sound would have moved FOLD LEAD by −1.0 dB and BRASS by −0.75 dB. Both sit at DECAY ≤ 0.45.
   * Probe (2 kHz gate) attack, in octaves re final at 12/20/30/50/75/100/150 ms:
     * ours: −1.13 / −0.94 / −0.75 / −0.48 / −0.28 / −0.16 / −0.06
     * reference: −1.13 / −0.87 / −0.59 / −0.37 / −0.19 / −0.17 / −0.08
     * rms 0.08 oct, against 0.22 before.

### Oscillator (firmware/red-panel/rp_osc.c)

5. **SERIES: true additive extension partials.** Harmonics 9..512 continue the sliders' series as 1/k: the odd ones
   from H7's amplitude, the even ones from H8's.
   * The partials live in 6 nested shared tables (N = 16·2^j, odd and even, 2048 samples, exact sines). They are
     built at init (no heap) and read at the master phase with a Catmull-Rom cubic.
   * The voice uses the largest table whose top partial is ≤ 0.40 fs and fades in the next one up to 0.47 fs, the
     same band-limit as the sliders.
   * TILT darker takes the extension down by 4 more tilt steps.
   * The extension is part of the loudness normaliser (`XT_PK` 2.0: all sliders up peaks at 1.05).
   * Measured:
     * partials 9..200 at F#1 follow 1/k within 0.03 dB;
     * energy off the harmonic lines ≤ −80.6 dB from 233 Hz to 7 kHz;
     * above 0.47 fs: −132 dB;
     * a 6-octave glide has no step bigger than the static waveform's.
   * Harmonic profile k2–24 against the reference: 10.6 dB before, 1.2 dB now.
6. **The +4–5 dB fundamental** is in MOTM's sliders: 1.0 0.509 0.3925 0.2823 0.25 0.2074 0.1993 0.1824. In dB re H1
   that is −10.1 −13.7 −18.1 −19.7 −22.3 −22.7 −23.8 (the reference: −10.4 −14.0 −18.5 −20.7 −23.1 −23.1 −24.0).

### Voice (firmware/red-panel/rp_voice.c)

7. **The gate depth is one knob.** Below the factory's +50, the ENV → LPG amount also scales the strike (amount × 0.02).
   Amount 0 with the route ON strikes nothing. Without this, a full strike flashed MOTM's gate to 6 kHz on every step
   (attack error 2.65 oct). No factory sound uses less than +50 except MOTM ACID, so the others are untouched.

## 3. What was added, and the plumbing edits (complete list)

* `rp.h`:
  * appended `RP_SERIES` at the end of `enum rp_param` (now 49);
  * appended `float series;` at the end of `rp_osc_in`.
* `rp_params.c`: appended `{ "series", "Series", "SERIES", 0.0f, 0, 0, O, 0, 0 }`. Default 0 = off, so every
  existing sound, pattern and file is unchanged.
* `rp_store.c`: **no change needed**. Older files without the param keep the default (appended params are already
  tolerated, see the loader near line 251).
* `rp_voice.c`:
  * `oi.series = p[RP_SERIES]`;
  * the strike rule (item 7).
* `rp_seq.c`: no change. Trigless lock trigs already move pitch without striking (section 5).
* `rp_factory.c` (appended only):
  * sound 22 "MOTM ACID";
  * pattern A04 "MOTM" (`motm()`, pattern index 3).

**For a UI agent:**
* SERIES has no control yet. Add it to the OSC group, e.g. the HARM page next to TILT, as an ON/OFF or 0..1 knob
  ("SERIES"/"1/k beyond 8"), and give it a DAW-map slot if you wish.
* Nothing else is needed. The sweep knob is the existing MATRIX ENV → LPG amount.

## 4. MOTM ACID (sound 22) and A04 "MOTM"

**Sound.**
* SAW-like sliders as above, SERIES 1, FOLD 0, WOOD 0, FINE −25 c (0.375).
* LOWPASS, GATE LEVEL 0, DECAY 0.56, RESO 0.70, LPG VEL 0.
* ENV ATK ~15 ms (0.375), ENV DEC 0, ENV MODE gate-held.
* Routes: ENV → LPG +32 (THE SWEEP KNOB), PRESSURE → LPG +40 (the hand opens it further).
* The second knob, the GATE page's DECAY, moves the release.

**Pattern A04** (bpm 95.9 stored; turn on F5 BPM/PAT to hear it at its own tempo, the same caveat as A03).
* T1 carries trigs only on the reference's gate ON steps, with lengths 1/1/2/3/1/2 steps. That gives the gate
  1010110111010110.
* Every step has a TUNE lock, so the pitch steps every 16th: F#1 C3 F#1 F#2 C2 F#2 F#2 D#1. The non-gate steps are
  trigless lock trigs, which change the pitch without striking or retriggering. TUNE is added after portamento, so
  the jumps are instant.
* The voice never goes quiet except through the filter: GATE LEVEL 0 and the cutoff falling below the fundamental.
* T2 (BONGO LO, quarters) and T3 (woodblock hat) are on the FILL condition only: hold FILL for the reference's drum
  section. The default is the bass alone.
* Tuning: FINE is per sound, so the −25 c is in MOTM ACID itself.

**Playing the sweep.** Open the MATRIX page and turn ENV → LPG:
* about 8–14: dark and gated. The peaks sit near the fundamental, the rests fall through it and the gate closes
  15–20 dB.
* 32: mid. The gate opens to ~2 kHz and the rests are ~160 Hz.
* 45–55: bright, 5–9 kHz.
* 70 and up: wide open, 15 kHz.

Calibration (open excerpt, median ON-step peak), amount → Hz: 12 → 214, 16 → 381, 20 → 641, 25 → 1078, 30 → 1711,
36 → 2715, 42 → 4068, 48 → 5431, 55 → 6842, 70 → 15360. One knob therefore covers the reference's ~80 Hz (gated) to
11–12 kHz hand sweep. PRESSURE adds to it.

## 5. Final scores

Knob positions are in `tools/render/motm_knobs.py`:
* open and tail follow the reference's own per-step peaks through the calibration (open 29–59, tail 12–42);
* dark ramps 14 → 8 over the 8 s.

All renders are dry, mono and loudness-matched.

| quantity (target) | ref-open | ours | ref-tail | ours | ref-dark | ours |
|---|---|---|---|---|---|---|
| Q median (±0.35 oct) | 4.76 | **4.76** | 5.66 | 4.76 (−0.25 oct) | – | (unfit) |
| boost dB (±2.5) | 13.5 | 13.5 | 15.1 | 13.5 | – | – |
| roll-off dB/oct (±3) | −16.6 | **−16.7** | −18.0 | −15.8 | −14.8 | −15.2 |
| H1 dB/oct of fc (≤1) | 0.14 | **0.02** | 0.38 | 0.00 | 5.45 | −0.5 |
| H1 spread dB (≤3) | 1.1 | 0.5 | 1.7 | 0.7 | | |
| cutoff decay oct/s (±0.5 oct) | −24.4 | −28.2 (+0.21 oct) | −23.0 | −19.7 (−0.22) | | |
| per-step max median Hz | 2877 | 2796 | 641 | 641 | 135 | 214 |
| per-step min median Hz | 1812 | 1663 | 339 | 320 | 113 | 170 |
| cutoff p95 / p99 Hz | 9133 / 10252 | 6842 / 8826 | 4068 / 8068 | 3048 / 6295 | | |
| harmonics k2–24 rms (≤2 dB) | | **1.2 dB** | | 1.3 dB | | |
| crest dB (±2) | 7.8 | 9.5 | 8.7 | 9.5 | 11.9 | 7.7 |
| **LTAS rms 40 Hz–12 kHz (≤4 dB)** | | **1.6 dB** (was 3.8) | | **3.0 dB** (was 3.6) | | **6.9 dB** (was 29.9) |

Release and attack, measured with the probe on a 2 kHz gate:
* decay −1.10 oct at 20 ms (reference −1.29); slope rms error 0.16 oct;
* test_lpg measures −29 oct/s from 2 kHz;
* attack rms error 0.08 oct.

Dark gating: ON peak to OFF minimum is 15 dB, against the reference's 21.6.

## 6. What still differs, and why

* **The dark section.**
  * Our gate closes 15–20 dB on rests where the reference closes 20–35 dB.
  * The reference's ON steps swell by 9 dB over 150–180 ms; ours swell by 3–4 dB.
  * The scorer finds no "closed within one step by 20 dB" events in ours, so the amplitude-decay rows are empty.
  * There is a trade-off. A faster release in the bass (DECAY 0.5) deepens the gating (21 dB) but makes the
    mid-range release −29 oct/s against −24. I matched the mid range.
  * A fix would need a release whose low-light tail is faster than the high-light one, which the hyperbolic vactrol
    model does not have. Left for a later pass.
* **Tail Q 4.76 against 5.66.** That is one quantisation step of the scorer's fit. RESO 0.75 fits 5.66 but brings
  back the level law. Q 4.8 is the TARGETS value, so 0.70 stays.
* **Open p95/p99 cutoffs** are 0.4 oct low. Our hand curve uses one point per ON step, while the reference's hand
  overshoots within steps. The knob reaches 15 kHz.
* **The attack in sequence context:** −1.78 oct at 20 ms against −0.94. This is the 15 ms linear ENV attack plus the
  reduced strike. The isolated probe matches (0.08 oct rms).

## 7. Regression

Measured with `motm.py cmpgolden` against the pre-change snapshot: 182 renders = 23 sounds × 4 notes × 2 velocities,
plus A01/A02/A03 dry and mixed.
* The 19 original sounds: 128 of 152 renders bit-identical. The rest move at most 0.49 dB peak/RMS and 2.9 %
  centroid (POSSUM, BRASS, FOLD LEAD, DRONE, HARM SWEEP).
* A01 and A02 are bit-identical.
* Sounds 19–21 moved, because the acid law and the skirt darken LOWPASS at RESO ≥ 0.6:
  * ACID 292: up to +0.62 dB peak and −11 % centroid;
  * ACID SLOW: up to −0.9 dB rms and −9 % centroid;
  * ACID COMBO only through the creep (≤ 0.3 dB).
  * They were not retuned. Their test_factory checks still pass: accents +5..+8 dB, ACID 292's peak sweeps
    3.7 octaves.
* A03 mix moved −0.67 dB peak and +0.17 dB RMS; its checks pass.
* `sh tools/test.sh`: ALL PASSED. `sh tools/build.sh check`: PASSED (vibe-check CPU mean 3.1 %, peak 39 % of a
  128-frame block).
* Native timing of a 60 s note: SERIES adds ~10 ns/sample/voice. MOTM ACID with SERIES costs 0.24 s per minute,
  against ACID 292 with the folder at 0.31 s.

Tests added:
* test_osc `test_series`: off is clean, 1/k fidelity, TILT, aliasing, above Nyquist, peak bound, glide.
* test_lpg `test_motm`: peak +15 dB, no self-oscillation, skirt −18.7 dB/oct, fundamental flat within 0.15 dB over
  cv 0.12..0.62, release from 2 kHz.
* test_lpg attack: a cv step now asks for 70 % within 5 ms and 90 % within 12 ms (the creep).
* test_factory: the RESO 0.70 pure-filter check, MOTM ACID's settings, A04's gate, pitch loop and FILL-only drums,
  and A04 playing.
* test_voice: MOTM's sweep amount is allowed below 50.

## 8. Listening files (build/listen/, 48 kHz 16-bit)

* motm-ab-dark.wav, motm-ab-open.wav, motm-ab-tail.wav: the reference excerpt, 0.5 s silence, then ours (dry, mono,
  loudness-matched, the knob positions above).
* motm-sweep.wav: A04 with ENV → LPG moved 8 → 70 → 8 over 40 s (default effects, mono).
* motm-a04.wav: A04 as the instrument plays it (default effects, stereo, 24 s).

## 9. Dark-section pass

Traceability: SRS OI-01 and §6 above. The target was to close the dark / gated range (224–231.5 s) and the
in-sequence attack without losing what already matched. All of it was done by measurement:
`tools/render/motm.py excerpt|listen|cmpgolden`, plus the dark gating metrics below. Those metrics are an 11 ms RMS
on the 16-step grid:
* rests after a gate: the depth, and the time to −20 dB;
* gates after a rest: the swell, the maximum over the gate minus the level 10 ms in.

### What the reference actually does (checked before believing §6)

* **The release is faster where the light is low, in octaves.** From 200–500 Hz, the reference's tails fall at
  −18…−27 oct/s; ours fell at −12…−19. The probe falls −1.3 oct in the first 20 ms. Dark rests lose 10 dB in
  5–16 ms. So §6's diagnosis holds: the release needs a fast low-light component, and the skirt slope alone does not
  explain it. The skirt slope is right: −16.6 dB/oct, unchanged.
* **The dark ON steps are far lower than our old knob put them.** Fitting H2..H4/H1 with the Q 4.76 + skirt model
  gives these gate ends:

  | gate | cutoff at the end |
  |---|---|
  | 1-step F#1 | 63–74 Hz |
  | 2-step | ~116 Hz |
  | 3-step | ~160 Hz |

  The first 2 s run at ~250–300 Hz. The cutoff keeps rising for the whole gate, so the turn-on is slow and large in
  dim light. That rise is the 9 dB swell. Our strike flash had swamped it: the gate jumped open, then fell.
* **The rests level onto a floor and do not keep falling.** The −20 to −35 dB depth is an offset, not a release that
  never ends.
* **After a pitch change the old note dies fast in the reference.** Ours rang on, because the 2-pole at ~60 Hz has
  τ = Q/(π fc) ≈ 26 ms.
* **Above ~1.5 kHz the dark reference is its recording floor.** It is stationary noise (AAC / interface hiss) at
  −13…−16 dB, flat across the step phase. A clean render cannot match it. This is why the scorer's full-band dark
  LTAS rose from 6.9 to 23.7 dB: the old 6.9 came from the strike flashes.

  For that reason the harness now also prints the LTAS with the reference's floor added to ours. The floor comes from
  minimum statistics: the 10th percentile divided by 0.105, which is −ln 0.9 for a noise periodogram. It also prints
  the 40 Hz–1 kHz part.
* **The in-sequence attack.** Three things made ours open too slowly:
  * the strike flash, then sag: the strike was reduced at low amounts;
  * the 15 ms ENV ramp;
  * a harness artefact. `motm_knobs` ramped the knob linearly across held gates, which added a rise the reference
    does not have. The knob is now held through each gate and moved 30 ms before the next ON step.

### The change

**rp_lpg.c: the "reference-matched cell"**
* The new parts are weighted by `wn`, which is wa (RESO 0.6–0.7) faded out again over RESO 0.72–0.9.
* Below RESO 0.6, and in COMBO and GATE, everything is bit-identical.

The cell has five parts:
1. **Fast pool:** 22 % of the light sits in a pool that lets go with 10 ms (shallow centres). This gives the first,
   fast part of every release, and it dominates in the dark. The rest of the light is the old hyperbolic release.
2. **Dim-light creep:** below cv ≈ 0.10, the turn-on creep takes 45 % of a rise, and its rate falls as
   (cv/0.10)^4. CdS turns on slowly in dim light, and this is the swell.
3. **Linear cutoff term:** the 1 kHz·x term fades out below x = 0.08. The bass closes at the x³ law's pace.
4. **AC-coupled feedback:** the resonance fades below fc ≈ 70 Hz, so the old note does not ring on after a pitch
   change.
5. DECAY 0.66: one setting for dark, mid and open.

**rp_voice.c**, needed because no amount-only rule can remove the strike where the open passage needs amounts above
50:
* A bare gate (SUSTAINED, E.DECAY < 0.1) fades the strike out. At E.DECAY 0 there is none.
* Only MOTM ACID has E.DECAY 0.

**MOTM ACID:** DECAY 0.66, ENV ATK 0.2 (4.6 ms), GATE LEVEL 0.024.

**The knob curves** in tools/render/motm_knobs.py were recalibrated:
* dark: about 12 → 6.3 → 9.6;
* open and tail: from the reference's ON-step peaks.

### Before → after (reference)

| measure | before | after | reference |
|---|---|---|---|
| dark rests: depth | 14.7 dB | 23.2 dB | 21.9 |
| dark rests: −20 dB after | 126 ms | 68.5 ms | 54 |
| dark ON swell | 2.1 dB | 10.9 dB | 9.5 |
| dark swell, t90 | – | 112 ms | 85 |
| dark LTAS, scorer full band | 6.9 dB | 23.7 dB | – |
| dark LTAS, floor added | 2.0 dB | 1.9 dB | – |
| dark LTAS, 40 Hz–1 kHz | 2.6 dB | 2.3 dB | – |
| dark crest | 7.7 dB | 10.7 dB | 11.9 |
| dark H1/oct | −0.73 | 3.08 | 5.45 |
| open: attack at 20 ms | −1.78 oct | −0.78 oct | −0.94 |
| tail: attack at 20 ms | −1.29 oct | −0.73 oct | −0.84 |
| open p95 | 6842 Hz | 8621 Hz | 9133 |
| open p99 | 8826 Hz | 10861 Hz | 10252 |
| open LTAS | 1.6 dB | 1.8 dB | – |
| tail LTAS | 3.0 dB | 3.2 dB | – |
| open release | −28.2 oct/s | −23.9 oct/s | −24.4 |
| tail release | −19.7 oct/s | −18.9 oct/s | −23.0 |
| probe release, 20–120 ms | −29.4 oct/s | −23.3 oct/s | – |

Measurement notes:
* The dark-swell row is the time to 90 % of the swell, by the same metric for both.
* The probe release is measured with the true lamp law; its error is 0.10 and its attack error is 0.07.
* The attack is the median of very few scorer events: one to three per excerpt.

Unchanged: Q 4.76, roll-off −16.6, open H1/oct 0.00.

### Regression (motm.py cmpgolden against the pre-pass snapshot)

* Bit-identical: sounds 0–18, ACID COMBO, A01 and A02.
* ACID 292 and ACID SLOW: ≤ 0.09 dB peak, ≤ 0.05 dB RMS.
* A03: +0.60 dB peak, ≤ 0.1 dB RMS.
* MOTM ACID itself moves, as intended.

### Tests

* test_lpg `test_motm`: the release from 2 kHz now has its own window: −1.0…−1.8 oct in 20 ms, then −22…−27 oct/s
  (measured −1.41 and −25.5).
* test_lpg `test_motm_edge`: the bare gate's edge has no more HF energy than the struck onset it replaced (−35.5
  against −34.2 dB).
* test_factory `test_motm_dark`: A04 through the whole voice at sweep 7. Rests are 20–35 dB deep (32.7), reach
  −20 dB in 45–75 ms (68) and swell 7–12 dB (11.4).
* MOTM ACID settings checks updated.

`sh tools/test.sh` gives ALL PASSED; `sh tools/build.sh check` gives PASSED.

### What still differs

* **The dark character lives in a narrow knob range, sweep about 5–8.** The dim-light creep is a 4th-power threshold
  at cv 0.10: at sweep 10 the swell is down to 3.5 dB. The reference's player stayed in that range, but a hand on
  our knob may not.
* **The dark tests' depth (32.7 dB) is deeper than the excerpt's (23.2 dB).** The excerpt's knob moves between
  steps.
* **The tail still releases more slowly than the reference** (−18.9 against −23.0 oct/s), and its p95/p99 are low
  (2563/4310 against 4068/8068). The tail knob has few points.
* **Dark H1/oct is 3.1 against 5.45.**
* **The full-band dark LTAS cannot be met by a clean render** (the reference's hiss, above).
