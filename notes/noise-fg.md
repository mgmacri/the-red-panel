# NOISE and the FUNCTION GENERATOR (266 / 281e)

The owner's decision: "Let's integrate the Buchla source of uncertainty for noise and model 281e for the fast envelope."
This note covers both new modules, their parameters, how they were measured, and the 606 kit (sounds 30–35) rebuilt
with them. All numbers come from the offline renderer and analysers (tools/render/m606.py, tests/native/). Nobody has
listened to them yet. The listening checklist is at the end.

## 1. What was modelled, what was left out

**266 Source of Uncertainty: the noise section.** The 266 has three noise outputs: flat (white), −3 dB/octave (more
low end) and +3 dB/octave (more top end). Each voice gets one noise generator, with a 3-way colour switch and a level:

* **Generator.** A per-track xorshift32 (`vd_noise_next`). Its seed is fixed per track index
  (`0x2545F491·(t+1) ^ 0xA511E9B3`) and set at init, so every render is repeatable. It is separate from RANDOM's seed,
  so adding noise does not move any existing random sequence.
* **Colours.** LOW and HIGH are each a cascade of 5 first-order pole/zero sections (matched-z), computed at init from
  the sample rate:
  * poles: 20, 79.9, 289, 1144, 5681 Hz
  * zeros: 43, 150.5, 566, 2434, 16884 Hz
  * HIGH is the exact inverse of LOW (poles and zeros swapped).
* **Level.** All three colours have the same RMS (`RP_NOISE_RMS` 0.25 at NOISE = 1), normalised at init from the
  filter's impulse-response energy.

**What was left out of the 266.** The 266 also has fluctuating random voltages (smoothed, with a rate and a spread
control), quantised random voltages (2^n states) and a stored random voltage (sample and hold on a pulse), with
correlation between outputs. Our RANDOM matrix source already covers the stored voltage (RND RATE, stepped) and a
smoothed one (RND SMOOTH). It has no per-track spread or distribution control, no n-state quantisation, and no second
output that is correlated with the first. A later pass could add a QUANT control to RANDOM (2, 4, 8, 16 states, after
the smoothing) and a "spread" control (a distribution from uniform to near-Gaussian). Both would fit in RANDOM's
existing slot without changing the matrix.

**281e Quad Function Generator: one channel per voice.** It is a second envelope, independent of the Easel envelope
(ENV):

* **Times.** Attack and decay each run 1 ms … 10 s, on an exponential control law.
* **Modes.**
  * TRANSIENT: attack, then decay. It ignores how long the gate is held.
  * SUSTAINED: it holds at the top while the gate is high.
  * CYCLE: it retriggers itself while the gate is high, so it works as an LFO or clock. It stops when the gate falls.
* **Shape.** The attack is linear from the current level, so a retrigger never jumps. The decay reuses the voice's
  `dec_shape` (2^(−6·phase), normalised), so it looks exponential, like the 281's RC discharge. It reaches 0 exactly at
  the set time. The source of this shape is the 281's published behaviour: a linear charging ramp up and an
  exponential-looking release.
* **Trigger.** The FG fires on the same events RP_ENV_TRIG selects (KEY, PULSER or BOTH), so the two envelopes stay in
  step. ENV's own cycling does not fire it.
* **Left out.** The 281e's quadrature mode (channels A/B and C/D paired so that one starts as the other ends) is out of
  scope, because each voice has one channel. A later pass could pair the FG with ENV this way.

**FG_FM was not added.** The kick's click came out right with the existing ENV → FM route (−12.2 dB click against the
reference's −12, with 4–8 ms of high-frequency decay). A dedicated FM depth would not have earned a parameter. The
module adds **8 new parameters**, under the limit of 9.

## 2. Signal flow

```
        harmonic osc (H1..H8, SERIES, TILT, FOLD, FM/AM by MOD) ── WOOD body ──┐
                                                                               (+)── LPG (292-style vactrol) ── pan/level ── out
  xorshift32 (per track) ── colour (LOW −3 dB/oct | FLAT | HIGH +3 dB/oct) ── × noise gain ─┘
                                                                             ↑
       noise gain = map(NOISE) · (1 − FG_NOISE · (1 − fg))      (ramped per sample; 0 → noise not computed)

  KEY / PULSER (RP_ENV_TRIG) ──► ENV ────────► matrix (8×8, unchanged)
                             └─► FG (281) ──► FG > PITCH  (48·b·|b| st, b = 2v − 1; per chunk, the osc glides the increment)
                                          ├─► FG > GATE   ((2v − 1) · fg, added to the LPG control like the matrix LPG dst)
                                          ├─► FG > NOISE  (a VCA on the noise only, see above)
                                          └─► ST.fg[track]
```

