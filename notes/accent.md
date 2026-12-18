# The "digital accent" in C02 / C03: cause, fixes, evidence

Status: engine fixed and measured. The bass velocities were refitted on 18 Dec 2026 at the owner's request (the last
section, "Velocity refit"). **Not done until the owner has listened** (CLAUDE.md rule 3); see the checklist.

## The owner's report (first listen to MOTM FULL on the phone, default spring + leveller)

> "It sounds awesome mostly. With the exception of c02 and c03 patterns there's a digital quality to the accent sound
> that's the plague of most digital 303 clones and it's a sound that seems to never be present in analog synthesizers.
> I'm not sure exactly what it is but if I had to guess it's something to do with how the low pass/resonance works on an
> analog filter that makes it sound way smoother. There are 3 notes in those sequences that are more accented in a row
> and they stick out like a sore thumb. It almost sounds like there's two separate synths playing and not in a good way.
> It almost sounds broken in a way."

Follow-up from the owner: fix it in the engine, not in the patch; make the sound impossible; get the hardware emulation
right. So **no pattern or sound data was changed** by the engine fix. The velocity overshoot found on the way is reported
below as a separate finding. On 18 Dec 2026 the owner asked for the velocities to be refitted ("let's get the data right
for accuracy sake"); that is the last section, "Velocity refit".

Reference grid used throughout: step = 0.15645 s; pattern n, step s (1-based) sits at (398 + 64(n−1) + s − 1) × step in
ref.wav. That puts C02 at 72.28–82.29 s and C03 at 82.29–92.31 s. This is about 1 s earlier than the brief's estimate of
73.4 s.

## Verdicts

| | hypothesis | verdict |
|---|---|---|
| H1 | aliasing / inharmonic energy | **Cause, two engine faults.** (a) The gate's saturating 2-pole aliased at high cutoff. (b) The SERIES bank's octave-spaced tables cut the top end off at a different height on different notes. |
| H2 | filter topology at high cutoff | Peak height, width and Q match the reference: the reference's Q does **not** fall with cutoff (4.76–5.66 fitted at 2–9 kHz). The difference above the peak was the SERIES band limit (H1b), not the filter. |
| H3 | discontinuity / staircase | Rejected. The cutoff trajectories coincide with the reference within and across steps. Velocity changes nothing but the sweep. No clicks. |
| H4 | leveller / clipper / spring | Rejected. Leveller gain reduction ≤ 0.72 dB and unchanged on the bright notes. The clipper never engages (pre-clip peak −11 dBFS). Spring wet is −34 dB under the mix. |
| H5 | attack / other | No onset overshoot (first 25 ms ≈ 0 dB re later). Two other findings: the **velocity overshoot** (data) and the **split oscillator edge** (not modelled). Both are below. |

## H1a: the gate aliased (rp_lpg.c)

The TPT 2-pole has damping saturated by the band-pass level, an output knee, and the skirt pole. All of it ran at the
sample rate. With a saw full to 20 kHz and a cutoff above ~8 kHz, the loop's products folded back between the harmonics.
The same filter run at 192 kHz is clean everywhere (−78 to −88 dB), so these products are aliasing.

| case (inharmonic energy 20 Hz–20 kHz re harmonic energy) | before | after |
|---|---|---|
| test_lpg sweep: 3 modes × RESO 0–1 × cv 0.15–1.2 × level 0.45/1 × 32 Hz–2 kHz × 44.1/48 kHz (1440 cases), worst | −9.5 dB | **−66.9 dB** |
| same sweep, MOTM level 0.45, RESO ≤ 0.85, worst | −19.6 dB | **−89.1 dB** |
| MOTM ACID setting at the C03 bright cutoff (cv 0.6, ~10 kHz), harness | −52 … −56 dB | < −85 dB |
| in the voice, C3, ENV→LPG 63, no drift | −51.7 dB | −88.8 dB |
| C02 bright cutoff (cv 0.45, ~5 kHz) | −85 dB (already clean) | clean |

The C02 bright notes were already alias-free at ~5 kHz. The aliasing mattered at the C03 bright notes (~9–11 kHz) and
for any brighter setting.

**Fix E2: 4× oversampling of the 2-pole, the knee and the skirt.** The vactrol, the tables and the level stay at the base
rate.
- Two cascaded half-bands, used for both interpolation and decimation:
  - **Stage A:** 87 taps. Passband 0–0.4535 fs (20 kHz at 44.1 kHz), ±0.003 dB. Stopband −71 dB.
  - **Stage B:** 11 taps, −50 dB.
- Stage A is long because of the phone rate. With a 31-tap stage A (passband edge 0.417 fs), a 44.1 kHz input's top
  octave left an image at 24–26 kHz. The loop then mixed that image back down to harmonic ±100 Hz: −46 dB on a
  full-scale 2 kHz saw.
- Latency 45.5 samples (0.95 ms at 48 kHz). The gate is the voice's last stage, so every voice is late by the same
  amount.
- The cutoff ceiling went from 0.46 sr to 0.92 sr.

**Top-of-band law (`top_law` in rp_lpg.c).** The cutoff laws had been fitted through the 48 kHz bilinear filter. Near
the top of the band that filter is nearly flat below its cutoff; an analog one is not.
- Problem without the law: the oversampled gate made open gates darker. 606 SNARE's centroid went 3761 → 3157 Hz
  (−16 %) against its reference of 3782 Hz.
- The law: above 12 kHz the cutoff moves to the 48 kHz filter's analog equivalent, (48000/π)·tan(πf/48000), fully by
  20 kHz.
- Effect: the open brightness the sounds were tuned with is back, and it is now the same at 44.1 and 48 kHz (before, it
  depended on the rate). Below 12 kHz, where every resonant peak of the acid sounds sits, nothing changes.
- Result: snare 3854 Hz (reference 3782); LOWPASS open at 14.5 kHz −1.0 dB (old filter −0.5 dB).

## H1b / H2: the series cut off at different heights per note (rp_osc.c)

- **The fault.** SERIES partials 9…N came from nested tables whose sizes doubled (16, 32 … 512 partials). The voice
  plays the largest table whose top partial stays under 0.40 fs, so the top of a note fell anywhere between 0.20 and
  0.40 fs.
- **The C02 run.** F#1 and F#2 stopped at **11.6 kHz**, while C2, C3 and D#1 went on to **16.5–19.7 kHz**. With the gate
  wide open on the bright run, neighbouring notes therefore had different top octaves. That is the "two separate synths".
- **The reference.** It is continuous to 16 kHz (its codec limit) on every note.
- **The measurement.** Level 2–2.5× above the resonant peak:

| note | reference | before | after |
|---|---|---|---|
| C02 step 49 (F#1, velocity 80) | −11.9 dB | **−39.5 dB** | −14.2 dB |
| C02 step 51 (F#1, velocity 80) | −13.1 dB | **−39.3 dB** | −14.2 dB |
| C03 step 12 (F#2) | −11.0 dB | **−41.9 dB** | −14.7 dB |
| C02 step 46 (F#2, velocity 77) | −14.0 dB | −16.9 dB | −14.5 dB |
| C02 step 53 (C2) | −13.3 dB | −16.0 dB | −14.9 dB |

The before column shows the F# notes ~25 dB darker above the peak than their C neighbours, which sit at −16 dB. After the
fix every note is within 3 dB of the reference. Spectrograms: build/listen/accent-spectra-c02.png and -c03.png
(reference | before | after). The middle row shows the 11.6 kHz / 16.5 kHz staircase before, and a level top after.

**Fix E1: half-octave tables.**
- 12 sets: 11, 16, 23, 32, 45 … 362, 512 partials. The top now stays at 0.28–0.47 fs for every pitch.
- XT_N went from 2048 to 4096, so the cubic's error lines stay under −80 dB below 40 Hz (before: −65 dB at 30 Hz,
  −69 dB at 33 Hz; after: −86 dB).
- Memory: series tables 98 KB → 393 KB (static).

H2 measured on the bright run (peak height re the harmonic envelope, ours vs reference):
- Peak height: reference +12…+14 dB; ours +10.5…+12.6 dB.
- −3 dB width: similar.
- Crest in the 2–8 kHz band: within ±1 dB.
- Full-band crest: ours is 1.5–2.9 dB higher on every note, bright or not. This comes from low-frequency phase and our
  inverted saw polarity, so it is not specific to the accent.
- Resonance vs cutoff: the reference's fitted Q is 4.76–5.66 across 2–9 kHz, with no fall. **The model therefore keeps Q
  constant with cutoff, as the measurement says.**
- Peak rounding vs level: the existing band-pass saturation. One recording at one drive cannot separate level from
  cutoff, so it stays as tuned (an assumption).

## H3: no discontinuity

- Frame-by-frame cutoff trajectories (3 ms hop) over 59 → 77 → 80 → 80 → 69 coincide with the reference's within and
  across steps.
- A per-step velocity changes only the sweep amount: bare gate, no strike, step peaks −9.4 … −10.0 dBFS.
- New test (test_lpg): cv 0.40 ↔ 0.45 and 0.30 ↔ 0.60 mid-note at 44.1 and 48 kHz:
  - cycle-to-cycle level change 0.29 dB (bound 1.5; the reference's bright run ≤ 1.2);
  - top-end energy during the change +0.00 dB over the brighter settled state (bound +1).
  - The old engine passes this test too (0.30 dB / +0.00), which confirms H3 is not the cause.

## Separate finding 1: the fitted velocities overshoot (data; refitted 18 Dec 2026, see "Velocity refit")

Once the band limit no longer hid it, the closed-loop fit's error at C03 became visible. Resonant-peak frequency per note,
after the engine fix:

| note | reference | ours |
|---|---|---|
| C03 step 14 | 7.6 kHz | 11.2 kHz (+0.56 oct) |
| C03 step 17 | 6.8 kHz | 8.9 kHz (+0.39 oct) |
| C03 step 19 | 5.9 kHz | 8.9 kHz (+0.59 oct) |
| C03 step 12 | 4.8 kHz | 5.7 kHz |
| C02 steps 49 / 51 | 4.8 kHz | 5.3 kHz (+0.13 oct) |

The fit failed there because the 11.6 kHz band limit sat under the peaks it was fitting. At first the data was left
alone, as the owner had asked. On 18 Dec 2026 the owner decided to refit it: `python3 tools/render/m606.py refit`.
The refit also found a second fault, in the drum bars: the old estimator read the reference's hats as the bass. See
"Velocity refit" at the end.

## Separate finding 2: the reference's oscillator edge is split (not modelled)

- After every saw edge the reference has a second step of ~20 % (g ≈ 0.17–0.2), 1.02–1.08 ms later, with its own ring.
- Evidence it belongs to the bass: the autocorrelation of the >5 kHz content at lag 1.04 ms is r ≈ 0.2 throughout the
  bass sections and absent in the drums. So it is not the room; it is most likely the VCO's reset.
- Effect: a ~960 Hz comb ripple on the harmonic envelope. This may be part of what reads as "smoother".
- Modelling it needs a new oscillator parameter (UI + docs), so it is not done.
- build/listen/accent-edge-experiment.wav is the after bass solo, then the same with the split edge imitated offline
  (0.8 x(t) + 0.2 x(t − 1.04 ms)).

## What moved elsewhere (tools/render/motm.py cmpgolden, every factory sound × notes 36/48/60/72 × velocity 0.5/1)

0 of 236 renders are bit-identical: every sound passes through the gate. Per sound, range over the 8 renders:

| sound | rms dB | max \|peak\| dB | centroid % |
|---|---|---|---|
| BONGO LO / HI | −0.04…−0.00 / −0.06…−0.02 | 0.90 / 0.51 | +0.1…+0.3 |
| WOODBLOCK | −0.16…−0.05 | 0.29 | 0…+0.3 |
| LOG BASS | −0.07…−0.04 | 0.40 | 0…+0.2 |
| MARIMBA / KALIMBA | ≤ 0.06 | 0.21 / 0.15 | 0.0 |
| FOLD LEAD | −0.01…+0.02 | 0.89 | −0.9…+1.5 |
| DRONE | −0.03…+0.01 | 0.17 | −0.6…0 |
| HARM SWEEP | 0…+0.06 | 0.08 | +0.2…+0.4 |
| BELL 148 | −0.01…+0.02 | 0.63 | +0.2…+0.4 |
| CLAVE | −0.16…−0.04 | 0.17 | 0…+0.1 |
| ZAP | −0.28…+0.06 | 1.60 | +1.3…+3.1 |
| BRASS 259 | −0.01…+0.02 | 0.20 | −0.1…+1.2 |
| SUB PLUCK | −0.09…−0.03 | 0.10 | +0.2 |
| KRELL BLIP | −0.03…0 | **2.30** | −1.2…+0.5 |
| UNCERTAIN | −0.06…+0.04 | 0.29 | −0.4…+0.6 |
| TABLA | −0.04…0 | 0.92 | +0.1…+0.2 |
| STEP HARM | −0.10…−0.03 | 0.22 | 0.0 |
| POSSUM | −0.01…+0.01 | 0.75 | −0.7…+1.6 |
| ACID 292 | −0.02…+0.04 | 1.14 | −1.0…+1.0 |
| ACID COMBO | −0.10…+0.03 | 0.42 | **−8.1**…+2.0 |
| ACID SLOW | −0.16…+0.02 | 0.97 | **−10.1**…+0.6 |
| MOTM ACID | ±0.01 | 0.54 | −0.4…0 |
| 606 KICK / TOM | ≤ 0.2 | 0.2 | ≤ 0.2 |
| 606 SNARE | −0.03…+0.07 | 1.43 | +0.4…+2.4 |
| 606 OPENHAT | −0.03…+0.22 | 0.92 | −0.6…+3.9 |
| 606 HAT | −2.65…+1.44 | 1.78 | **+14…+28** |
| 606 CYMBAL | +0.07…+1.90 | 1.21 | **+7.5…+18** |
| demo song / A01 loop, mix | 0.00 | ≤ 0.03 | −0.1 / −0.4 |

Reading it:
- **The 19 original sounds (0–18):** RMS within 0.28 dB and centroid within 3.1 %, inside the 0.5 dB / 5 % rule. Sample
  peaks move up to 2.3 dB (KRELL BLIP, ZAP, BONGO) with RMS flat: transient peaks change once the aliased energy is
  gone. Compared with the same sounds run alias-free at 192 kHz and decimated (ACID SLOW, ACID 292, ACID COMBO, ZAP,
  TABLA, FOLD LEAD), the after peaks are mostly closer to that alias-free render:
  - ACID 292 at note 72: +1.39 → +0.25 dB;
  - ACID SLOW: +1.28 → +0.31 dB;
  - one exception, KRELL BLIP at note 72: −0.05 → +2.0 dB.
- **ACID SLOW / ACID COMBO at note 72, centroid −10 % / −8 %:** this is the aliasing that was removed. Against the
  192 kHz render, centroid +9.9 % → −1.2 % and +7.5 % → −1.2 %. A genuine quality fix.
- **606 HAT / CYMBAL at notes 36–72:** the SERIES top now reaches every note. At the kit's own notes (hat 66, cymbal 54)
  against the kit reference, `m606.py kit`:
  - hat centroid 5881 → 5833 Hz (reference 5832);
  - open hat 5264 → 5252 (reference 5800);
  - cymbal 5702 → 5532 (reference 5767, −3 %);
  - snare 3761 → 3854 (reference 3782).
- **Tests re-baselined:** no bit-identity or hash test (those hash data, not audio). Two test changes, stated openly:
  - test_factory's `reso_peak()` now takes, of peaks within 1 dB of the loudest, the highest. At ACID 292 note 30 the
    sliders' ~470 Hz formant ties with the 4.2 kHz resonance: the old gate had the resonance 0.5 dB above it, the new
    one 0.1 dB below. Both builds now read 4289 → 234 Hz (4.2 octaves).
  - test_lpg's bongo half-brightness time is read on a 2 ms grid instead of 20 ms: old engine 58 ms, new 52 ms, bound
    (< the −6 dB time, 84 ms) unchanged.

## The reference targets (motm.py excerpt, before → after; notes/acid-tuning.md §5/§9)

| measure | before | after | reference |
|---|---|---|---|
| Q median, open / tail | 4.76 / 4.76 | 4.76 / 4.76 | 4.76 / 5.66 |
| boost, open | 13.5 dB | 13.5 dB | 13.5 |
| roll-off dB/oct, open / tail / dark | −16.6 / −15.9 / −15.7 | **−15.3** / −15.4 / −15.8 | −16.6 / −18.0 / −14.8 |
| release oct/s, open / tail | −23.9 / −18.9 | −24.3 / −18.8 | −24.4 / −23.0 |
| attack at 20 ms, open | −0.78 oct | −0.72 | −0.94 |
| cutoff p95, open | 8621 Hz | 10252 | 9133 |
| H1 dB/oct of fc, open | 0.00 | 0.01 | 0.14 |
| LTAS open / tail | 1.8 / 3.2 dB | 1.8 / 3.2 dB | – |
| LTAS dark (floor added) | 1.9 dB | 1.9 dB | – |
| dark, 10 ms envelope vs before | – | median 0.32 dB, depth 43.1 → 42.5 dB | – |

What moved, and why:
- **Open roll-off, −16.6 → −15.3 (inside ±3):** the measurement spans 2–8× the cutoff, which reaches 20 kHz. The series
  is now present there, and the 4× skirt no longer gets the bilinear filter's extra steepness near Nyquist.
- **Open p95, 8621 → 10252 Hz:** the scorer can now see our peaks above 11.6 kHz. Correction, 18 Dec: this excerpt
  renders A01 under motm_knobs' AUTO sweep, not the chain, so the velocity refit does not move it (see "Velocity
  refit"). The chain over the same range went from 11507 to 9133 Hz with the refit; the reference is 9133.
- **Dark amplitude-decay events:** the scorer now finds none in ours (before it found 21 / 37 / 101 ms). The envelope
  itself is unchanged (above), so this is the event detector's fragility, not the sound.
- test_lpg's MOTM checks are unchanged:
  - resonant peak +15.2…+15.5 dB;
  - roll-off −17.2 dB/oct;
  - fundamental flat;
  - release −1.41 oct / −25 oct/s.

## The bounds the tests now hold

| test | bound | why that number | worst before → after |
|---|---|---|---|
| test_lpg, 1440-case sweep: energy between harmonics | ≤ −60 dB | The old filter at 192 kHz is ≤ −78 dB, so what is left is the knee's own products at full scale. | −9.5 → −66.9 dB |
| same, level 0.45, RESO ≤ 0.85 | ≤ −80 dB | The reference's own floor between harmonics is −15…−20 dB (tape / codec), so −80 is inaudible. | −19.6 → −89.1 dB |
| same: peak / crest | ≤ 2 / ≤ 16 dB | The module's ±2 contract; a Q 4.8 ring adds ~14 dB on one harmonic. | 1.55 / 12.2 → 1.48 / 12.3 |
| test_lpg, cv step mid-note | level ≤ 1.5 dB per cycle; top end ≤ +1 dB over settled | The reference's bright run ≤ 1.2 dB; a click would add top end. | 0.30 / +0.00 → 0.29 / +0.00 |
| test_osc, SERIES top, every semitone 30 Hz–2 kHz, 44.1 / 48 kHz | top partial ≥ 0.28 fs | Half-octave tables guarantee 0.40/√2 = 0.283 fs. | 0.219 fs → 0.302 fs |
| test_osc, SERIES 30–46 Hz | off-line energy < −80 dB | Same bound as the existing series test. | −69.2 → −86.1 dB |

Coverage:
- The sweep runs every gate mode, the whole RESO and cutoff range, two levels, pitches to 2 kHz, and both phone rates.
- DECAY does not enter a steady state. Velocity is a cv, so the cv range covers it.
- The gate is source-agnostic (it filters whatever arrives), so a harmonic input covers sliders, SERIES and folder.
- Noise and FM are inharmonic by design, so a harmonic-line bound does not apply to them.
- Strike transients are not covered by the sweep.

## CPU

| measure | before | after |
|---|---|---|
| `sh tools/build.sh check`, mean (3 runs each) | 3.1 % | 5.3–5.4 % |
| `sh tools/build.sh check`, 99.9th percentile | 6.8–9.8 % | 9.6–13.1 % |
| `sh tools/build.sh check`, peak | 19–88 % | 46–69 % |
| gate alone, native −O2, 8 voices at 48 kHz (eight tracks worst case) | 17.1 ns/sample/voice = 0.66 % of a core | 71.2 ns = 2.74 % |
| test_lpg ASan bench | 22–27 ns | ~190–275 ns |
| whole song, native render | 2.38 s per 186 s | ~3.2 s per 186 s |

- The build check's CPU figure is vibe-check's random workload in Node/V8. Peaks are host noise in both builds.
- About 4× the gate's old cost; still a small share of the budget. All checks pass.

## Remaining differences at those notes

- ~~The C03 velocities overshoot (finding 1).~~ Refitted 18 Dec 2026: C03 steps 14 / 17 / 19 are now +0.02 / −0.00 /
  +0.00 oct ("Velocity refit").
- The split oscillator edge (finding 2).
- Full-band crest is 1.5–2.9 dB higher than the reference (low-frequency phase and polarity).
- The reference has a recording noise floor between harmonics (−15…−20 dB re harmonics) that a clean render lacks.
- Short-window gap energy on the F# notes in ours stays ~+3 dB at C03 14 both before and after. It is not aliasing (it
  is unchanged by 4×); it is the sweep moving within the step at the overshooting cutoff.

## Files

- **Engine:**
  - firmware/red-panel/rp_lpg.c: 4× oversampling, half-bands, `top_law`.
  - firmware/red-panel/rp_osc.c: half-octave SERIES tables, XT_N 4096.
- **Tests:**
  - tests/native/test_lpg.c: sweep, cv step, bongo grid.
  - tests/native/test_osc.c: series top, low-note aliasing.
  - tests/native/test_factory.c: reso_peak.
- **Renderer:** tools/render/render.c, `-DSR=` for the 44.1 kHz path and `LIFE=0` for drift-free spectra.
- **Listening files, build/listen/ (48 kHz 16-bit):**
  - accent-before-after.wav: C02 + C03, bass + drums, the instrument's mix. Before (the original engine), 0.7 s
    silence, after.
  - accent-ab-ref.wav: reference 72.28–92.31 s, silence, ours after (dry, mono, RMS-matched).
  - accent-bass-solo.wav: the bright runs (C02 steps 41–58, C03 steps 9–26), bass solo dry, before / after.
  - accent-edge-experiment.wav: finding 2.
  - motm-full.m4a: the whole song after, 160 kbit.
  - accent-spectra-c02.png / -c03.png.

## What docs/ must say (not edited here)

- The gate runs its filter at 4× the sample rate. It adds 0.95 ms latency and costs ~2.7 % of a core for 8 voices.
- SERIES reaches 0.28–0.47 fs on every note.
- An open gate is equally bright at 44.1 and 48 kHz.
- The CPU figures above.

## Listening checklist (for the owner)

1. **accent-bass-solo.wav: do the three bright notes still sound like a second synth?**
   - If yes, check whether it is the top end (compare with accent-spectra-c02.png).
   - Knob: rp_osc.c `XT_TOP` / `NYQ_LO`. Or, if it is the resonance, rp_lpg.c `SAT_C` (peak rounding).
2. **accent-before-after.wav: is "digital" gone in C03?**
   - If not, try MOTM ACID's RESO (data/factory sounds) by ear.
   - Engine side: rp_lpg.c `HA_K` / `HA_C` (stopband) are already at −71 dB, so they are not the lever.
3. **Are C03's three bright notes too bright compared with the reference (accent-ab-ref.wav)?**
   - Refitted on 18 Dec 2026 at the owner's request (`python3 tools/render/m606.py refit`, "Velocity refit").
   - To judge it, listen to sweep-refit-c03.wav: the reference, then ours before, then ours after.
4. **accent-edge-experiment.wav: is the second half smoother, more like the reference?**
   - If yes, the split VCO edge is worth modelling: a new oscillator parameter, UI and docs.
5. **Do the 606 snare, hat and cymbal and the other sounds still sound as accepted?**
   - If one is too dark or too bright, rp_lpg.c `TOP_F0` / `TOP_F1` set where the open-gate brightness law starts.

## Velocity refit (18 Dec 2026, at the owner's request)

The owner decided: "let's get the data right for accuracy sake". So the bass velocities of MOTM FULL (C01 – D03, track 1)
were fitted again against the reference, with the current engine. **Only the `vel` of the bass's existing trigs changed.**
Steps, lengths, TUNE locks, the drums, MOTM ACID, the route amounts and the engine are as they were.

### The measurement, and why the old one could not be trusted

The new estimator (`tools/render/m606.py`, `step_fc2`) is applied in the same way to the reference and to our render:
- The same harmonic bands and 2-pole fit as score.py. The source is the full-bandwidth render (bands up to 15 kHz,
  the top the reference's codec leaves usable). A steep 15 or 16 kHz low-pass on our render moves the readings by less
  than 0.02 oct, so the AAC limit does not bias the comparison under ~13.5 kHz.
- The cutoff grid is 1/24 octave, refined by a parabola. The old 1/12-octave grid quantised every error to 0.083 oct.
- Per step: the 90th percentile of the frame fits (5 ms hop), as before.
- **Drum masking (new).** In the reference, a hat reads as a ~11 kHz "cutoff" for the first ~55 ms of its step.
  Example, C09 step 51: 11.4 kHz for 55 ms, then the bass at 5.9 kHz. The 90th percentile picked the hat. So in the
  drum bars the old targets of the bright steps were mostly hat: ~10–11 kHz where the bass is at 6–7 kHz. A frame that
  overlaps a drum hit's ring is now dropped on both sides. Ring lengths come from the reference's own hits: kick click
  20 ms, hat 70, cymbal 100, snare 130, open hat 140 ms. In the drum bars the bands under 250 Hz (the kick) are dropped
  on both sides, as the reference fit always did.

A trig step counts as **readable** only if the reference can be read there. Of 667 trig steps, 526 are readable. The
others:

| reason | steps | what was used instead |
|---|---|---|
| voice-over (74.3–79.0 s, 99.9–104.0 s) | 22 | a target borrowed from readable neighbours (below) |
| fewer than 5 clean frames (mostly drum-masked: bars 46–57 have a hit on almost every step) | 73 | borrowed |
| drum bar, cutoff under 400 Hz (the fit has no peak left above the 250 Hz kick band) | 19 | borrowed |
| our drums move our own reading by more than 0.1 oct (bass + drums against bass alone) | 7 | borrowed |
| reference above 13.5 kHz (no skirt left under the 15 kHz band top) | 2 | borrowed |
| the dark gated passage, 224–231.5 s (the cutoff sits at the fundamental) | 18 | not fitted: checked by band-energy ratio |

**Borrowed target.** The step's own before-refit cutoff, moved by the median before-refit error of readable trig steps.
These are first the neighbours: three on each side, in the same or the next bar, and within an octave of the step's
cutoff. With no such neighbour, every readable step within a quarter octave of its brightness (at least five) is used.
The overshoot depended on brightness, not on time:

| before-refit reading | readable steps | median correction |
|---|---|---|
| 14 kHz and above | 20 | −0.98 oct (about −30 velocity) |
| 10–15 kHz | 22 | −0.49 oct |
| 7–10.5 kHz | 22 | −0.19 oct |
| 4–6 kHz | 23 | −0.04 oct |

92 steps got a borrowed target: 59 from neighbours and 33 by brightness. The 33 include C15 steps 12, 14 and 30, which
read ≥ 15 kHz in the drum-masked bars 56–57. 49 steps have no target and keep their velocity: the 18 dark ones, and 31
whose neighbours are not readable either.

**The dark passage** is checked by a band-energy ratio: harmonics 2–12 re H1, the median per gated step, ours minus the
reference. The result is median −0.9 dB, rms 2.9 dB, max 4.9 dB over 18 steps, before and after (those velocities were
not touched).

### Before (the current engine, the data as it was)

| measure | value |
|---|---|
| readable steps, per-step error | **rms 0.260 oct, max 1.91 oct** (C10 step 3); 51 of 526 steps over 0.15 oct |
| the old tool's per-bar figure (`m606.py chain`, the old estimator) | rms 0.092 oct, max 0.56 oct (bar 34) |
| what was claimed (old engine, old estimator) | rms 0.036 oct, max 0.25 oct: **no longer true** |

C10 step 3 was the old fit's mistake the other way round. Its hat-inflated reading (11.8 kHz) had been taken as a drum
hit and interpolated, so the step was set to 1.4 kHz. The bass under the hat is at 5.2 kHz.

### The quantisation floor

amount = vel × 72 / 127, so one velocity step is 0.567 amount units. The local slope was measured by rendering the chain
with every bass velocity moved by 6:

| cutoff | octaves per velocity step | worst rounding (½ step) | rms rounding |
|---|---|---|---|
| 6–13.5 kHz | 0.034–0.036 | ±0.018 oct | 0.010 oct |
| 3–6 kHz | 0.049 | ±0.025 | 0.014 |
| 1–3 kHz | 0.069 | ±0.035 | 0.020 |
| 200 Hz – 1 kHz | 0.085 | ±0.043 | 0.025 |
| under 200 Hz (dark passage) | 0.09–0.15 | ±0.07 | 0.04 |

So the targets (rms ≤ 0.05 oct, max ≤ 0.2 oct) are above the floor everywhere. The amount → cutoff law does not
saturate: every bright step came down by lowering its velocity (top velocity now 118, against 123 before), so no engine or
sound change was needed.

### The loop (`python3 tools/render/m606.py refit`)

Each round:
1. Render the chain.
2. Measure every trig step.
3. Move each step that has a target by −0.8 × error / slope. The slope is the measured law at that brightness. The move
   is at most 16 velocity per round, at least 1, and none inside half a quantum.
4. Write only the `vel` of the existing trigs back through `tools/factory/factory.py`, then build.

Stop after two rounds without a 0.002 oct gain; keep the best round.

| round | 0 | 1 | 2 | 3 | **4 (kept)** | 5 | 6 |
|---|---|---|---|---|---|---|---|
| rms, readable steps (oct) | 0.260 | 0.136 | 0.064 | 0.036 | **0.027** | 0.027 | 0.026 |
| max (oct) | 1.91 | 1.25 | 0.62 | 0.16 | **0.11** | 0.16 | 0.11 |
| borrowed targets, rms (oct) | – | 0.087 | 0.044 | 0.030 | **0.024** | 0.022 | 0.022 |

### After

| measure | before | after |
|---|---|---|
| readable steps (526): rms / max | 0.260 / 1.91 oct | **0.027 / 0.11 oct** |
| readable steps over 0.15 oct | 51 | **0** |
| borrowed targets (92): rms / max | – | 0.024 / 0.09 oct |
| the old tool's per-bar figure | 0.092 / 0.56 oct | 0.031 / 0.12 oct |
| velocities | 11–123 | 7–118 |

The steps named in finding 1, on this estimator, both sides alike. Finding 1's figures were read another way, from
the harmonic envelope's peak, so they differ a little from these:

| step | velocity | reference | ours before | ours after |
|---|---|---|---|---|
| C03 step 14 | 111 → 95 | 8494 Hz | 12050 Hz (+0.50 oct) | 8590 Hz (+0.02) |
| C03 step 17 | 100 → 86 | 6827 | 9577 (+0.49) | 6804 (−0.00) |
| C03 step 19 | 100 → 86 | 6734 | 9487 (+0.49) | 6734 (+0.00) |
| C03 step 12 | 82 → 81 | 5811 | 5995 (+0.04) | 5815 (+0.00) |
| C02 step 49 | 80 → 80 | 5436 | 5534 (+0.03) | 5534 (+0.03) |
| C02 step 51 | 80 → 79 | 5357 | 5529 (+0.05) | 5337 (−0.01) |

C02 steps 49 / 51 were +0.13 oct on the spectral-peak reading. On the fit they are within half a quantum, so they barely
move.

Every readable step that was over 0.15 oct before (reference, ours in Hz; error in octaves):

| step | ref time (s) | vel before | ref | ours before | err before | vel after | ours after | err after |
|---|---|---|---|---|---|---|---|---|
| C02 step 13 | 74.16 | 11 | 242 | 310 | +0.36 | 7 | 238 | -0.03 |
| C03 step 14 | 84.33 | 111 | 8494 | 12050 | +0.50 | 95 | 8590 | +0.02 |
| C03 step 17 | 84.80 | 100 | 6827 | 9577 | +0.49 | 86 | 6804 | -0.00 |
| C03 step 19 | 85.11 | 100 | 6734 | 9487 | +0.49 | 86 | 6734 | +0.00 |
| C06 step 14 | 114.36 | 123 | 7327 | 15810 | +1.11 | 91 | 7472 | +0.03 |
| C06 step 15 | 114.52 | 123 | 7109 | 15562 | +1.13 | 91 | 7391 | +0.06 |
| C06 step 52 | 120.31 | 27 | 379 | 423 | +0.16 | 26 | 367 | -0.04 |
| C06 step 60 | 121.56 | 27 | 377 | 426 | +0.17 | 26 | 371 | -0.02 |
| C07 step 60 | 131.57 | 117 | 7195 | 12971 | +0.85 | 91 | 7428 | +0.05 |
| C07 step 62 | 131.89 | 123 | 8802 | 15604 | +0.83 | 99 | 8902 | +0.02 |
| C07 step 63 | 132.04 | 123 | 8754 | 15810 | +0.85 | 99 | 9057 | +0.05 |
| C08 step 35 | 137.68 | 123 | 6983 | 15810 | +1.18 | 89 | 7165 | +0.04 |
| C08 step 41 | 138.61 | 123 | 11245 | 15810 | +0.49 | 109 | 11260 | +0.00 |
| C08 step 44 | 139.08 | 123 | 11227 | 15810 | +0.49 | 110 | 11382 | +0.02 |
| C08 step 47 | 139.55 | 67 | 3171 | 3554 | +0.16 | 64 | 3181 | +0.00 |
| C09 step 3 | 142.68 | 49 | 1452 | 1669 | +0.20 | 46 | 1434 | -0.02 |
| C09 step 11 | 143.93 | 123 | 6208 | 15810 | +1.35 | 85 | 6347 | +0.03 |
| C09 step 15 | 144.56 | 123 | 6244 | 15773 | +1.34 | 86 | 6497 | +0.06 |
| C09 step 17 | 144.87 | 115 | 7287 | 12532 | +0.78 | 91 | 7489 | +0.04 |
| C09 step 19 | 145.19 | 112 | 6593 | 11794 | +0.84 | 87 | 6698 | +0.02 |
| C09 step 23 | 145.81 | 123 | 6511 | 15810 | +1.28 | 87 | 6746 | +0.05 |
| C09 step 25 | 146.12 | 123 | 7073 | 15429 | +1.13 | 91 | 7451 | +0.08 |
| C09 step 27 | 146.44 | 123 | 6832 | 15810 | +1.21 | 88 | 7048 | +0.04 |
| C09 step 28 | 146.59 | 100 | 6550 | 9133 | +0.48 | 87 | 6620 | +0.02 |
| C09 step 30 | 146.91 | 93 | 6421 | 7830 | +0.29 | 86 | 6497 | +0.02 |
| C09 step 31 | 147.06 | 123 | 6349 | 15810 | +1.32 | 86 | 6557 | +0.05 |
| C09 step 33 | 147.38 | 97 | 7100 | 8756 | +0.30 | 89 | 7209 | +0.02 |
| C09 step 35 | 147.69 | 123 | 6726 | 15810 | +1.23 | 88 | 6961 | +0.05 |
| C09 step 36 | 147.85 | 94 | 6562 | 8046 | +0.29 | 86 | 6518 | -0.01 |
| C09 step 38 | 148.16 | 123 | 8622 | 15613 | +0.86 | 98 | 8782 | +0.03 |
| C09 step 43 | 148.94 | 123 | 12836 | 15570 | +0.28 | 117 | 12852 | +0.00 |
| C09 step 44 | 149.10 | 123 | 13137 | 15731 | +0.26 | 117 | 13025 | -0.01 |
| C09 step 51 | 150.19 | 114 | 5931 | 12697 | +1.10 | 82 | 5968 | +0.01 |
| C10 step 3 | 152.70 | 45 | 5234 | 1394 | -1.91 | 78 | 5250 | +0.00 |
| C10 step 14 | 154.42 | 108 | 7795 | 11226 | +0.53 | 92 | 7897 | +0.02 |
| C11 step 19 | 165.21 | 115 | 3973 | 13045 | +1.72 | 71 | 4121 | +0.05 |
| C11 step 28 | 166.62 | 105 | 7475 | 10583 | +0.50 | 90 | 7523 | +0.01 |
| C11 step 30 | 166.93 | 97 | 6677 | 8905 | +0.42 | 86 | 6747 | +0.01 |
| C12 step 62 | 181.95 | 112 | 8313 | 12292 | +0.56 | 94 | 8391 | +0.01 |
| C13 step 1 | 182.42 | 101 | 8091 | 9727 | +0.27 | 93 | 8152 | +0.01 |
| C13 step 3 | 182.73 | 103 | 7319 | 10282 | +0.49 | 88 | 7266 | -0.01 |
| C13 step 12 | 184.14 | 120 | 8502 | 15426 | +0.86 | 96 | 8791 | +0.05 |
| C13 step 14 | 184.45 | 112 | 8410 | 12263 | +0.54 | 95 | 8570 | +0.03 |
| C13 step 17 | 184.92 | 106 | 8055 | 10877 | +0.43 | 93 | 8194 | +0.02 |
| C13 step 19 | 185.24 | 103 | 7450 | 10203 | +0.45 | 89 | 7391 | -0.01 |
| C13 step 28 | 186.64 | 123 | 8290 | 15810 | +0.93 | 95 | 8566 | +0.05 |
| C13 step 30 | 186.96 | 114 | 8591 | 12802 | +0.58 | 96 | 8783 | +0.03 |
| C13 step 33 | 187.43 | 103 | 7929 | 10114 | +0.35 | 92 | 7931 | +0.00 |
| C13 step 35 | 187.74 | 105 | 7483 | 10620 | +0.51 | 90 | 7603 | +0.02 |
| D03 step 28 | 246.72 | 123 | 8416 | 15810 | +0.91 | 96 | 8682 | +0.04 |
| D03 step 30 | 247.03 | 108 | 8102 | 11359 | +0.49 | 93 | 8184 | +0.01 |

**What still misses.** No readable step misses. The unreadable steps whose reading still differs from the
reference's (meaningless) reading by more than 0.15 oct:
- the kick-band steps C07 7, C10 33, C11 14 and C12 3 (+0.16 … +0.22);
- C10 35 and C14 14, where our drums move the reading;
- C09 39 / 45 / 60, C12 60 and C15 17, where the reference has fewer than 5 clean frames;
- the dark D01 step 33.

They follow their borrowed targets (rms 0.024 oct), or keep their velocity.

### The data change

245 of 667 bass trig velocities changed, in 19 files; 245 lines, nothing else. Per pattern (number changed, smallest
and largest change):

| C01 | C02 | C03 | C04 | C05 | C06 | C07 | C08 | C09 | C10 | C11 | C12 | C13 | C14 | C15 | C16 | D01 | D02 | D03 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 24: −4…+1 | 12: −4…+2 | 13: −16…+1 | 4: ±1 | 13: ±1 | 26: −32…+1 | 22: −26…+2 | 29: −34…+1 | 42: −38…+17 | 8: −16…+33 | 9: −44…+1 | 6: −18…+1 | 10: −28…−8 | 5: −1 | 4: −28…+1 | 7: ±1 | 1: +1 | 5: ±1 | 5: −27…+1 |

The largest changes:
- C11 step 19: 115 → 71;
- C09 steps 11 / 15 / 31 / 23 / 35 / 27: 123 → 85–88;
- C08 step 35: 123 → 89;
- C10 step 3: 45 → 78 (up: the old fit took its hat for a drum hit);
- C09 step 51: 114 → 82.

The pings of C06–C09 lost most (−0.5 to −1.3 oct): those are exactly the steps whose old readings were hats.

### Re-scored: what was matched before

- **The three excerpts** (`motm.py excerpt open|tail|dark`): identical output and bit-identical WAVs before and after.
  They render A01 under motm_knobs' own AUTO sweep, not the chain.
  - Q 4.76 / 4.76, boost 13.5, roll-off −15.3 / −15.4 / −15.8, release −24.3 / −18.8 oct/s, dark depth, time and
    swell, LTAS 1.8 / 3.2 / 1.9 dB, open p95 10252 Hz.
  - **A correction to the table above:** the open excerpt's p95 of 10252 Hz is that AUTO curve, not the chain's
    velocities.
- **The chain over the same three time ranges** (bass, dry, the score.py measures):

  | range | measure | before | after | reference |
  |---|---|---|---|---|
  | open | p95 cutoff | 11507 Hz (+0.33 oct) | **9133 Hz (+0.00 oct)** | 9133 Hz |
  | open | LTAS | 1.7 dB | 1.6 dB | – |
  | tail | LTAS | 3.4 dB | 2.6 dB | – |
  | dark | all measures | unchanged | unchanged | – |

  Q, roll-off and release did not change in any of the three.
- **Bit-identity** (`motm.py cmpgolden`, every sound × 4 notes × 2 velocities, the A01 loop, the song's first 8 s):
  234 of 236 renders are bit-identical. All 29 sounds (0–28) and A01 are identical. Only the two song renders differ:
  RMS +0.02 dB, peak +0.01 dB, centroid −0.2 %.
- **Level** (`m606.py level`, with the effects; before → after):
  - section RMS: legato −20.5 → −20.4 dBFS; gated −20.1, pings −20.0, kick + hat −19.3, + snare −19.2, full kit
    −19.2, floor −19.4 and after −20.5 are unchanged;
  - whole −19.7 dBFS;
  - true peak before the clipper −1.43 dBFS (unchanged), leveller mean gain reduction 0.7 dB (unchanged);
  - drums re the bass −2.3 / −2.2 / −1.9 / −4.6 dB (unchanged);
  - drum transcription 370 / 370.
- **Length:** 185.2 s, stops by itself (test_factory).
- **Re-baselined tests** (they pin the data, so they fail on purpose when it changes; CONTENT.md section 7):
  - test_factory `MF_HASH` (C01–D03, whole structs): 0xfcdf4a8b → 0xe4270c8a;
  - test_content `PIN_RP` (the fresh project): 0xa584d14601558c61 → 0x2e34e0f352fb5fb4.
  - `PIN_LIBRARY`, the kit hashes, the sounds 0–22 hash and the old A01–A04 hashes are unchanged.

### Listening (build/listen/)

- sweep-refit-c03.wav: the reference at 82.29–92.31 s, 0.6 s of silence, ours before, 0.6 s, ours after. All dry and
  mono, each RMS-matched to the reference, with one common gain.
- motm-full.m4a / motm-full-fx.m4a: the whole song after.

Not done until the owner has listened (CLAUDE.md rule 3).
