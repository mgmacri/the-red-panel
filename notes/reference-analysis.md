# Reference analysis – "Resonant Lowpass Gate Demo w/ slow Vactrol – MOTM 006"

The source is `scratchpad/ref/st.wav`: 48 kHz stereo, 267 s, decoded from 128 kbit AAC. Anything above about 15 kHz,
and detail more than about 60 dB down, is not reliable. All times are seconds from the start of that file.
All tools are home-made: numpy/scipy/matplotlib scripts in `/tmp/claude-0/s/837901047886/scratchpad/ref/`. The main
scripts are `lib.py`, `pitch.py`, `harm.py`, `fit.py`, `events.py`, `gates.py`, `ltas.py` and the scorer `score.py`.

**Method in one paragraph.** I segmented the recording with log-frequency spectrograms: a 170 ms window with a 20 ms
hop for pitch, and a 43 ms window with a 5 ms hop for time detail. I read every image by eye. The step grid comes
from the coherence of pitch-change times, not from an amplitude onset detector. The 45 Hz waveform puts a click in
every period, and a short-window flux reads each click as an onset; that is what fooled the earlier detector. Pitch
comes from sub-harmonic summation with octave-up and octave-down checks, confirmed by waveform autocorrelation.
For the filter, I took the exact harmonic amplitudes of the known note in every 5 ms frame, using a Hann window two
periods long. I multiplied each amplitude by k to remove a sawtooth's 1/k fall, which leaves the filter response.
I then fitted a resonant 2-pole low-pass (fc, Q, gain) to that response in 1/6-octave bands. In the clean sections
the median fit error is 1.4–1.9 dB rms. The spurious ~1.15 kHz line in ffmpeg's picture does not exist: it is a
rendering artefact of showspectrumpic.

---------------------------------------------------------------------------------------------------------------------

## 1. Structure

