# LPG – the low pass gate with its slow vactrol

Files: `firmware/red-panel/rp_lpg.c` (the module), `tests/native/test_lpg.c` (44 checks + benchmark), this note.
Contract issues: none – `rp_lpg_in` and the four functions in `rp.h` were enough. Two remarks for the VOICE agent are
at the end.

## What it is

A behavioural model of a 292-style low pass gate: one vactrol whose resistance sets the cutoff *and* the level of a
gentle 2-pole stage. Everything that makes the sound is in the vactrol's timing, so that is where the model spends its
detail; the filter is a clean zero-delay-feedback 2-pole. Nothing is copied from any product or published code; the
circuit behaviour follows what is publicly known of the 292 (e.g. Parker & D'Angelo, DAFx-13) and of CdS photocells.

## The vactrol model (quote this in the manual)

A vactrol is an LED facing a cadmium-sulphide photoresistor (LDR). The LED is instant. The LDR is not: light frees
charge carriers within a millisecond, but they recombine slowly – quickly while there are many, ever slower as they
get fewer – and deep "traps" that filled while it was lit keep feeding carriers back afterwards.

State per track: `x` = carrier density (0 dark … 1 fully lit, limited to 1.5), `q` = strike charge not yet poured in,
`m` = memory (trap filling, 0…1). Per sample (dt = 1 / sample rate):

```
cv'  = cv smoothed with 0.4 ms                        (the control arrives once per chunk)
q -> x:   x += q * dt / 0.5 ms                        a strike: 90 % of its charge is in after 1.2 ms
attack    (x < cv'):  dx/dt = (cv' - x) / 1 ms
release   (x > cv'):  dx/dt = -(x - cv') * (C + (1 - C) * x) / T * (1 - B * m)        C = 0.06, B = 0.6
memory:   dm/dt = (min(x, 1) - m) / 250 ms  while x > m,   / 1.5 s  while x < m
T = 1.6 ms * 2^(6 * decay)                            decay 0: 1.6 ms, 0.5: 12.8 ms, 1: 102 ms
```

Why this release law:

- `(1 - C) * x²` is bimolecular recombination (a free electron needs a free hole: rate ∝ density²). Alone it gives
  `x(t) = 1 / (1 + t / T)`: a hyperbola, not an exponential. Half the light is gone after T, but 10 % is still there
  after 9 T. This is the "fast initial drop, long tail" of a real vactrol, and it is why an LPG pluck never sounds like
  an envelope generator into a VCA.
- `C * x` is the plain exponential end (time constant T / C ≈ 17 T), so the gate does close completely.
- The instantaneous time constant is `T / ((C + (1 - C) x)(1 - B m))`: it grows steadily from T (bright) to 17 T (dark).
- `(1 - B * m)`: a full memory makes the release 2.5× slower. A bare strike lights the cell for a few ms and fills
  almost nothing; a note held for half a second fills 86 % of it. Fast repeated strikes add up, so busy patterns
  ring a little longer than single hits – as on the real thing.
- A strike is released only once its charge is in (`release *= max(0, 1 - 4 q)`), so the peak does not depend on DECAY.

The LDR's resistance follows a power of the carrier density. From `x` (tables of 513 points, built at init, linear
interpolation, one pair per mode):

```
cutoff   LOWPASS  fc = S(x) + 1500 Hz * x          S(x) = 60 kHz * x³ in series with 40 kHz  (24 kHz at x = 1)
         COMBO    fc = S(x) + 5000 Hz * x
         GATE     fc = 10 kHz + 15 kHz * min(x, 1)
level    A(x) = x² (1 + a²) / (x² + a²), at most 1     a = 0.03 LOWPASS, 0.45 COMBO, 1.0 GATE
```

- The cube makes the cutoff fall three times as fast (in octaves / dB) as the light, the level law at most twice:
  brightness goes first, loudness follows. In COMBO, x = 0.5 means the cutoff is down to 8.8 kHz (−1.3 octaves) but the level only −3.6 dB.
- The small linear term keeps the cutoff from racing through the fundamental near the end, so the last part of a
  note fades by the soft level law, not by a 12 dB/octave chop.
- LOWPASS has (almost) no level law: the note gets quieter only because the filter closes over it. The tiny `a` just
  guarantees silence when shut (a 2-pole alone would still leak sub-bass).
- GATE is close to a square-law VCA; its cutoff only moves in the top octave ("a little duller when quiet").
- cutoff is limited to 0.46 × sample rate (so "open" is 20.3 kHz at 44.1 kHz, 22 kHz at 48 kHz, 24 kHz at 96 kHz).

## The gate

TPT / zero-delay-feedback state variable 2-pole, low-pass output, `g = tan(π fc / sr)` from the table per sample.
Damping `k = 2 * 2^(-5.32 * reso)`: 2 = two coincident real poles (the unity-gain Sallen-Key stage, a gentle
12 dB/octave with a soft knee) down to 0.05 (Q = 20, a long ring, never self-oscillating). The part of the damping the
feedback takes away is scaled by `1 / (1 + 0.25 * bp²)` (bp = last band-pass sample): loud resonance damps itself the
way a saturating feedback amplifier would; at reso 0 the term vanishes and the filter is perfectly linear. The division
this needs is merged with the filter's own, so there is one division per sample. Output: soft knee above |1|
(`2 - 1/v`), so the module never puts out more than ±2 whatever the input; below full scale it is untouched.
A mode change crossfades cutoff and level curves over 5 ms; `reso` is smoothed with 2 ms.

