# THE RED PANEL – Future modules

> **Summary**
>
> - **What this is.** The owner asked for "a list of other modules for consideration only if we have time". This is that list (SRS milestone M6, requirement REQ-DOCS-011).
> - **Nothing here is in scope.** A module is started only when M0 to M5 are done and the owner approves it (S6.1.2.1).
> - **How it is ranked.** Score = value x 2 - effort - risk. Higher is better. The top three are FM-01, FM-02 and FM-03.
> - **The two-effects rule.** The owner said: only a spring reverb and a levelling amplifier. Anything that would be a third effect is marked **OUT** and is not ranked, unless the owner changes the rule.
> - **Names.** Product names say what inspired an idea. Nothing would be copied.
> - **Checked.** On 16 Dec 2026 against the final contract (`rp.h`): 8 sources, 8 destinations, 9 effect parameters, and the CPU numbers measured in the notes. The track parameter count was 48 then; it is **57** now (SERIES, then the eight noise and function generator parameters, appended on 17 Dec).
> - **Done 17 Dec 2026.** The noise source (FM-20) and the second, fast envelope (the function generator, FM-05 and the envelope half of FM-21) are built: `notes/noise-fg.md`, manual 6.9 and 6.10, ADR 0023. What is left of them is listed as candidates in section 2.1.
> - **Added 17 Dec 2026.** Five candidates, FM-19 to FM-23, taken from the measured misses of the 606-style kit and the velocity workaround of MOTM FULL (section 2.1). Candidates only.

## 1. How to read the table

| Column | Meaning |
|---|---|
| **Value** | 1 to 5. How much it adds to a West Coast instrument that already has this voice. |
| **Effort** | 1 to 5. 1 = about two agent-hours. 3 = about half a day. 5 = more than a day. |
| **Risk** | 1 to 3. CPU cost, contract change, UI space, or instability. |
| **Score** | Value x 2 - effort - risk. |
| **Fit** | How it plugs into the existing contract (`rp.h`). |

What "fits the contract" means today:

- The matrix has exactly 8 sources (ENV, MOD, RANDOM, PULSER, PRESS, KEY, SVS, PRESET) and 8 destinations (PITCH, SCAN, WIDTH, FOLD, FM, LPG, M.RATE, PAN), stored as one bit per destination in a byte (`mtx_on`). It is unchanged since the first design. **Adding a ninth source or destination changes the stored format and the 8 x 8 grid.** Cheap additions therefore *replace or extend what an existing source does*, or add parameters only.
- Parameters are append-only (`enum rp_param`; there are 57 today, `RP_P_COUNT`). New parameters go at the end. Each new parameter is lockable in the sequencer for free.
- **Two limits found in the build.** The host accepts 256 parameters: 43 are fixed, which leaves 26 per track for DAW parameters (`notes/platform.md`); 18 are used since 17 Dec. And `rp_keys_cfg` has **no reserve byte left**: `midi_mode` and `motion` used the last ones, so a new keyboard setting needs a format version and a migration test.
- CPU is the tightest budget: 8 voices already carry 8 partials, a folder, a wood body and a gate each. **Measured on 16 Dec 2026** (`notes/osc.md`, `notes/lpg.md`, `notes/fx.md`, `vibe-check`): oscillator 14.2 / 35.7 / 45.9 ns per sample per voice for the three folder settings measured, gate 13.5 ns, spring 38.5 ns (521 instructions), leveller 20 ns (157 instructions). `vibe-check` on the build machine: mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % of a 128-frame block, against a 25 % budget. There is room for one more small voice stage, not for twelve filters per voice. No device number exists (SRS OI-10).

## 2. Ranked candidates