**Where the noise enters, and why there.** A 266 → 292 patch puts the noise into the gate's signal input next to the
oscillator, so the noise is mixed after the oscillator complex and its WOOD body, just before the LPG. The other option
was to feed the noise into the WOOD body as well. That was measured on the snare: the best cost was 1.04 with noise
into the body against 1.05 without, and the body pulled the centroid down by 300–1000 Hz (a ringing, boxy shell). The
two are equal on cost, so the simpler path was kept: the body does not ring on noise. No interface of rp_osc.c or
rp_lpg.c changed.

**Bit-identity guards.** These guard skips keep old sounds bit-identical:

| condition | what is skipped |
|---|---|
| NOISE = 0 | the noise branch does not run |
| FG > GATE = 0 | nothing is added to the gate control |
| FG > PITCH at its centre (0.5) | nothing is added to pitch |

Sounds 0–29, patterns A01–A04 and the LANTERN song (B01–B07) were rendered with the old and new builds and compared:
**105 renders, all bit-identical.**

## 3. New parameters (appended after RP_SERIES; RP_P_COUNT = 57)

| id | enum | name / label | range, curve | default | format | DAW |
|---|---|---|---|---|---|---|
| 49 | RP_NOISE | Noise / NOISE | 0..1, square law on gain | 0 | "OFF", "−12.0 dB" | yes |
| 50 | RP_NOISE_COLOR | Noise Color / N.COLOR | 3 steps: LOW, FLAT, HIGH | 0.5 (FLAT) | step name | no |
| 51 | RP_FG_ATK | FG Attack / F.ATK | 1 ms … 10 s, exponential | 0 (1 ms) | time | no |
| 52 | RP_FG_DEC | FG Decay / F.DEC | 1 ms … 10 s, exponential | 0.5 (100 ms) | time | yes |
| 53 | RP_FG_MODE | FG Mode / F.MODE | 3 steps: TRANSIENT, SUSTAINED, CYCLE | 0 | step name | no |
| 54 | RP_FG_PITCH | FG > Pitch / F>PITCH | bipolar, ±48 st, 48·b·\|b\| | 0.5 (0 st) | "+27.5 st", 2 decimals under 10 st | yes |
| 55 | RP_FG_LPG | FG > Gate / F>GATE | bipolar, −100..+100 | 0.5 (0) | "+50" | yes |
| 56 | RP_FG_NOISE | FG > Noise / F>NOISE | 0..1 | 0 | percent | yes |

**SERIES is now automatable as well.** The DAW map now exposes 18 parameters per track and still fits
VIBE_MAX_PARAMS. vibe-check's Editor (10 cards) passes.

**Storage.** rp_store.c needed no change: appended parameters missing from an older file load at their defaults.
test_store checks this for files that end at RP_SERIES (49 parameters), as well as the earlier layouts, plus a round
trip.

## 4. Measurements (tests/native, at 44.1 / 48 / 96 kHz)

**Noise**

* **Colour slopes.** Third-octave bands from 50 Hz to 15 kHz stay within 0.46–0.50 dB of −3, 0 and +3 dB/oct. The fit
  of the filter itself is ±0.2 dB; the rest is estimator spread, since FLAT shows the same.
* **Level.** RMS is 0.250 ± 0.001 for all colours, and the 12 dB square law holds.
* **Repeatability and independence.** Renders repeat exactly. The cross-correlation between tracks 1 and 2 over lags
  ±64 is at most 0.008 (LOW), 0.005 (FLAT) and 0.006 (HIGH). All 8 tracks differ.

**FG**

* **Times.** The 1 ms and 10 s ends are within 10 %. The attack is linear (50 % at half time). The decay passes 50 %
  at 12–20 % of its time.
