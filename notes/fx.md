# FX – spring reverb, levelling amplifier, FX parameter table

Files: `firmware/red-panel/rp_spring.c`, `rp_comp.c`, `rp_fx_params.c`, `tests/native/test_spring.c`, `test_comp.c`.
Nothing outside these (and this note) was touched. `rp_factory_load` is stubbed inside the two test files.

```
sh tests/native/run.sh tests/native/test_spring.c firmware/red-panel/rp_spring.c firmware/red-panel/rp_fx_params.c firmware/red-panel/rp_core.c
sh tests/native/run.sh tests/native/test_comp.c   firmware/red-panel/rp_comp.c   firmware/red-panel/rp_fx_params.c firmware/red-panel/rp_core.c
sh tests/native/wasmcheck.sh firmware/red-panel/rp_spring.c firmware/red-panel/rp_comp.c firmware/red-panel/rp_fx_params.c
```

## rp_spring.c – what was built

A three-spring tank. Signal path:

- **Pre-drive** (full rate): cubic soft clip, drive 0.5 .. 4.6 from DRIP, half of the drive given back as level.
- **Low band at a reduced internal rate** `fi = sr / round(sr / 7400)` (7350 Hz at 44.1k, 8000 at 48k, 7385 at 96k).
  The internal Nyquist is the spring's transition frequency (3.7 .. 4.0 kHz), so a plain first-order allpass does the
  job of the literature's stretched allpass at 1/6 of the cost. Kaiser polyphase FIRs (8 taps per branch, ~42 dB) go
  down and back up; a first-order lift at the internal rate undoes their droop near the transition frequency.
- **Three springs** (round trips 41.3 / 33.7 / 27.1 ms), each a loop of: chirp cascade (60 / 52 / 44 allpasses at
  7350 Hz, scaled with `fi` so the chirp lasts the same in seconds) → delay line → one allpass whose coefficient
  wanders randomly (new target every 0.15 .. 0.5 s, delay moves by about ±1 internal sample: smears the comb modes
  without audible pitch wobble, and never needs an interpolated read) → damping → soft clip → feedback.
  Dispersion is inside the loop, so every further echo is chirped more, as in a real spring.
- **Stereo**: two taps per spring at different places in its delay line, each spring leaning to one side
  (L 1 / 0.25 / 0.7, R 0.25 / 1 / 0.7). Mono-compatible (no inverted pairs).
- **High band** (full rate, quiet, heavily damped): 2-pole highpass at 4 kHz → a 23 ms loop with two diffusing
  allpasses and a 6.5 kHz damping lowpass, decay ≈ 0.2 s + RT/4. Its level follows TONE squared (off at dark).
- **Parameters**: DECAY 0.5 .. 6 s (`0.5 * 12^x`), sets each loop's gain. TONE: how much faster the highs decay
  (factor 1.15 .. 4), the output lowpass (0.9 .. 7 kHz) and the high band's level. DRIP: drive, the allpass
  coefficient (0.50 .. 0.72: more of the delay piles up just under the transition frequency) and a lift of the chirp
  band going into the tank. MIX: return gain = knob squared.

### Decisions and why

- **Reduced rate instead of stretched allpasses**: same response below the transition frequency, each section costs
  1/6. The cascade is rendered section by section over the block with the block length a compile-time constant
  (a `switch` of specialised copies), so the samples live in registers: ~6 x86 instructions per section-sample.
- **RT60 calibration**: damping is expressed as "highs decay (1 + q) times faster", so one measured correction
  `RT_CAL(q)` holds for the whole DECAY range. Measured: within ±2 % of the label at mid TONE, ±10 % at any TONE.
- **Bounded by construction**: soft clip (unity small-signal gain, so it does not touch the RT60) in every loop and on
  the wet sum (|wet| ≤ 2 before MIX). Loop gain < 1 everywhere, all in-loop filters have gain ≤ 1.
- **Denormals**: a 1e-18 bias on the driven input and in every loop; silence costs the same as signal (tested).
- **Chunk independence**: the internal clock is the sample count, never the call; output is bit-identical for any
  chunk size (tested 1 / 7 / 13 / 32 / 256). Parameters are read once per call and glide (30 ms); the first call after
  init snaps. MIX ramps linearly and reaches exactly 0, where nothing at all is added (bit-exact, tested).
