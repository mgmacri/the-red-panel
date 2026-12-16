# OSC – harmonic oscillator, modulation oscillator, wavefolder, wood body (`rp_osc.c`)

Owner files: `firmware/red-panel/rp_osc.c`, `tests/native/test_osc.c`, this note. No contract change was needed
(`rp.h` is used as is). Requirements: REQ-OSC-001 … 012 (SRS milestone M1 "The Voice").

Run: `sh tests/native/run.sh tests/native/test_osc.c firmware/red-panel/rp_osc.c` and
`sh tests/native/wasmcheck.sh firmware/red-panel/rp_osc.c` (warning-free). `build/native/test_osc bench` prints only
the benchmark.

## Signal flow (one independent instance per track)

```
mod osc ──┬─ FM (phase modulation by the integral of the mod wave = through-zero linear FM)
          └─ AM (crossfade to ring modulation)
8 phase-locked harmonics ── AM ── wavefolder (2x, ADAA) ── DC block 8 Hz ── wood body ── safety clip
```

`rp_osc_render(track, in, out, frames)` writes `frames` (≤ 32) mono samples, nominal peak ±1.
`rp_osc_mod_value()` = the last sample of the mod oscillator (−1..1, matrix source MOD); it runs even while FM = AM = 0.
`rp_osc_harm()` = the 8 harmonic levels in force for the display (0..1, after scan window and tilt, before the
loudness taper).

## What each input does (exact; the voice maps the panel parameters to these)