| Rank | ID | Module (inspiration) | What it adds | Value | Effort | Risk | Score | Fit |
|---|---|---|---|---|---|---|---|---|
| 1 | FM-01 | **Krell-patch generator** | One button makes a track play itself: random pitch, random envelope times, self-cycling | 4 | 1 | 1 | 6 | **Partly done:** the factory sound KRELL BLIP exists (a self-cycling envelope re-strikes and each cycle draws a new random pitch and scan; measured sane, never auditioned). What is left is the one-button generator. No DSP. Matrix routes that already exist (RANDOM to PITCH, self-cycling envelope, PULSER). Perhaps one soft key "KRELL" that writes those settings. Note: the self-cycling envelope runs only while the gate is high (SRS OI-15), so the patch needs HOLD or a step of endless length. No CPU. |
| 2 | FM-02 | **Second gate flavour** (Make Noise Optomix style) | A faster, brighter gate response next to the slow one | 4 | 2 | 1 | 5 | One more choice in a new stepped parameter `LPG_TYPE`, appended. A second constant set in `rp_lpg.c`. No CPU change. |
| 3 | FM-03 | **Full source of uncertainty** (Buchla 266 style) | Quantised random, "stored random" with distribution control, sample and hold | 4 | 2 | 1 | 5 | Extends source RANDOM. Two or three appended parameters (distribution, quantise steps). Control rate only: tiny CPU. **Still a candidate.** The 266's noise outputs are built (FM-20); its fluctuating spread, its 2^n quantised random voltages and its stored random with a distribution control are not (`notes/noise-fg.md` 1). |
| 4 | FM-04 | **Twin oscillator mode** (Buchla 259 style) | The modulation oscillator can also be heard, with its own level, for two-oscillator tones and hard sync | 4 | 2 | 2 | 4 | Appended parameters `MOD_LEVEL`, `SYNC`. The modulation oscillator is already rendered; add a band-limited audible path. Small CPU. |
| 5 | FM-05 | **Function generator** (Make Noise Maths, Buchla 281 style) **DONE 17 Dec 2026** | Rise / fall with curve shape, cycling, end-of-rise pulse; two can interact | 4 | 3 | 1 | 4 | Extends the envelope: appended parameters for curve and a second function. A new source needs the matrix to grow (see section 4). Control rate: tiny CPU. **Done as one Buchla 281e channel per voice, with its own depths and no new matrix source** (ADR 0023, manual 6.10). Not built: quadrature mode (the pairing of channels), a curve-shape control, an end-of-rise pulse. |
| 6 | FM-06 | **Random-gate burst** (Make Noise Wogglebug style) | Wobbling, pitch-related random voltages and bursts of gates | 3 | 2 | 1 | 3 | Extends RANDOM and PULSER with an appended "woggle" parameter. Tiny CPU. |
| 7 | FM-07 | **Multistage envelope** (Verbos Multistage, Buchla 248 MARF light) | A per-track envelope of up to 8 stages with its own times; a small voltage sequencer | 3 | 3 | 2 | 1 | Extends the SVS from 5 to 8 stages with per-stage time. About 12 appended parameters. Overlaps with parameter locks, which already give per-step values. |
| 8 | FM-08 | **Scan and pan** (Verbos Scan & Pan style) | Each harmonic gets its own place in the stereo field; scanning moves the sound across it | 4 | 3 | 3 | 2 | The voice becomes stereo before the gate: two gates per voice, or pan after a mono gate with per-harmonic balance lost. About +60 % voice CPU. One appended parameter `H_SPREAD`. |
| 9 | FM-09 | **Bark filter / spectral processor** (Verbos Bark Filter, Buchla 296 style) | 8 to 12 fixed band-pass filters with a level each; a spectrum you can sculpt and scan | 4 | 4 | 3 | 1 | Per voice it is too costly (12 filters x 8 voices). As a **master** stage it would be a third effect: see FM-14. As a per-voice option, replace the wood body's resonator bank with a fixed bank mode: appended `WOOD_MODE`. |
| 10 | FM-10 | **Amp and tone** (Verbos Amp & Tone style) | A second gate type per voice with tone tilt and drive | 3 | 2 | 2 | 2 | Largely covered by FM-02 plus WOOD. Appended parameters `DRIVE`, `TILT`. Small CPU. |
| 11 | FM-11 | **Frequency shifter / balanced modulator** (Buchla 285 style) | Shifts all partials by a fixed number of Hz: clangorous, beating tones | 3 | 4 | 3 | -1 | Needs a Hilbert transformer per voice (about 8 all-pass filters): heavy. The balanced modulator half already exists as AM. Appended `SHIFT`. |
| 12 | FM-12 | **Affine sequencer** (Buchla 248 MARF, full) | Interpolated multi-stage function with two playheads | 3 | 5 | 2 | -1 | Large UI. Overlaps the main sequencer. Would need its own page: no free K key. |
| 13 | FM-13 | **Resonant pulsed filter** (Make Noise QPAS style) | Stereo multi-peak filter with "radiate" spread | 3 | 4 | 3 | -1 | Per voice: stereo voice path and four filters. High CPU. As a master stage it is a third effect. |