* **Modes.** SUSTAINED holds; TRANSIENT ignores the gate; CYCLE runs 10 cycles/s at 50 + 50 ms and stops with the gate.
* **Retrigger.** The slope stays bounded (no click).
* **Pitch sweep.** FG > PITCH +27.5 st sweeps from the top (223.9 Hz) down to 46.25 Hz. Each chunk's pitch is within
  0.002 st of the curve over 299 chunks. The oscillator glides its increment linearly inside a chunk, so the sweep is
  piecewise linear in segments of 0.67 ms or less. That is fine enough for a 1–5 ms click.
* **Bit-identity.** All depths at 0 give bit-identical output.

**CPU** (`sh tools/build.sh check`, the whole instrument): mean 3.7 %, 99.9th percentile 10.3 % of a 128-frame block.
Single-block peaks on this machine are noise.

## 5. The kit, before → after

Each voice was scored against the reference drums with the same metrics as notes/motm-full.md (1/3-octave shape, centroid, decay times, line contrast, peak). The command is `M606_OLD=<old m606 binary> python3 tools/render/m606.py score`. The cost combines these: 1/3-octave shape rms/3 + 2·|log2 centroid ratio| + 2·decay error + line-contrast error/4. Lower is better.

| voice | the miss | before | after | reference |
|---|---|---|---|---|
| KICK | starts too low, click too long | pitch 165 161 150 135 104 73 57 49 Hz; click HF −6/−10/−20 dB at 12/16/26 ms; decay 22/32/78 ms | pitch **228 223 198 171 119 76 56 48**; click −12.2 dB, HF **4/6/8 ms**; decay 18/30/64 ms | 226 217 202 150 100 85 56 47; −12 dB, 5/6.5/10 ms; 17/20/84 |
| SNARE | too much 1–2 kHz | 1131/1425/1795 Hz: **−3.0/−4.9/−4.2** dB; shape 2.14; cost 0.907 | **−9.4/−9.7/−9.6** dB; shape 1.61; centroid 3761 Hz; −20 dB at 128 ms; cost 0.937 | −8.5/−9.5/−8.3; 3.8 kHz; ~125 ms |
| HAT | band too narrow | 2.85–11.4 kHz: −23.4 −15.8 −10.9 −9.9 −9.7 −2.8 −8.3 (one peak at 9 kHz); cost 0.951 | **−16.1 −9.0 −6.2 −4.3 −2.1 −2.1 −5.0**; centroid 5881 Hz; −20 dB at 38 ms; cost **0.767** | −19 −11.2 −8.1 −4.4 −2.8 −0.2 −3.5 |
| OPEN HAT | (skirts) | cost 0.972 | **unchanged** (see below) | |
| CYMBAL | too strong at 3–4.5 kHz | 2.85/3.59/4.53 kHz: **−5.2/−3.5/−2.6**; shape 4.07; cost 1.518 | **−17.4/−15.7/−7.9**; shape **1.36**; centroid 5702 Hz; cost **0.943** | −13.3/−12.5/−6.2 |
| TOM | (no reference) | 196 → 93 Hz; −20 dB at 72 ms | 188 → 93 Hz (14 st by the FG); −20 dB at 56 ms | 606 toms: a short falling sine |

How each voice is built now:

* **KICK.** H1 alone. FG > PITCH ≈ +30.4 st with FG decay ≈ 196 ms at note 30 gives the 228 → 48 Hz fall. The click is
  ENV → FM 25 on a 36 ms ENV. ENV → LPG 50 in GATE mode.
