# ADR 0023 – Noise from the 266 and a 281e-style function generator with dedicated depths, not a ninth matrix source

> **Summary.** Each voice gets a noise source modelled on the Buchla 266's noise outputs (NOISE, N.COLOR) and a second envelope modelled on one channel of the Buchla 281e (F.ATK, F.DEC, F.MODE). The function generator acts through three depths of its own (F>PITCH, F>GATE, F>NOISE). It is not a ninth matrix source, because that would change the 8 × 8 matrix, and because depths that are ordinary parameters can be locked on a step.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-17 |
| Deciders | Owner (the modules); VOICE (the design); UI-CORE (the controls) |
| Relates to | `rp_mod.c`, `rp_voice.c`, `rp_params.c` (ids 49 - 56); `notes/noise-fg.md`; F1.6.9 - F1.6.12, REQ-MOD-010 - 013, REQ-PLATFORM-023, REQ-QA-014; ADR 0005, ADR 0006, ADR 0022; FUTURE-MODULES FM-03, FM-05, FM-20, FM-21 |

## Context

The owner's decision, 17 Dec 2026: "Let's integrate the Buchla source of uncertainty for noise and model 281e for the fast envelope." The 606-style kit had been built without a noise source and with one envelope per voice. Its measured misses came from those two limits: the snare was 4 to 5 dB too strong at 1.1 - 1.8 kHz, the hat's band was narrow, the cymbal 4 to 8 dB too strong at 2.8 - 4.5 kHz, and the kick started at 165 Hz (reference 226) with a click that was still 20 dB down at 26 ms (reference 10 ms), because the click and the pitch fall shared one envelope (`notes/motm-full.md` 6, SRS OI-32).

The matrix is 8 sources by 8 destinations, one bit per destination in a byte, with a 4 × 4 pad window (ADR 0006). Matrix route amounts cannot be locked per step (OI-31). The host takes 256 parameters; 18 per track are now used. The firmware must stay bit-identical for every existing sound, pattern and project, and the parameter table is append-only (ADR 0002). Players must reach every control with encoders and touch.

## Decision

1. **Noise.** One xorshift32 per track, with its own fixed seed and separate from RANDOM, through a 3-way colour switch: LOW (-3 dB per octave), FLAT, HIGH (+3 dB per octave), each a cascade of five first-order pole / zero sections computed at init, all at the same RMS. NOISE (id 49) is the level and N.COLOR (id 50) the colour. It is added after the oscillator and the wood body, at the gate's input, as a 266 into a 292 patch is. At NOISE 0 the branch does not run.
2. **Function generator.** One channel of a 281e-style generator per voice: F.ATK and F.DEC from 1 ms to 10 s (exponential scale), F.MODE TRANSIENT / SUSTAINED / CYCLE, a linear attack and an exponential-looking decay that ends on time, fired by the same events as RP_ENV_TRIG. It is separate from the Easel envelope.
3. **Dedicated depths.** The function generator reaches the voice through three appended parameters: F>PITCH (bipolar, plus or minus 48 st), F>GATE (bipolar) and F>NOISE (a VCA on the noise only). Each skips its path at its neutral value. The matrix stays 8 × 8 with its eight sources. The level is published as `ST.fg[track]` for the lamp.
4. **Controls.** SOUND gets a NOISE tab; GATE gets a FUNCTION tab beside ENVELOPE (F1 TIMES, F2 DEPTHS).
5. **Kit.** Sounds 31, 32, 33, 35 and 36 are rebuilt with them; 606 OPENHAT is kept (a better noise recipe was 10 dB too quiet).

Eight parameters are added (ids 49 to 56, RP_P_COUNT 57), under the limit of nine set for this change.

## Consequences

| Good | Bad or costly |
|---|---|
| The kick starts at 228 Hz (reference 226) and its click dies in 4 - 8 ms (reference 5 - 10); the hat's cost fell from 0.951 to 0.767 and the cymbal's from 1.518 to 0.943; the snare's 1 - 2 kHz band is fixed (-9.4 / -9.7 / -9.6 dB against -8.5 / -9.5 / -8.3) | The snare's overall cost is level with the old one (0.94 against 0.91). The open hat is not improved. MOTM FULL's loudest section is still about 2 dB under target |
| The matrix, the factory routes, the pad window and the stored format are unchanged. Sounds 1 - 30, A01 - A04 and B01 - B07 rendered bit-identical (105 renders) | A voice has two envelopes with two different homes: ENV through the matrix, the function generator through its own depths. The manual has to say so (6.10) |
| The three depths are ordinary parameters, so they can be locked per step: a deeper sweep or a longer burst on one step, which matrix amounts cannot do | A route that wants the function generator as a source for another destination (for example to FM) has no place. The kick's click came out right with ENV -> FM, so FG -> FM was not added |
| Noise and the function generator are cheap: the whole instrument measured a mean 3.7 % and a 99.9th percentile of 10.3 % of a 128-frame block in `build.sh check` | Per voice, one more generator, five filter sections and the function generator run each chunk |
| The DAW map has 18 parameters per track (187 in all) and still fits the host's 256; older project files load with the new parameters at their defaults | N.COLOR, F.MODE and F.ATK are not automatable; two screens (NOISE tab, FUNCTION tab) of controls and more manual text to maintain |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A ninth matrix source (the function generator as a row) | It changes the 8 × 8 matrix (a new row of eight routes), the pad window, the stored format and every factory route table, and it would still not be lockable per step (OI-31). `FUTURE-MODULES.md` section 4 keeps growing the matrix as the last option |
| Replacing a source (for example PULSER or PRESS) with the function generator | It breaks sounds and projects that use that source and the bit-identity of 105 renders. It takes something away to make room |
| More harmonics (a 16- or 32-harmonic bank) for the percussion | Rejected earlier for the four-encoder panel (ADR 0022). Whole-number partials also make a line spectrum, and the kit's misses were in the noise bands and in the sweep and click envelope. Not measured with 32 harmonics |
| Free partial ratios (inharmonic additive partials) | A larger change to the oscillator, with parameters and CPU per partial; it is a candidate (FUTURE-MODULES FM-22), not part of this change |
| Feeding the noise into the wood body as well | Measured on the snare: cost 1.04 with noise in the body against 1.05 without, and the body pulled the centroid down by 300 - 1000 Hz (a ringing, boxy shell). The simpler path, the gate's input, was kept |
| A dedicated FG -> FM depth | The kick's click came out right with the existing ENV -> FM route (-12.2 dB against the reference's -12). It would not have earned a parameter |
| The 266's random voltages and the 281e's quadrature mode | Left out. RANDOM already gives the stored and the smoothed voltage; each voice has one function generator channel. Both are candidates (FM-03, FM-23) |