`rp_lpg_glow()` = `min(x, 1)` at the end of the last chunk: the lamp, and exactly what the sound is doing.

## Measured (tests/native/test_lpg.c, 48 kHz unless noted)

| | |
|---|---|
| Ring time T60, COMBO, 220 Hz saw, strike 1.0 | decay 0: **39 ms** · 0.25: 98 ms · 0.5: **275 ms** · 0.75: 770 ms · 1.0: **2.16 s** |
| same, LOWPASS / GATE | 52 / 393 / 3145 ms and 48 / 325 / 2446 ms (decay 0 / 0.5 / 1) |
| by pitch (COMBO, decay 0.5) | 55 Hz 373 ms · 110 Hz 322 ms · 440 Hz 221 ms · 1760 Hz 137 ms (high notes die sooner, as on the real one) |
| Attack to 90 % of the peak | strike 1.0–1.25 ms · cv step 2.25–2.75 ms |
| Brightness before loudness (COMBO, decay 0.8) | centroid halves in 70 ms, level −6 dB after 84 ms; centroid 3.8 kHz → 0.37 kHz by −40 dB |
| Not one exponential | level time constant 118 ms (−10…−20 dB) → 154 ms (−40…−50 dB) |
| Memory (time to −40 dB, decay 0.5) | bare strike 164 ms · 20 ms gate 168 ms · 500 ms gate 254 ms |
| Modes, 20 ms → 600 ms after a strike, decay 1 | LOWPASS centroid ÷8.8, level −3.9 dB · COMBO ÷6.7, −18.8 dB · GATE ÷1.6, −24.6 dB |
| Closed | digital silence (−600 dB) 4 s after a strike at decay 0.5; −185 dB 11.5 s after a held note at decay 1 |
| Resonance peak re. passband (noise, cv 0.4 → 4.1 kHz) | reso 0: −6 dB · 0.5: +9.5 dB · 1.0: +22.6 dB, at 4125 Hz |
| reso 1 + full-scale white noise, 10 s, 44.1 / 48 / 96 kHz, all modes | peak ≤ 1.85 |
| Sample rates | T60 274.4 / 274.8 / 274.8 ms at 44.1 / 48 / 96 kHz |
| Chunk sizes 1 / 7 / 32 | identical to −126 dB (all smoothing runs per sample) |
| Torture | 3 M samples of random / out-of-range / NaN / inf parameters: no NaN, peak 1.78 |

## CPU

Per sample: ~45 float operations, 1 division, 2 table interpolations, no `vd_*` call. Per chunk: `vd_exp2` only when
`decay` or `reso` changed. Tables: 6 × 514 floats = 12 kB, shared by all tracks; state 64 bytes per track.
Native benchmark (Xeon 2.3 GHz, clang -O2, no sanitizers): **13.5 ns per sample per voice** = 0.5 % of a core for
8 voices at 48 kHz (19.8 ns with ASan/UBSan as `run.sh` builds it). Run it alone: `build/native/test_lpg bench`.

## Decisions

- **One state with a nonlinear rate, not two exponentials.** A fast + slow pair also gives a two-slope tail, but its
  slow part is only as loud as it was charged, so a bare strike has no tail. The recombination law gives every
  strike the long tail and needs one multiply more.
- **Tables per mode instead of circuit equations.** The 292's component-level model changes topology per mode; the
  three curve pairs give the same musical result, cost nothing per sample and can be re-voiced by changing a `#define`.
- **Strike = charge, not a voltage pulse.** `strike` is added to `q` once (in the chunk it arrives) and pours into
  the cell with 0.5 ms: no click, chunk-size independent, and strike 1.0 opens the gate exactly as far as cv 1.0.
- **T60 is specified in COMBO at 220 Hz.** Ring time depends on pitch and mode by nature (the filter closes over the
  note); LOWPASS rings ~1.4× longer than COMBO at the same DECAY.

## For the VOICE agent / integrator

- `strike`: pass velocity-scaled 0..1.5 once, in the first chunk of the note only. Strikes above ~1.0 are not louder
  (the LED saturates) but stay lit longer – a natural accent. `cv` and `strike` may be used together (a strike on top
  of a slow envelope gives the classic "ping + swell").
- A pure pluck = `cv` 0 (RP_LPG_LEVEL 0, no envelope routed) + `strike`. With an ENV → LPG route, the envelope's own
  decay should be shorter than the vactrol's or it will mask the vactrol.
- `rp_lpg_reset()` zeroes everything at once (a click if the track is sounding): use it for init / panic only.
- Output can reach ±2 with high resonance and a full-scale input (normally ≤ 1).

## Known gaps

- Not a component-level 292: no per-mode capacitor switching, no control-current-dependent attack time, one vactrol
  instead of the two slightly mismatched ones. Voiced by measurement and reasoning about the reference behaviour, not
  A/B'd by ear against the user's reference video (no audio I/O here) – `T_REL0`, `T_REL_OCT`, `REL_C`, `COMBO_A`,
  `COMBO_F1` are the knobs to turn after listening.
- The 20 ms-gate vs. bare-strike difference is small by design (memory needs ~100 ms+ to show).
- GATE with high `reso` rings at ≥ 10 kHz (rarely useful); LOWPASS / COMBO are where resonance belongs.
- A NaN / inf *audio* sample gives garbage for that chunk; the state is cleaned at the chunk's end.
- No oversampling: the feedback saturation is mild (aliasing not audible in tests, not measured formally).
