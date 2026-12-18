# The "digital accent" in C02 / C03: cause, fixes, evidence

Status: engine fixed and measured. **Not done until the owner has listened** (CLAUDE.md rule 3); see the checklist at
the end.

## The owner's report (first listen to MOTM FULL on the phone, default spring + leveller)

> "It sounds awesome mostly. With the exception of c02 and c03 patterns there's a digital quality to the accent sound
> that's the plague of most digital 303 clones and it's a sound that seems to never be present in analog synthesizers.
> I'm not sure exactly what it is but if I had to guess it's something to do with how the low pass/resonance works on an
> analog filter that makes it sound way smoother. There are 3 notes in those sequences that are more accented in a row
> and they stick out like a sore thumb. It almost sounds like there's two separate synths playing and not in a good way.
> It almost sounds broken in a way."

Follow-up from the owner: fix it in the engine, not in the patch; make the sound impossible; get the hardware emulation
right. So **no pattern or sound data was changed**. The velocity overshoot found on the way is reported below as a
separate finding.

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

## Separate finding 1: the fitted velocities overshoot (data, deliberately not changed)

Once the band limit no longer hid it, the closed-loop fit's error at C03 became visible. Resonant-peak frequency per note,
after the engine fix:

| note | reference | ours |
|---|---|---|
| C03 step 14 | 7.6 kHz | 11.2 kHz (+0.56 oct) |
| C03 step 17 | 6.8 kHz | 8.9 kHz (+0.39 oct) |
| C03 step 19 | 5.9 kHz | 8.9 kHz (+0.59 oct) |
| C03 step 12 | 4.8 kHz | 5.7 kHz |
| C02 steps 49 / 51 | 4.8 kHz | 5.3 kHz (+0.13 oct) |

The fit failed there because the 11.6 kHz band limit sat under the peaks it was fitting. Re-fitting is
`python3 tools/render/m606.py gen 1` (rewrites the C01–D03 velocities). **I left it alone, as the owner asked:** it is the
owner's call, by ear (checklist item 3).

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
- **Open p95, 8621 → 10252 Hz:** the scorer can now see our C03 peaks above 11.6 kHz. This is the velocity overshoot of
  finding 1.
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

- The C03 velocities overshoot (finding 1).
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
   - If yes, re-fit the velocities: `python3 tools/render/m606.py gen 1`, which rewrites data/factory/patterns/C03.txt
     steps 12–21. This is finding 1, and the data has not been touched.
4. **accent-edge-experiment.wav: is the second half smoother, more like the reference?**
   - If yes, the split VCO edge is worth modelling: a new oscillator parameter, UI and docs.
5. **Do the 606 snare, hat and cymbal and the other sounds still sound as accepted?**
   - If one is too dark or too bright, rp_lpg.c `TOP_F0` / `TOP_F1` set where the open-gate brightness law starts.