| Input | Range | Effect |
|---|---|---|
| `freq` | Hz | Principal pitch. Clamped to 0..0.49 fs. The phase increment glides linearly to it within the call: no step, no phase jump. Analogue drift is added (see Life). |
| `slider[k]` | 0..1 | Level L of harmonic k+1. Amplitude = L × (0.2 + 0.8 L) (an audio taper: half-way is −8 dB, not −6). |
| `center` | 0..1 | Scan window centre, linear over harmonic 1 (0) … 8 (1). |
| `width` | 0..1 | Window: cos² bump with half-width 1 + 7 × width harmonics; in addition it is flattened by width⁴ (width = 1 → every harmonic at 1 wherever the centre is; width = 0 → only the harmonic under the centre, and its neighbours once the centre lies between two). |
| `tilt` | 0..1, 0.5 = flat | Spectral tilt t = 2 × tilt − 1: harmonic gains step by 2^(−\|t\|) per harmonic (6 dB per harmonic at the ends), the top harmonic (t > 0) or the fundamental (t < 0) keeping gain 1. |
| `mix` | 0..1 | 0 = sliders alone; 0.5 = sliders × window; 1 = window alone. Linear in between (0..0.5: sliders → sliders × window; 0.5..1: sliders × window → window). |
| `mod_freq` | Hz | Modulation oscillator frequency (LOW / HIGH range and ratios are the voice's job). Clamped to 0..0.45 fs. |
| `mod_shape` | 0..1 | Morph sine (0) → triangle (1/3) → saw (2/3) → square (1), linear crossfades. Saw and square are polyBLEP band-limited. |
| `fm` | 0..1 | FM index = 8 × fm² (peak phase deviation / modulator frequency, sine). Held back so that the fundamental's Carson bandwidth f + (index + 1) × fmod stays under 0.40 fs. |
| `am` | 0..1 | out × (1 − am + am × m): 0 = none, 1 = balanced ring modulation (carrier −145 dB below the sidebands). |
| `fold` | 0..1 | Folder drive = 0.9 + 11.1 × fold (0 → 0.9, ¼ → 3.7, ½ → 6.45, ¾ → 9.2, 1 → 12), held back at high notes (see Folder). |
| `sym` | 0..1, 0.5 = symmetric | Offset into the folder = (2 sym − 1) × 0.35 × (drive − 0.9): no effect at FOLD = 0; even harmonics when folding. |
| `wood` | 0..1 | Crossfade dry → wood body. 0 = stage skipped, bit-identical output. |
| `wood_tone` | 0..1 | Body size: lowest mode 90 Hz × 2^(2.96 × tone), i.e. 90 Hz (big dark log) … 700 Hz (small bright block), exponential. |

## How it is built

**Sine table.** 4096 points + a quarter turn (cos = the same table a quarter on), built at init from a Taylor series in
double (no libm), linear interpolation: error ~3e-7. `vd_sin` is a parabola (−60 dB of harmonics on every partial).
Purity measured: every other harmonic 1..16 below −114 dB with one harmonic up.

**Additive core.** Not eight oscillators: Σ aₖ sin(kθ) is evaluated with Clenshaw's recurrence from ONE master phase
(one sin and one cos lookup, ~3 flops per harmonic, only up to the highest sounding harmonic). The partials cannot drift
apart, whatever FM does to the master phase. 32-bit phase accumulator (2³² = one turn).

**Nyquist fade.** Partial k fades out (smoothstep) between 0.40 and 0.47 fs of its own frequency, where its frequency
counts the FM sidebands (k (f + index × fmod) + fmod). Per segment, ramped: fading partials glide, never click.

**Loudness.** Amplitudes are divided by max(1, 0.6 × Σa + 0.4 × √Σa²) and scaled to 0.9: one full harmonic peaks at
0.85–0.9, the worst slider set at ~1.08 (before the folder's own normalisation). 8 equal harmonics are 5.9 dB below one
harmonic in RMS but far brighter, so about as loud.

**Scan window maths** (per segment): c = 7 × center; for harmonic k: d = |k − c| / (1 + 7 width);
w = cos²(π d / 2) for d < 1 else 0; w += (1 − w) × width⁴; level L = the mix formula above × the tilt gain, clamped 0..1.

**FM.** Phase offset = index × Q(φ), Q = the analytic integral of the mod wave (sine → −cos/2π, triangle → parabolic
sine, saw → parabola, square → triangle), so it is through-zero linear FM that cannot drift (no integrator, no DC):
the pitch stays exactly where it is at any index (measured worst +0.4 cent over 4 shapes × 4 indices). All partials
move together (harmonic k gets k × the offset), like modulating the core of an analogue harmonic oscillator.

**AM.** Crossfade to ring modulation, see table. The folder's half-sample input gets the mod wave interpolated.

**Wavefolder (changed, see Decisions).** A piecewise-linear transfer curve g(v), v = drive × input + offset:
g(v) = v for |v| ≤ 1; beyond, with u = |v| − 1, a periodic trapezoid of period 5 that starts on its shoulder: +1 for
1.5 units, falls with slope 2 to −1, −1 for 1.5 units, rises with slope 2 to +1, … (odd: g(−v) = −g(v)).
Output = fg × (g(v) − g(offset)), fg = 1 / (the exact peak of that curve over the input range ±1, × (1 + 0.3 × c)),
c = clamp(8 × (drive − 1), 0, 1); i.e. once folding the shoulders sit at 0.77 of full scale.

- *Antialiasing.* Only the nonlinear part N(v) = g(v) − v (zero below the threshold) is folded "properly": the
  oscillator is evaluated a second time half a sample earlier, N runs at 2x with first-order antiderivative
  antialiasing (ADAA) and an 11-tap half-band decimator (−30 dB from 0.66 fs) brings it back. The antiderivative of N is
  closed form (the trapezoid has no mean over a period, so its integral is periodic and piecewise quadratic), computed
  in double (the difference of two antiderivatives cancels badly in float); a near-zero step falls back to N at the
  midpoint.
- *Direct path.* Delayed 3.25 samples to match the cells (2 samples + a first-order Thiran allpass of 1.25 samples:
  unity gain, so FOLD = 0 is transparent in level; phase exact to 0.001 sample at 1 kHz, 0.08 at 10 kHz). Once the
  folder is engaged (c above), the direct path goes through the same 2-point means and the same half-band, so that it
  cancels the cells EXACTLY on the flat shoulders; the plain delayed copy is faded out with c. Cost of that: fold > 0
  takes at most 2 dB off at 20 kHz.
- *Offset.* What the offset alone puts out, N(offset), is subtracted (with the offset delayed like the signal), so
  silence in = silence out and SYM moves do not thump; the DC blocker (8 Hz) removes the rest.
- *High notes.* The drive is limited to 1 + (0.5 fs / f_top − 1) × 2.5 / π, f_top = amplitude-weighted mean harmonic
  number × (f + index × fmod) (+ fmod with FM / AM): a folded tone is roughly a phase modulation of index
  (π / 2.5) × (drive − 1), and its spectrum must fit under ~0.5 fs. A very high note cannot have many folds.
- *Skipping.* At FOLD = 0 (drive 0.9, the hottest slider set 1.08 × 0.9 < 1 stays in the linear zone) and nothing left in
  the decimator for 8 samples, only the delay runs.

**Wood body.** Four two-pole resonators (bandpass, numerator 1 − z⁻², peak gain = mode gain) at 1 : 1.58 : 2.76 : 5.40 ×
f₀ (a box plate mode + the free-bar partials of a marimba-like bar), Q 16 / 20 / 14 / 10 (wood is lossy, more so
upwards), peak gains 1.4 / 0.9 / 1.0 / 0.7, each mode capped at 0.4 fs; f₀ = 90 Hz × 2^(2.96 × tone). Saturation:
u = 1.6 × (0.55 × dry + Σ modes); u / (1 + 0.45 u) for u ≥ 0, u / (1 − u) below (softer upwards → even harmonics: a sine
gets a 2nd harmonic at −23 dB); its DC is blocked; wet = 1.15 × that (make-up, measured so that WOOD 0 → 1 moves the
level by −3.1 … +1.0 dB over 5 pitches × 5 tones × 2 sounds). Out = dry + wood × (wet − dry). The tone moves by 15 % of
the way per 32 samples (~4 ms time constant at 48 kHz) and the coefficients are recomputed per segment while it moves.
At WOOD = 0 the stage is skipped and its state cleared (bit-identical output 13 ms after WOOD returns to 0).

**Safety clip.** Exactly linear up to ±1, then 1 + d / (1 + 6.67 d) (asymptote 1.15). In steady state it is not reached
(peak over 60 random sounds 0.82); it only catches transients.

**Analogue life.** Per track, from its own deterministic PRNG: pitch drift ±1.5 cents max and each harmonic sagging by
up to 6 % (−0.54 dB), each wandering towards a random target redrawn every 0.2–1.2 s with a 0.6 s time constant. Tracks
start at different points. `extern float rp_osc_life` (not in `rp.h`; 1 = as designed, 0 = off) lets tests measure
spectra without the drift.

## Control rate and parameter smoothing

The input is latched every 32 samples of the voice's OWN clock (not per chunk: the sequencer may cut a chunk to one
frame exactly where locks jump). At the latch everything expensive is computed (levels, window, tilt, fades, folder
peak, body coefficients); every gain then runs a **per-sample linear ramp** over the 32 samples: the 8 harmonic levels
(the loudness normalisation is folded into them), FM index, AM, the 4 mod-shape weights, folder drive, folder offset,
folder make-up gain, wood amount. The ramp ends half-way to the target (a jump is 99 % through in 4.7 ms), the last
thousandth is taken in one go so ramps end. **While the folder is in**, the whole parameter vector is slewed
proportionally (everything arrives together) so that parameter changes alone move the folder's input by at most
2000 units/s: silence → all sliders up + FOLD 1 reaches 90 % in 8 ms, 99 % in 10 ms (same at 44.1 / 48 / 96 kHz).
The folder's make-up gain is never ramped to its own target: it is recomputed from the drive and offset in force at
each segment end (1 / peak is far from linear in the drive). The frequency alone follows the caller's chunk.

## Decisions and why

1. **The parameter-jump click (test "parameter jumps … folder in", was 2.06 × the steady-state step).** Instrumented
   per segment, two causes:
   - *A bug:* the folder make-up gain target was cached (recomputed only when the drive target changed), but the
     slew overwrote the target array in place with the half-way value. After a jump the gain froze half-way: silence →
     FOLD 1 played with fg = 0.74 instead of 0.37, twice too loud, into the safety clip. Fixed by keeping targets and
     segment end values apart and deriving the gain from the drive in force (above).
   - *The folder turns fast parameter ramps into edges.* With every ramp smooth, a jump still moved the folder's input
     by ~0.16 units per sample (AM, level, drive and offset together) against ~0.03 from the 110 Hz signal itself; the
     folder answered with a burst of folds. A slew on the folder input (2000 units/s) cures it: 1.89 → 1.03 × (limit
     1.5 kept). Measured: no limit 1.89, 8000/s 1.69, 4000/s 1.04, 2000/s 0.95–1.03, 400/s makes notes stop too slowly
     (the wood tail test failed). Also fixed on the way: the offset compensation extrapolated the offset 3 samples back
     from the current slope (wrong at every segment boundary); it is now a real 3-sample delay line.
2. **"More FOLD never sounds duller" – the DSP was wrong, not the test.** The folder used the 259 timbre circuit's
   resistor-ratio zigzag (thresholds 1, 3, 4.99, 6.8, 9.1; fold heights 1, 1.36, 1.68, 2.24, 2.73). A fine sweep showed
   real dulling, not a measurement tie: each time a tone's peak crossed a new fold, the taller fold made the low
   harmonics swell (spectral centroid of a sine 3.2 → 2.4 harmonics between FOLD 0.2 and 0.3, 5.0 → 3.9, 7.0 → 4.5,
   8.6 → 6.0; 1/k sound 3.5 → 2.4 and 5.8 → 3.7; random slider sets up to 8.5 harmonics). Since brightness went DOWN and
   back up, no monotonic reshaping of the FOLD → drive curve could fix it (a remap only moves the dips). A Bessel
   argument also shows that no symmetric folder can be perfectly monotonic for a pure sine. So the transfer curve
   itself was changed. Offline search over zigzags (equal heights, chamfered, rounded, two-drive averages, cell
   crossfades, plateau trapezoids) on 8 input spectra: flat shoulders between equal folds cut the worst centroid drop
   by ~10× (to < 1 harmonic). Chosen: shoulders 1.5 wide, slopes 2 (period 5), drive up to 12.
   - Character: brightness rises while the tone's peak crosses a slope and holds while it lies on a shoulder: the knob
     is progressive in steps (five steps for a full-level sine) rather than with dips. Folded tones are squarer and
     more "hollow-woody" than the 259 zigzag.
   - Kept from the old test: richness at the quarter points (now 1 10 16 23 28 for a sine and 8 18 30 55 70 for 1/k,
     strictly rising). Added: a 33-point sweep check (see results) that the old folder fails by 35–37 %.
3. **Making the flat shoulders clean** needed three fixes the zigzag had hidden: the quarter-sample timing skew between
   direct path and cells (Thiran allpass), the different band-limiting of the two (direct path through the same
   half-band once folding) and headroom (shoulders at 0.77) so that the safety clip never bends the band-limited
   corners. Without them a 3 kHz tone overshot to 1.14 and aliased at −15 dB.
4. **Wood make-up 1.30 → 1.15** because the folded signals feeding it are now squarer (higher RMS at the same peak):
   with 1.30 a 440 Hz tone on a 419 Hz body peaked at 1.06.
5. **FM is phase modulation by the analytic integral** (through-zero, linear, drift-free), documented as asked by
   T1.2.1.1.b.

## Test results (`tests/native/test_osc.c`, ASan/UBSan build, 46 checks, all PASS)

- Pitch 110 / 440 / 1760 Hz at 44.1 / 48 / 96 kHz incl. drift: worst +0.61 cent (< 3). Drift alive: half-second pitch
  spans −1.37 … +1.22 cents over 8 tracks.
- Purity: H3 alone = 0.892 at 3f; every other harmonic 1..16 below −113.9 dB.
- Scan: centroid of `rp_osc_harm()` and measured centroid rise monotonically with the centre (1.09 → 7.90 harmonics);
  width 0 = one harmonic; mix 0 = sliders; width 1 = flat; tilt 1.18 < 4.54 < 7.81.
- Loudness: 1 harmonic rms 0.599 / peak 0.849; 8 harmonics rms 0.304 / peak 0.955 (−5.9 dB). Steady-state peak over 60
  random sounds with fold / sym / wood: 0.824.
- Folder: FOLD 0 clean (harmonics 2..39 of a sine at −133.5 dB). Richness at FOLD 0, ¼ … 1: sine 1 10 16 23 28, 1/k
  8 18 30 55 70 (strictly rising). 33-step sweep: sine centroid 1.00 → 9.93 harmonics, never more than 6 % below a lower
  setting, energy above H8 never more than 1.6 dB below; 1/k 1.20 → 5.32, at most 11 %, 1.6 dB (limits 15 %, 2.5 dB;
  the old 259 curve: 35 % / 4.2 dB and 37 % / 3.6 dB). Sine fold sweep rms 0.557 … 0.635 (1.1 dB). SYM: 2nd harmonic
  −166 dB centred, −12.6 dB offset.
- Aliasing at 3 kHz, FOLD 1 (below 15 kHz / all): 44.1 kHz sine −54.9 / −42.5, 8 harmonics −53.1 / −43.4, + sym
  −47.3 / −34.4; 48 kHz −51.7 / −41.4, −53.6 / −32.9, −48.7 / −28.7 dB (limits −30 / −18; old folder −38 … −46 / −20 …
  −33). 331 Hz 8 harmonics FOLD 1: −65.5 dB below 15 kHz (< −50). FM index 2.9 ratio 2 at 2 kHz: −40.4 dB.
- Wood: bit-identical at 0 and 13 ms after returning to 0; the body rings on at its own modes (90 / 694 / 701 Hz for
  tone 0 / 0.5 / 1, within 4 cents of a mode); level change 0 → 1: −3.1 … +1.0 dB; on a sine: 2nd harmonic −23 dB.
- FM / AM: fundamental stays at 440 Hz (worst +0.40 cent); sideband f + fmod 0.485; mod value 5 Hz LFO 9 zero
  crossings in 2 s, range ±1.000; shapes at 3 kHz |value| ≤ 1.000; AM = 1 carrier 144.6 dB below sidebands.
- Parameter jumps at 110 Hz, 120 random pairs each, 1- and 32-frame chunks: folder out 0.89 ×, folder in (incl.
  silence → FOLD 1 + everything up) 1.03 × the steady-state step (limit 1.5, unchanged). Sine on / off: 0.0122
  (steady 0.0123). 220 → 880 Hz: no step beyond the 880 Hz slope, lands on 879.95 Hz.
- Torture (20 s at 48 kHz + 4 s at 44.1 kHz, random input every 1..32-frame chunk, NaN / out-of-range input): 0 bad
  values, peak 0.715 / 0.749 (≤ 1.2).
- Silence: sliders down → 2e-15 before and 3 s after a sound, 0 denormals.

## Benchmark (ns per sample per voice, 8 voices, 48 kHz; x86 host, `-O2` without sanitizers, minimum of 10 runs)

| | harmonics only | + fold 0.5 + sym + wood 0.5 | + FM + AM, FOLD 1 |
|---|---|---|---|
| before this work | 13.4 | 35.0 | 43.7 |
| now | 14.2 | 35.7 | 45.9 |

+2 … +6 %. The periodic closed-form folder is cheaper than the 5-cell loop, which pays for the Thiran allpass, the
direct path through the half-band and the slew. Budget at 48 kHz for 8 voices: 2604 ns per sample per voice; the
Cortex-A53 is several times slower than this host, so the full voice is still far inside it. ASan build: 14 / 36 / 46 →
~60 / 120 / 160 ns.

## Known gaps

- **Fold brightness is monotonic only to within a tolerance** (≤ 11 % centroid, ≤ 1.6 dB energy above H8 on the test
  sounds), and it rises in steps (holds while the peak lies on a shoulder). A perfectly monotonic symmetric folder is
  not possible for a sine; a smoother staircase would need shoulders that are not flat (more ripple) or a second
  folder (2× cost). Where the steps fall depends on the input's peak level, so a quiet slider set (1/k) does not start
  folding before FOLD ≈ 0.07.
- **The folder is no longer the 259 resistor-ratio curve.** The owner's listening test (REQ-OSC-012, OI-02) should judge
  the squarer folded character; the old curve is a constant table away if preferred (but it fails the monotonic check).
- Folded tones with a high crest factor input get louder: a 1/k sound goes from rms 0.46 at FOLD 0 to 0.54 … 0.70 once
  folding (up to +3.7 dB; a sine stays within 1.1 dB). The gate / levelling amplifier downstream absorbs it; a loudness-tracking make-up was not built.
- FOLD > 0 rolls off the direct path by up to 2 dB at 20 kHz (the price of exact cancellation on the shoulders); the
  Thiran delay drifts above ~10 kHz (0.2 sample at 20 kHz), so the top octave cancels less well on the shoulders.
- The slew makes FOLD (and anything else) unable to jump into a driven folder faster than ~8 ms (full sweep); fast
  envelopes on FOLD are smoothed. Without the folder, jumps take 4.7 ms (99 %).
- WOOD TONE coefficients change per 32-sample segment (smoothed, 15 % per segment), not per sample; no click was
  measured, but it is not a per-sample interpolation. The offset compensation uses the offset 3 samples back where the
  cells are 3.25 late (negligible: the offset moves slowly).
- High notes: the drive limit means a bright 8-harmonic tone at 3 kHz barely folds (drive ~1.6); at 48 kHz with SYM
  the total alias energy is −28.7 dB (limit −18).
- The jump test runs at one pitch (110 Hz) and the fold sweep checks two spectra; random spectra were explored only
  offline (numpy model, `/tmp` scratch, not kept).