- **Wet level**: for in-band material the wet RMS at MIX 100 % is about the send's RMS at the default decay; a longer
  decay rings up louder but only by half the dB it would by itself.

### Test results (44.1 kHz unless said)

| | |
|---|---|
| RT60 vs label (mid TONE) | 0.51 / 0.93 / 1.71 / 3.21 / 5.95 s for 0.5 / 0.9 / 1.7 / 3.2 / 6.0 s |
| Chirp, first arrival, 1 → 3.3 kHz | 13.1 13.3 15.7 19.6 21.9 23.1 ms (lag 10.0 ms; 9.0 at 48k, 8.0 at 96k) |
| L/R correlation, noise in | −0.03, levels within 0.6 dB |
| Max everything, 30 s of full-scale squares / noise / sweep / DC / +12 dB noise | peak 2.00, no NaN |
| Silence after a burst at max DECAY | −141 dB 24 s later, stays; no slowdown |
| RT60 44.1 / 48 / 88.2 / 96 kHz | 1.90 / 1.90 / 1.90 / 1.90 s, level within 0.4 dB |
| Knobs jumping every 29 ms under a tone | largest sample step 0.017 (the tone's own: 0.014) |

## rp_comp.c – what was built

An optical levelling amplifier, stereo-linked (the louder side drives both), everything in dB of gain reduction:

- **Sidechain**: peak follower (1 ms up, 15 ms down) on the input; the cell's own reduction is subtracted, which is
  exactly a feedback detector (the sidechain sees the signal after the cell) with the follower's lag outside the loop –
  first-order loop, no overshoot, no ringing.
- **Gain computer** (every ~0.35 ms on an internal clock): PEAK REDUCTION moves the threshold `+12 − 52·peak` dBFS
  (0 = none at all, by construction). Soft knee 10 dB (COMPRESS) / 5 dB (LIMIT).
  COMPRESS: slope 2 dB per dB over threshold at the output = 3:1, loop gain 2.
  LIMIT: the sidechain also gets 18 % of the reduction back (i.e. sees a little of the input). With slope `s` and
  that share `α`: ratio `= 1 + s / (1 − sα)`, loop gain `= s (1 − α)`; `s = 3.667, α = 0.1818` gives 12:1 at a loop
  gain of 3, so LIMIT is as well damped as COMPRESS instead of a loop gain of 11.
- **The cell**: `f` fast part (25 ms attack → ~9 ms closed loop, 60 ms release); `s` memory (charges towards `f` in
  0.7 s, discharges in 1 .. 4.5 s); `m` (3 s average of `s`) stretches that discharge the longer and harder it was
  lit. Reduction `= f` while working; on release `f + 0.35 (s − f)`: 65 % of the recovery is fast, 35 % slow.
- **Make-up** 0 .. +24 dB (linear in dB, default 0 = unity), then a **valve curve** (biased cubic: even + odd
  harmonics, unity small-signal gain) and a 5 Hz DC block (the transformer). Output bounded at ±1.75.
- **Bypass**: 15 ms linear crossfade; once out, the function returns at once (bit-exact, no CPU) and the cell is reset.

### Test results

| | |
|---|---|
| PEAK 0, default GAIN | 0.00 dB at −60 .. −20 dBFS, −0.09 dB at −6 dBFS (the valve curve), meter 0 |
| Static curve, PEAK 100 | COMPRESS 3.00:1, LIMIT 12.0:1, monotone, soft knee |
| Attack (−70 → −6 dBFS, 63 % of the final reduction) | 9.4 ms COMPRESS, 11.2 ms LIMIT, no overshoot |
| Release after 1 s at 15 dB | 50 % in 80 ms, 90 % in 3.7 s, 99 % in 6.8 s |
| Programme dependence (90 % recovery) | 0.22 s after 100 ms, 2.2 s after 0.5 s, 4.5 s after 3 s; 2.1 s at 5 dB vs 6.1 s at 22 dB |
| Bypass toggled every 109 ms | largest step 0.0349 vs the signal's own 0.0336 |
| Stereo link | L/R gain differ by 0.08 % (the valve curve); a loud left ducks a quiet right by the same 22.05 dB |
| THD 1 kHz | 0.033 % at −30 dBFS, 1.9 % at −0.4 dBFS out; 60 Hz under 15 dB of reduction 0.34 % |
| 96 kHz | same reduction (±0.02 dB), attack and release within 2 % |
| Chunk sizes | bit-identical |

## rp_fx_params.c

ids `spring_mix spring_decay spring_tone spring_drip comp_peak comp_gain comp_mode comp_on master`. Defaults: spring
50 % / 2.0 s / tone centre / drip 40 %; leveller ON, PEAK 35 (threshold −6 dBFS: touches peaks only), GAIN 0 dB,
COMPRESS; master 0.8. Formats: `50 %`, `2.0 s`, `+12` (TONE, −50 .. +50), `35` (PEAK, the knob's 0 .. 100),
`+6.0 dB`, `COMPRESS` / `LIMIT`, `OFF` / `ON`, `-3.9 dB` (MASTER). All `daw = 1`; `group` is 0 (unused).

> **Correction 2026-12-16** (the operator manual's review): the defaults above are this note's first version. The code
> now has **PEAK RD 0.44** (`44`, voiced on the demo: ~2.5 dB of gain reduction, notes/sound-qa.md section 4) and
> **MASTER 0.88**, which reads **−2.2 dB** (square law, main.c: 20·log10(0.88²)); the 0.8 above read −3.9 dB. The
> table comment in rp_fx_params.c said −1.1 dB (a linear reading); it now says −2.2 dB, as the screen does.

## CPU

Host: Xeon 2.3 GHz, clang -O2, no sanitizers (the BENCH lines of the tests run under ASan and read ~3.5× higher).

| | ns / sample | x86 instructions / sample (callgrind) |
|---|---|---|
| spring @ 44.1 kHz | 38.5 | 521 |
| spring @ 96 kHz | 33 | 387 |
| leveller (stereo) | 20 | 157 |

For scale: notes/lpg.md measures the LPG alone at 13.5 ns per sample per voice on the same kind of host, so the spring
costs about what one or two complete voices do. **This is above the 1.5 × 150-instruction target of the brief.** Where
it goes: chirp cascade 156 (26 section-samples × 6), interpolation FIR 56, decimation FIR 40, high band ~55, the rest
per-sample glue. Cheapest cuts if the device needs them, in order of least audible damage: `FIRP` 8 → 6 (−25),
`NHAP` 2 → 1 (−15), fewer sections in `SPR_M` (−1 per section removed; shortens the drip). At 48 kHz the whole
reverb is ~25 MIPS.

## Contract issues / things the integrator should know

1. **MASTER's law lives in main.c** (gain = knob²). `rp_fx_format(RP_FX_MASTER)` prints dB of that law; if main.c
   changes, the label must follow. A `rp_master_gain(norm)` in rp.h would keep them together.
2. **No `[A]` reset** (also platform.md, issue 3): main.c calls `rp_spring_init` / `rp_comp_init` from the audio flow as
   a last resort. Both are safe for that: no tables beyond a 48 .. 192 tap FIR design, ~60 k instructions and a ~55 KB
   memset in total. No change needed, just not free.
3. `rp_spring_process` / `rp_comp_process` accept any `frames` (the spring splits internally at `RP_MAX_CHUNK`).
4. `rp_comp_gr_db()` returns the cell's reduction in dB (0 when bypassed), updated every ~0.35 ms.
5. `in` must not alias `l` / `r` in `rp_spring_process` (main.c does not).

## Known gaps

- Nobody has listened to it: everything above is measured, not auditioned. The first things to tune by ear are DRIP's
  range (`P_A`, `P_EMPH`), the high band's level and the default MIX.
- The transition frequency is 3.7 kHz at 44.1k / 88.2k / 96k but 4.0 kHz at 48k (integer decimation): the chirp is
  ~10 % shorter there. RT60 and level are the same.
- The resampling filters leave aliases / images around `fi/2` at about −42 dB; inaudible under a spring, but it is
  not a mastering reverb.
- Real springs show a second, weaker family of chirps above the transition frequency; the high band here is a plain
  damped diffuser, not that.
- The leveller's sidechain is flat (no HF pre-emphasis switch as on the original), the attack does not depend on
  light intensity, and the LIMIT mode is a ratio change, not a circuit model.
- The knee and timing were set from published behaviour of the type, not from a measured unit.