* **SNARE.** A tone (H1 + H3, FM'd at an inharmonic ratio) plus FLAT noise at 0.94 that the FG opens on the strike
  (FG > NOISE 53 %, FG decay ≈ 150 ms), through the COMBO vactrol. COMBO filters the noise tail. The tone alone no longer carries the
  1–2 kHz band. The overall cost is level with the old snare (0.94 against 0.91): the main miss is fixed, and the decay
  is a little longer at −6 dB.
* **HAT.** The old additive metal body (SERIES, fold, FM and AM by a bent square) plus HIGH noise as the sizzle,
  following the owner's request to keep an additive identity. The band now spans 4.5–11 kHz instead of one 9 kHz peak.
  The low bands are 2–3 dB hot.
* **CYMBAL.** The additive series at TUNE +12 st (21 st above the old cymbal), with less fold, plus HIGH noise lifted by the FG on
  the strike, LPG RESO 0.3. The 2.8–4.5 kHz excess is gone; the band now sits 1–4 dB under the reference there.
* **OPEN HAT.** Searches with noise found a better shape (cost 0.877), but only at a peak of −17 dBFS: 10 dB quieter,
  too quiet even at LEVEL 1. The old recipe was kept. It plays as a quiet tick in the chain.
* **TOM.** The kick's recipe at note 42 with a smaller fall (FG > PITCH +14 st, FG decay 100 ms) and a little WOOD.

**MOTM FULL (C01–D03).** Only the drum tracks changed; the bass, its sweep and the drum pattern are untouched.

* **Drum track levels.** Snare 0.93, hat 0.92, cymbal 0.92 (was 0.6), open hat 0.5, kick 1.0.
* **Balance.** The drums sit 1.9–2.3 dB under the bass in the drum sections (target 2 dB).
* **Transcription.** 370 of 370 drum bars match the reference, onsets within 2.2 ms of the grid.

The loudest section is still **−19.2 dBFS RMS** against the −17 target. The true peak before the clipper is −1.8 dBFS
(sample peak −1.8), set by kick + snare hits that land together. The kick is already at LEVEL 1 and the bass sets the
balance, so the remaining 2 dB is MASTER's job, as notes/motm-full.md concluded. MASTER +2 dB would now put only about
0.2 dB of the coincident peaks into the clipper. Sounds 0–29 and the bass are bit-identical.

## 6. UI hand-off (no UI file was touched)

* **Parameter ids 49–56.** Labels as in the table in section 3: NOISE, N.COLOR, F.ATK, F.DEC, F.MODE, F>PITCH,
  F>GATE, F>NOISE. Long names: "Noise", "Noise Color", "FG Attack", "FG Decay", "FG Mode", "FG > Pitch", "FG > Gate",
  "FG > Noise".
* **Step names.** N.COLOR: LOW / FLAT / HIGH. F.MODE: TRANSIENT / SUSTAINED / CYCLE (the same list as ENV MODE).
* **Bipolar knobs.** F>PITCH and F>GATE are centred at 0.5. Draw them bipolar, with a detent at the centre.
  `rp_param_format` already prints semitones and signed amounts.
* **Suggested grouping.**
  * NOISE and N.COLOR on the SOURCES page, next to the oscillator; they are mixed into the gate's input.
  * The FG on its own page (or a second row of ENV): F.ATK, F.DEC, F.MODE, then the three depths F>PITCH, F>GATE,
    F>NOISE.
* **Status.** `ST.fg[RP_TRACKS]` (float 0..1) is appended to rp_status and written by the audio flow every chunk. Use it
  for an FG lamp like the ENV and LPG lamps.
* **Locks.** All eight parameters are ordinary parameters, so they can be locked per step. This is how the FG's depths
  get the per-step automation that matrix amounts cannot have.
* **DAW.** Automatable: series, noise, fg_dec, fg_pitch, fg_lpg, fg_noise (18 per track). The step parameters and
  F.ATK are not.

## 7. Listening checklist for the owner (build/listen/)

| file | what to listen for |
|---|---|
| `noise-fg-demo.wav` | LOW, FLAT, HIGH through the open gate and then struck. Does LOW rumble without hum, and does HIGH hiss without whistling? Then an FG pitch sweep (+24 st) at 50 ms, 200 ms and 1 s decays: smooth, no steps or zipper. Then FG CYCLE as an LFO: even vibrato and tremolo, no clicks at the turn. |
| `606-kit.wav` | Each voice four times, then the kit pattern. Kick: does it start as a punchy ~230 Hz "dmm" with a short click, not a long "tick"? Snare: is the boxy 1–2 kHz gone, with a real noise snap? Hat: wider and sizzlier, still metallic? Cymbal: less harsh at 3–4 kHz? |
| `606-kit-before-after.wav` | The old kit for 4 bars, 0.5 s of silence, then the new kit for 4 bars. Is the new kit closer to a 606 everywhere? |
| `motm-ab-drums.wav` | About 12 s of the reference with drums, silence, then ours. Compare kick weight, snare body and hat brightness. |
| `motm-full.wav` / `.m4a`, `motm-full-fx.wav` / `.m4a` | The whole chain: do the drums sit about 2 dB under the bass? Does anything pump or clip? |

**Commands**

```
sh tools/render/m606_build.sh && python3 tools/render/m606.py score|level|drums
M606_OLD=<old m606 binary> python3 tools/render/m606.py listen
```