### 2.1 Candidates added 17 Dec 2026 (from the factory content)

The MOTM FULL work (`notes/motm-full.md`) built a 606-style drum kit and a velocity-automated sweep from the existing modules only. It hit four limits of the engine and worked around each. The kit's measured misses are the evidence below. Nobody has listened to the kit yet (SRS OI-30); if it sounds good enough, FM-20 and FM-21 are not needed. These are **candidates only**: none is in scope, and each needs the owner's go (S6.1.2.1). They are scored with the same formula and are not merged into the table above, so the first ranks stay as they were.

| ID | Module (inspiration) | What it adds | Value | Effort | Risk | Score | The measured reason, and the fit |
|---|---|---|---|---|---|---|---|
| FM-19 | **Lockable matrix amounts** | A sequencer lock lane that holds a route's amount, not only a sound parameter | 4 | 3 | 2 | 3 | MOTM FULL's hand sweep is the ENV -> LPG amount, which cannot be locked. It plays it through velocity x LPG VEL instead, so velocity became the sweep knob (0.027 oct rms per step, 0.11 at most, since the refit of 18 Dec 2026). With a lockable amount, A04 itself could carry the sweep and velocity would stay free for accents. Needs a new lane kind and a stored-format version (SRS OI-31). |
| FM-20 | **Noise source** (Buchla 266 / Make Noise style) **DONE 17 Dec 2026** | An audio-rate noise: a "noise" end on the mod oscillator's shape, or an audio-rate RANDOM | 4 | 3 | 2 | 3 | RANDOM runs at control rate, 50 Hz at most, so the 606 snare and hats are FM / AM / fold sidebands. They are grainier and more pitched than noise: the snare has 4 - 5 dB too much at 1.1 - 1.8 kHz, the hat is 5 - 7 dB low at 5.7 - 7.2 kHz, the cymbal 4 - 8 dB too strong at 2.8 - 4.5 kHz (SRS OI-32). One random value per sample is small CPU; the oscillator tests change. **Done as a per-track noise (LOW / FLAT / HIGH) mixed into the gate's input, with the kit rebuilt on it** (ADR 0023, manual 6.9; SRS OI-32 closed). |
| FM-21 | **Percussion envelope** (done 17 Dec 2026, as the function generator) **and band-pass gate mode** (still a candidate) | A second, fast decay (or a strike that also drives FM), and a high-pass or band-pass flavour of the gate | 3 | 3 | 2 | 1 | There is one envelope per voice, so the kick's click cannot die faster than its pitch fall: HF is still 20 dB down at 26 ms against 10 ms in the reference, and the kick starts at 165 Hz instead of 226. The vactrol is a low pass only, so nothing carves the low end of a hat. Related to FM-02 (a second gate flavour) and FM-05 (function generator). **The second, fast envelope is built (FM-05 / ADR 0023): the kick now starts at 228 Hz and its click dies in 4 - 8 ms. The band-pass or high-pass gate mode is not built; the vactrol is still a low pass only.** |
| FM-22 | **Free partial ratios** | Partials at ratios that are not whole numbers (an inharmonic additive series) | not scored | not scored | not scored | not scored | A candidate from the owner's question about more harmonics for percussion. It would let a hat or a bell be made by additive synthesis without FM and fold. Not designed or measured; it would add parameters and CPU per partial. |
| FM-23 | **Quadrature mode for the function generator** (Buchla 281e) | Two channels paired so that one starts as the other ends | not scored | not scored | not scored | not scored | Each voice has one channel. A later pass could pair the function generator with ENV this way (`notes/noise-fg.md` 1). Not designed. |