| # | start–end (s) | what is happening | brightness / filter | level, stereo |
|---|---|---|---|---|
| V1 | 0.0–62.3 | **Spoken narration (a man's voice), not the synth.** Voice f0 100–160 Hz with formant contours and about 4 syllables/s. No bass line: no 45/91 Hz lines at all. | 100 Hz–4 kHz, sibilants to 10 kHz | −14.9 dBFS RMS, L/R corr 0.57, S/M −5.6 dB (room) |
| – | 62.3–63.4 | Edit gap | – | −71 dBFS |
| A | 63.4–64.8 | Synth enters; the cutoff is turned up by hand from 0.1 to 1.8 kHz | rising | |
| A | 64.8–70.0 | **Static / "drone" setting.** The LPG is held open with no gating per step; every step is legato. | fc 1.4–2.0 kHz, constant inside each step (±0.0 oct), Q≈4.8 | −12.8 dBFS, corr 0.99 |
| A | 70.0–73.4 | Hand sweep down to 0.2 kHz and back up to 1.9 kHz, about 3 s | 0.2–1.9 kHz | |
| T | 73.4–79.0 | 16-step gate pattern switched in. Voice-overs at 74.5–75.6 and 78.0–78.5 s. | | |
| B | 79.0–99.8 | **Gated 16-step pattern, bright and plucky.** Big sweeps follow the knob. | gate peaks 0.4–11 kHz (max at 85.6 and 88.2 s), rest 150–430 Hz; dark dip 91–94 s | −12.9 dBFS |
| – | 100.0–103.7 | Voice-over on top of the synth; level drops at 102.6–103.7. Excluded from analysis. | | |
| C | 104.0–118.5 | **Every step lightly pinged** (cutoff falls 0.3–0.7 oct within each step), on top of two slow "mountains". | base 0.38 → 2.6 kHz (peak 107.5 s) → 0.5 → 6.5 kHz (peak 114.5 s), about 1 oct/s | −12.9 dBFS |
| D | 118.5–123.4 | **Dark static** (small ping per step) | fc 240–480 Hz, Q≈4 | −12.7 dBFS |
| E | 123.5–221.2 | **Drum machine added**, with the same bass and, from about 149 s, the same 16-step gate pattern. Kick on every quarter note (16-step positions 0, 4, 8, 12); hats on 8ths with some 16ths; clap or open hat on the off-beats. 177–208 s adds a 3.5–15 kHz noise layer (cymbal); it does not come from the LPG. | knob sweeps 0.2–10 kHz | −10.8 dBFS RMS (+2 dB from the drums); peaks 0 dBFS, kick clipped (0.45 % of samples) |
| F | 221.2–224.0 | Drums stop; gated pattern closing | peaks 3.4 → 0.3 kHz | −12.8 |
| G | 224.0–231.5 | **Fully closed.** Only here does the gate audibly gate the level: it falls 20–35 dB between gates, and some notes swell in slowly. | fc ≈ 80–250 Hz, only the fundamental plus 1–3 harmonics | −15.9 dBFS, crest 12 dB |
| H | 231.6–247.6 | Gated pattern reopening; hard edit at 247.6 | peaks 0.2 → 8 kHz at the end | −12.7 |
| V2 | 248.5–266.3 | **Narration outro** (same voice) | as V1 | −14.8, corr 0.62 |

**Plain answer about 0–62 s and 248–267 s.** They are not the patch, and not the patch through effects. They are the
presenter talking: a different source, recorded with room sound, and no synth underneath. The synth is the
near-mono middle section, 63.4–247.6 s. The ~2 dB level rise after 123.5 s is the drum machine; the bass itself
does not change. The quiet stretch at 120–125 s is the D/E boundary (dark filter, then drums); the one at 224–231 s
is regime G.

## 2. Sequence

* **Tempo:** step = **156.45 ms** (folding the pitch track gives a pattern of 1.2516 s / 8 steps;
  `score.py` gives 156.45 ms). That is **95.9 bpm in 16th notes**. The kick lands every 4 steps (625.8 ms, which
  confirms the 96 bpm quarter note). Confidence: high, ±0.05 ms per step. One clock runs through the whole
  recording: the grid phase is the same in every section (step boundaries at t = k·0.15645 s, ±5 ms).
* **Pitch pattern: 8 steps, unchanged for the whole recording.** Checked bar by bar from 63.5 to 247.4 s. The only
  deviations are voice-overs, kick contamination and octave errors in the darkest parts; autocorrelation and
  harmonic checks resolved those octave errors back to the same pattern.

| step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| note | F#1 | C3 | F#1 | F#2 | C2 | F#2 | F#2 (tie) | D#1 |
| Hz (measured) | 45.43 | 129.35 | 45.43 | 91.06 | 64.40 | 91.06 | 91.06 | 38.40 |
| MIDI (12-TET) | 29.7 | 47.8 | 29.7 | 41.7 | 35.7 | 41.7 | 41.7 | 26.8 |
| cents re A440 | −31 | −19 | −31 | −27 | −27 | −27 | −27 | −22 |

  The whole instrument sits about **25 cents flat of A440**. The intervals are accurate to ±10 c: octave +4 c,
  tritone F#→C 603 c, D#1 −291 c.
* **Slides:** none. The period changes from one cycle to the next (113.6–115.0 s), so there is no glide.
  **Ties:** steps 6→7 (F#2→F#2) run continuously; the oscillator does not restart.
  **Rests:** the oscillator never stops. "Rests" are steps where the LPG gate is low, so the note continues dark.
* **Gate (LPG) pattern: 16 steps**, two bars of the pitch pattern. It is the same in sections B, E (from 149 s),
  F, G and H. Step 0 is the first F#1 of the pitch pattern; the 16-step cycle starts at 79.79 + 2.5032·n s.

| 16-step | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| gate | ON | off | ON | off | ON | hold | off | ON | hold | hold | off | ON | off | ON | hold | off |
| note | F#1 | C3 | F#1 | F#2 | C2 | F#2 | F#2 | D#1 | F#1 | C3 | F#1 | F#2 | C2 | F#2 | F#2 | D#1 |

  Folded median cutoff change within each step (79.5–99.8 s), in octaves: +0.6 −2.7 +0.6 −2.6 +0.7 −0.1 −3.2
  +0.5 | 0.0 0.0 −2.0 +1.0 −1.9 +1.0 +0.1 −0.7. Gate length is a full step: the cutoff starts to fall right at the
  boundary of an "off" step.
* **Accents:** none detectable. The level stays the same on every step (±0.5 dB). The peak cutoff differs by gate
  position by ≤0.3 oct, with no consistent sign; the knob setting dominates (`gates.py`).
* **Does the pattern change?** The pitch pattern never changes. The gate pattern is present in B, E (from 149 s),
  F, G and H. It is absent in A (static open). In C and D every step gets a small ping instead (−0.3 to −0.7 oct
  within the step). The player changes the LPG offset and response by hand, not the sequence.

## 3. Source waveform

These are measured where the gate is most open (fc > 7 kHz; 6-period windows; frames at 79–99, 104–123 and
232–247 s). Values are dB re H1:

| k | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 10 | 12 | 16 | 20 | 24 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| F#2 (91 Hz) | 0 | −10.2 | −14.6 | −19.3 | −21.1 | −22.8 | −22.7 | −23.4 | −24.0 | −25.2 | −31.8 | −29.3 | −32.9 |
| C3 (129 Hz) | 0 | −10.7 | −15.4 | −19.2 | −19.0 | −19.4 | −19.2 | −21.0 | −25.2 | −27.3 | −26.0 | −28.7 | −27.4 |
| all notes (`score.py`) | 0 | −10.2 | −13.9 | −18.4 | −20.0 | −22.4 | −22.9 | −24.0 | −24.5 | −25.8 | −30.1 | −29.7 | −31.6 |
| pure saw (1/k) | 0 | −6.0 | −9.5 | −12.0 | −14.0 | −15.6 | −16.9 | −18.1 | −20.0 | −21.6 | −24.1 | −26.0 | −27.6 |

* **A sawtooth: every harmonic present, odd and even**, falling about 1/k from k=2 on. Its **fundamental stands
  about 4–5 dB above** what a pure saw would give: re 1/k, k≥2 sit at −3…−8 dB with a shallow dip at 300–700 Hz.
  The waveform matches: a fast-rising ramp, a sharp fall, then a flat stretch about 40 % of the period long
  (114.45 s, 85.70 s). That looks like a saw with a dead or clipped portion, or bass-heavy coupling.
  Confidence: medium. The +4–5 dB on H1 is the same on all 5 notes and in all regimes, so it is in the source, but
  it could be the module's or the video's EQ.
* **No sub-oscillator:** the level at f0/2 is −29 to −36 dB re H1, which is window leakage.
  **No detuned second oscillator:** in the static regime (66–70 s, 78 frames, tied F#2) the harmonic amplitudes
  vary by only 0.2–0.5 dB std. Equal-level detuning would beat by tens of dB.
  **No noise** in the synth. **No fold or FM signature.**
* Small narrow ticks (about 1 ms after edges, around −40 dB) are visible in the high band when the filter is closed.
  These are probably AAC pre-echo or edge feedthrough; I ignored them by fitting only down to −30 dB below the peak.

## 4. The gate's filter

| quantity | value | where / confidence |
|---|---|---|
| Type | **2-pole resonant low-pass**. A 2-pole model fits the harmonic envelope to 1.4–1.9 dB rms. | all clean sections; high |
| Roll-off above fc (filter alone, saw removed) | **−13 dB/oct** (IQR −12.4…−14.0). The output spectrum therefore falls about −19 dB/oct. | 66–70 s, 119–123 s, 84–89 s, measured between 2 and 8 × fc; high. (`score.py` gives −18 over all frames because it includes transients; compare like with like.) |
| Resonance | **Q ≈ 4.8** (median; IQR 4.0–5.7; p10–p90 2.8–6.7), so the **peak is +12…+14 dB** over the passband. Model-free bump re the passband below it: 12.9 dB (fc≈1.4–2 kHz), 12.3 dB (gated), 9.6 dB at fc≈300 Hz. | high. Q is roughly constant from 0.3 to 10 kHz, slightly lower (3.4–4) at fc < 800 Hz. |
| Which harmonic is boosted | Whichever lies within fc·(1 ± 1/(2Q)), a band about 0.2 × fc wide. At fc = 1.4 kHz on F#1 that is about 6 harmonics near the 31st; at fc = 300 Hz on C3 it is the 2nd–3rd. The bump tracks fc exactly (peak frequency ≈ fc·√(1−1/2Q²) ≈ 0.98 fc). | |
| Self-oscillation | **None.** No non-harmonic sinusoid anywhere, including the fully closed G section and the gaps. Instead, **each saw edge "pings" the filter**: a decaying ring at fc after every falling edge (waveform at 85.80 s shows about 1 kHz ringing over 3–4 cycles; at 114.45 s about 2–3 kHz). Ring time constant τ = Q/(π·fc), about 1.5 ms at 1 kHz, which audibly matches the "wow" of the sweep. | high |
| **Overall cutoff range** | p1 85 Hz … p5 143 Hz … median 960 Hz … p95 5.1 kHz … max 11–12 kHz (85.6 and 88.2 s; above 12 kHz the AAC cutoff makes it unmeasurable) | |
| Gated sections: cutoff at gate open (90th percentile within a gate) | **median 2.1 kHz, p10 0.4 kHz, p90 6.7 kHz**. The level is set by the knob, which sweeps 0.16–11 kHz. | B and H; medium (knob-dominated) |
| Gated sections: resting cutoff (gate low, ≥90 ms after off) | **median 220 Hz, range 150–430 Hz** | B and H; high |
| Peak/rest ratio per 16-step cycle | **4.0 oct median** (1.0–5.3) | |
| Static A | 1.4–2.0 kHz, no motion within a step | 64.8–70 s |
| Mountains (C) | triangular in log-f, about **1 oct/s** up and down, 0.38 → 6.5 kHz. Periods are irregular (6.5 s, 3–4 s), so probably a hand on the knob rather than an LFO. | 104–118.5 s |
| Darkest | fc ≈ 80–250 Hz (G); 240–480 Hz (D) | |

## 5. Vactrol dynamics

**Cutoff attack** (gate on at 16-step 13, F#2, gate held for 2 steps; 15 events from B and H, `events.py`).
Octaves below the final value:

| t after gate-on | 12 ms | 20 | 30 | 50 | 75 | 100 | 150 | 200 ms |
|---|---|---|---|---|---|---|---|---|
| median | −1.13 | −0.87 | −0.59 | −0.37 | −0.19 | −0.17 | −0.08 | 0.00 |

The cutoff jumps about 70 % of the way in octaves (e.g. 230 Hz → 1.5 kHz of a final 3.2 kHz) before the first frame
at 12 ms, so the 10 % time is under 10 ms and unresolved. It then **creeps up for 150–200 ms**: 90 % (within
0.4 oct) at about 50 ms, final at about 150–200 ms. This slow creep is the "slow vactrol" you can hear: plucks keep
brightening while the gate is held.

**Cutoff decay** (gate off at 16-step 6, same pitch F#2 on both sides; 10 events). Octaves below the cutoff just
before gate-off:

| t after gate-off | 5 ms | 10 | 20 | 30 | 40 | 60 | 80 | 100 | 120 ms |
|---|---|---|---|---|---|---|---|---|---|
| median | −0.63 | −0.84 | −1.29 | −1.65 | −1.93 | −2.43 | −3.00 | −3.39 | −3.73 |
| IQR | ±0.08 | ±0.06 | ±0.1 | ±0.1 | ±0.12 | ±0.17 | ±0.19 | ±0.2 | ±0.17 |

* **Two slopes:** about −65 oct/s over the first 20 ms (τ ≈ 22 ms in Hz), then **about −24 oct/s** (τ ≈ 60 ms in
  Hz). The knee is at about −1.3 oct (40 % of the starting cutoff), and the curve flattens onto the resting cutoff.
  The first 20 ms is partly smeared by the 22 ms analysis window, so read the fast slope as "≥ 50 oct/s".
* Over all 113 decays larger than 1 oct across the recording, the rate is **median −25 oct/s, p10 −42, p90 −16**.
  The slowest single decays are about −8 to −10 oct/s (130.8 s and 145.8 s in the drum section, where hat noise is
  a confound; 237.96 s and 78.85 s). No section has a markedly slower release. **The longest tail is the full
  sweep from 10–11 kHz down to rest: about 4–5 octaves in 150–200 ms** (85.73 s, 88.24 s, 245.9–247.0 s). Every
  off-gate is one step long (156 ms), so longer tails never get the chance to develop.

**Amplitude.** The level of the note does **not** follow the gate as long as the cutoff stays above about 3 × f0.
* The fundamental (H1) sits at −11.4 dBFS, varying only 1.5 dB (p5–p95), while the cutoff moves over 6 octaves
  in B, C and H.
* The slope is **+0.4 dB of H1 per octave of cutoff**.
* Total level is −12.9 dBFS in A, B, C, D and H alike.

So in this playing the gate behaves as a **low-pass gate in low-pass mode**: brightness moves and loudness does not.
* The level only gates in **section G** (224–231.5 s), when the offset is turned down so far that the cutoff reaches
  the fundamental. There the level follows the cutoff at about **+11 dB per octave**, which is the 2-pole slope.
  That is the "both" behaviour, arriving only at the bottom of the range.
* Measured amplitude decays at gate-off in G (13 events, `score.py`; the three clean same-pitch events are at
  225.91, 228.42 and 230.92 s):

| | −6 dB | −10 dB | −20 dB | −30 dB |
|---|---|---|---|---|
| median (`score.py`, 13 events) | 15 ms | 17 ms | 57 ms | 89 ms |
| clean events | 10–58 ms | 14–66 ms | 46–106 ms | 88–126 ms |

  **Two slopes:** about 0.65 dB/ms to −10 dB (τ ≈ 13 ms), then about 0.27 dB/ms (τ ≈ 32 ms). The knee is near
  −10 dB. Then the level sits at a floor of −25 to −40 dB below the note while the gate is low, until the next gate.
* Amplitude swells in G (gate on, 227.01 and 229.51 s): from −45/−38 dBFS up to −17/−14 dBFS, with 10 %/50 %/90 %
  of the dB rise at 4–16 / 42–54 / 142–184 ms. That is a slow, audibly "blooming" attack. When the gate was not
  fully closed (224.51 s) the same rise took 2/4/10 ms.
* **Memory effect:** not measurable. Peak cutoff by gate type (1-, 2- and 3-step gates, first gate after a rest
  versus later ones) differs by ≤0.3 oct with no consistent sign, and slow knob moves (up to 1 oct/s) swamp any
  effect. If one exists, it is smaller than about 0.3 oct.

## 6. Level and tone

| section | RMS dBFS | peak dBFS | crest dB | L/R corr | S/M dB |
|---|---|---|---|---|---|
| voice intro 0.5–62.2 | −14.9 | 0.0 | 14.9 | 0.57 | −5.6 |
| A static 63.6–73.4 | −12.8 | −3.2 | 9.6 | 0.99 | −18.1 |
| B gated bright 79–99.8 | −12.9 | −3.9 | 9.0 | 0.99 | −18.0 |
| C per-step + sweeps 104–118.5 | −12.9 | −4.2 | 8.7 | 0.99 | −18.2 |
| D dark static 118.6–123.4 | −12.7 | −4.2 | 8.4 | 0.99 | −18.1 |
| E drums + synth 124–221 | −10.8 | 0.0 (kick clips) | 10.8 | 0.99 | −20.3 |
| G fully closed 224.4–231.5 | −15.9 | −3.8 | 12.0 | 0.99 | −17.7 |
| H gated reopen 231.6–247.5 | −12.7 | −2.8 | 9.9 | 0.99 | −17.9 |
| synth-only, all (`score.py` cache) | −13.0 | −3.5 | 9.5 | 0.99 | |

LTAS in 1/3 octaves, dB re the loudest band (always 99 Hz for the synth):

| Hz | 31 | 39 | 50 | 62 | 79 | 99 | 125 | 157 | 198 | 250 | 315 | 397 | 500 | 630 | 794 | 1k | 1.26k | 1.6k | 2k | 2.5k | 3.2k | 4k | 5k | 6.3k | 8k | 10k | 12.7k | 16k |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| A static | −18 | −1 | −4 | −4 | −4 | 0 | −3 | −13 | −6 | −7 | −16 | −12 | −13 | −14 | −12 | −10 | −10 | −11 | −15 | −27 | −32 | −39 | −45 | −51 | −56 | −59 | −61 | −65 |
| B gated bright | −18 | −1 | −4 | −4 | −3 | 0 | −3 | −11 | −7 | −8 | −14 | −11 | −12 | −13 | −12 | −12 | −16 | −17 | −15 | −18 | −19 | −21 | −23 | −25 | −28 | −32 | −40 | −51 |
| C sweeps | −18 | −1 | −4 | −4 | −4 | 0 | −3 | −14 | −8 | −8 | −14 | −11 | −10 | −12 | −10 | −10 | −13 | −14 | −14 | −18 | −20 | −22 | −24 | −27 | −33 | −43 | −50 | −58 |
| D dark | −19 | −2 | −4 | −4 | −4 | 0 | −2 | −11 | −5 | −2 | −5 | −3 | −14 | −23 | −27 | −32 | −39 | −45 | −48 | −55 | −59 | −63 | −65 | −65 | −64 | −63 | −62 | −66 |
| G closed | −15 | −1 | −2 | −5 | −2 | 0 | −6 | −14 | −8 | −9 | −17 | −21 | −30 | −39 | −42 | −45 | −52 | −57 | −58 | −61 | −62 | −62 | −62 | −61 | −61 | −61 | −61 | −64 |
| H reopen | −19 | −3 | −5 | −5 | −4 | 0 | −3 | −10 | −6 | −8 | −12 | −10 | −10 | −13 | −12 | −12 | −15 | −19 | −17 | −22 | −24 | −24 | −29 | −31 | −31 | −41 | −52 | −63 |
| E drums | −15 | −3 | 0 | −5 | −3 | −2 | −6 | −9 | −5 | −7 | −15 | −15 | −17 | −17 | −16 | −15 | −18 | −19 | −18 | −21 | −20 | −22 | −21 | −20 | −20 | −20 | −23 | −31 |
| voice | −52 | −48 | −44 | −40 | −34 | −17 | −14 | −15 | −9 | −3 | −3 | −4 | 0 | −4 | −6 | −7 | −6 | −7 | −8 | −9 | −12 | −13 | −14 | −16 | −20 | −27 | −36 | −45 |

* **Noise floor:** −66 dBFS in 4–12 kHz during G, which is about −61 dB re the loudest band. The edit gaps are −71 dBFS.
* **DC:** +0.002 (about −54 dBFS); negligible.
* **Saturation:** the synth never clips (peaks −2.8…−4.5 dBFS). The only nonlinearity hint is the flat portion of
  the waveform and the +4–5 dB fundamental (section 3). Loud-versus-soft notes cannot be compared because the level
  is constant. The kick in E does clip (0 dBFS, flat tops), but that is the drum machine or the mix.
* The L channel is about 1.8 dB hotter than R on the synth, and S/M is −18 dB. That is an imbalance plus AAC
  joint-stereo noise, not an effect.

## 7. Stereo / effects

* **Synth: dry and mono** (corr 0.99, S/M −18 dB in every section). No reverb tail: when the gate closes in G, the
  level drops 25–35 dB in about 100 ms and then sits on the harmonic floor of the still-sounding fundamental, with
  no diffuse decay. No delay either: band-flux autocorrelation shows only grid-multiple peaks (0.78, 1.1, 1.25,
  2.5, 5.0 s), which belong to the pattern. Confidence: medium-high, because the steady sequence makes short delays
  hard to rule out below about −30 dB.
* **Voice (intro, outro, voice-overs):** wide (corr about 0.6) with room ambience. It is not part of the patch.

---------------------------------------------------------------------------------------------------------------------

## TARGETS FOR THE RED PANEL

Scorer: `python3 /tmp/claude-0/s/837901047886/scratchpad/ref/score.py ours.wav --ref`. It reads mono or stereo WAV
and resamples to 48 kHz. The reference cache is `ref_cache.json`, measured on the synth-only spans 63.6–74.4,
75.7–77.9, 78.6–99.9, 104–123.4 and 221.3–247.5 s. Render a sequenced bass line of at least 20 s. For a fair
comparison, render a mix of settings like the reference (static open, gated bright, gated dark), or score one
setting against the matching reference excerpt by running the scorer on `ref-*.wav`. If the scorer warns about weak
coherence on very dark renders, pass `--step-ms`.

| # | quantity | reference value (range across recording) | tolerance to aim for | how to measure on a render |
|---|---|---|---|---|
| 1 | step tempo | 156.45 ms/step = 95.9 bpm (16ths) | ±0.5 bpm | `TEMPO` |
| 2 | pitch pattern (8 steps) | F#1 C3 F#1 F#2 C2 F#2 F#2(tie) D#1; 45.4/129.4/45.4/91.1/64.4/91.1/91.1/38.4 Hz; ≈25 c flat | same notes; ≤30 c mean error after rotation | `PATTERN` (rotation-aware) |
| 3 | gate pattern (16 steps) | ON 0,2,4–5,7–9,11,13–14; off 1,3,6,10,12,15; gate = 100 % of step | identical | visual: `fc` per step, or the per-step fold in `fold16.py` |
| 4 | glide / accent | none / none | none | `PATTERN` consistency ≈1; H1 spread ≤2 dB |
| 5 | source harmonics (open) | dB re H1, k=2…8: −10.2 −13.9 −18.4 −20.0 −22.4 −22.9 −24.0; ~1/k beyond | rms diff k2–24 ≤ 2 dB | `HARMONIC PROFILE` rms |
| 6 | sub / detune / noise | sub ≤ −29 dB; harmonic std ≤ 0.5 dB on a held note; no noise | same | `source.py` check (manual) |
| 7 | filter order | 2-pole; filter roll-off −13 dB/oct (output −19 dB/oct) | ±3 dB/oct (scorer reports −18 ± 3 over all frames) | `roll-off above fc` |
| 8 | resonance | Q 4.8 (IQR 4.0–5.7), boost +13.5 dB; lower (Q≈3.5–4, +10 dB) when fc < 800 Hz; never self-oscillates | Q ±0.35 oct, boost ±2.5 dB; no self-oscillation | `Q median`, `resonant boost` |
| 9 | cutoff distribution | p5 143 Hz, median 960 Hz, p95 5.1 kHz; extremes 80 Hz … 11–12 kHz | ±0.5 oct per percentile, but only for a render that uses the same mix of settings | `cutoff p5/median/p95` |
| 10 | cutoff at gate-open | median 2.1 kHz, p10 0.4k, p90 6.7k (knob); must be able to reach ≥ 10 kHz | ±0.5 oct at the same knob position; max ≥ 10 kHz | `cutoff per-step max`, `fc_open_p90` |
| 11 | resting cutoff, gate low | 150–430 Hz (median 220 Hz) with the knob mid-range; fully down ≈ 80–150 Hz | ±0.5 oct | `cutoff per-step min (rest)` (B/H-like render) |
| 12 | cutoff attack | oct re final: −1.1 @12 ms, −0.87 @20, −0.59 @30, −0.37 @50, −0.19 @75, −0.08 @150, 0 @200 | ±0.2 oct at each point | `cutoff attack` row |
| 13 | cutoff decay | −1.3 oct @20 ms, −1.9 @40, −2.4 @60, −3.0 @80, −3.7 @120 ms; median slope −24 oct/s (p10 −26 … p90 −17); 4–5 oct in 150–200 ms | slope ±0.5 oct (factor 1.4); keep the fast-then-slower shape | `cutoff decay rate` |
| 14 | level vs cutoff (fc > 3 f0) | H1 constant: +0.4 dB/oct, spread 1.5 dB | ≤1 dB/oct, spread ≤3 dB | `H1 dB per octave`, `H1 spread` |
| 15 | level vs cutoff (fc ≈ f0…3 f0) | ≈ +11 dB/oct; gate closes 20–35 dB | ±3 dB/oct | `score.py ref-dark.wav` against `score.py ours_dark.wav` |
| 16 | amplitude decay (closed only) | −6 dB 15 ms, −10 17 ms, −20 57 ms, −30 89 ms; two slopes, τ ≈ 13 ms then 32 ms, knee ≈ −10 dB | ±0.5 oct each | `amp decay to …` (needs a closed render) |
| 17 | amplitude swell (closed) | 10/50/90 % of dB-rise at 4–16 / 42–54 / 140–185 ms | ±50 % | `ampev.py` on a G-like render |
| 18 | level | RMS −13.0 dBFS, peak −3.5, crest 9.5 dB (synth only) | crest ±2 dB (absolute level is just gain) | `LEVEL` |
| 19 | LTAS | see section 6 / `ref_cache.json` | rms diff ≤ 4 dB, 40 Hz–12 kHz, for a comparable setting | `LTAS rms difference` |

**Reference excerpts** (48 kHz, 16-bit, mono, in `/tmp/claude-0/s/837901047886/scratchpad/ref/`):
* `ref-dark.wav` = 224.0–232.0 s: fully closed, level gating, slow swells.
* `ref-open.wav` = 79.8–89.8 s: gated, brightest and most resonant, sweeps to 11 kHz.
* `ref-tail.wav` = 235.5–247.5 s: gated reopening, long 4–5 octave downward sweeps from up to 8 kHz.

None of them contains voice or drums.

**Caveats.**
* Everything above 12–15 kHz is AAC-limited.
* The 2-pole fit is poor during the first ~20 ms of a decay; read the fast decay slope as "≥ 50 oct/s".
* Cutoff values below ~2 × f0 (section G) rest on 1–3 harmonics, so treat them as ±0.5 oct.
* The amplitude-decay figures come from one section only (G, 13 events).
* No measurement here separates a module "decay" knob from the cutoff offset; the release rate looked the same in
  every section.