## 3. Out of scope under the two-effects rule

These are effects in the plain sense: they process the mix or a send. The owner's brief says **only** a spring reverb and a levelling amplifier (CON-009, ADR 0007). They are listed so the decision is visible, not as proposals.

| ID | Module (inspiration) | What it would add | Why it is OUT | If the owner changes the rule |
|---|---|---|---|---|
| FM-14 | **Master spectral processor / fixed filter bank** (Buchla 296 style) | Sculpt the whole mix in bands | A third effect on the master | Value 4, effort 3. Appended `rp_fx` parameters. About 12 filters on the stereo bus. |
| FM-15 | **Signal delay** (Buchla 277 style) | Multi-tap delay | A third effect | Value 4, effort 2. Static buffer of about 2 s at 96 kHz (about 770 kB as float stereo). |
| FM-16 | **Tape echo** | Warm echo with wow and saturation | **Explicitly out** by the "only two effects" rule | Value 4, effort 3. As FM-15 plus modulation and saturation. |
| FM-17 | **Echo with colour** (Make Noise Mimeophon style) | Stereo delay with halo and flip | A third effect | Value 3, effort 4. |
| FM-18 | **Tape / micro-sound** (Make Noise Morphagene style) | Records and granulates audio | A third effect **and** needs audio input and large buffers; changes the product | Value 3, effort 5, risk high. A different instrument. |

## 4. If the matrix must grow

Several candidates want a new matrix source (a second function generator) or destination (wood amount, harmonic spread). The matrix is 8 x 8 by decision (ADR 0006). Options, cheapest first:

| Option | Change | Cost |
|---|---|---|
| A | **Switchable source**: an appended parameter chooses what a source row carries (for example RANDOM = classic or woggle; SVS = 5-stage or multistage; `ST.svs_stage` today runs 0 to 4) | No format change. UI: one more value. |
| B | **Switchable destination**: an appended parameter chooses what a column drives (for example WOOD amount or the modulation level; WIDTH is already a destination) | No format change. Slightly harder to explain. |
| C | **Grow to 8 x 16**: `mtx_on` becomes 16 bits per source, `mtx_amt` doubles | Stored-format change with migration; the pad window needs four positions more; new ADR needed. |

Recommendation: A, then B. Use C only after the release.

## 5. Recommendation

If time is left after M5, in this order:

1. **FM-01 Krell-patch generator.** About two hours, no DSP, no CPU, strong demo value for the video.
2. **FM-02 Second gate flavour.** It also helps OI-01: if the slow model does not match the owner's reference, a second flavour may.
3. **FM-03 Full source of uncertainty.** Control rate only.

Each needs the owner's go (S6.1.2.1), an append-only contract change by the integrator, unit tests and a green quality gate.

The candidates of 17 Dec (FM-19 to FM-23) wait for the owner's listening (SRS OI-30). FM-19 helps any long piece. FM-20 and the envelope half of FM-21 are done. The band-pass gate mode (FM-21), free partial ratios (FM-22), quadrature (FM-23) and the 266's stored and quantised random voltages (FM-03) are candidates that matter if the owner's listening finds the open hat or the hats' tone wanting.
