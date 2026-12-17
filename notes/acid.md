# ACID – an acid bass line through a low pass gate (first pass, voiced by measurement)

Owner files: `firmware/red-panel/rp_factory.c` (sounds 19 – 21, pattern A03), `tests/native/test_factory.c` (sections 6),
`tools/render/` (render.c: `notes`, `fmt`, `TEMPO_PP`, `FILLS`; acid.py; analyse.py register / level targets for 19 – 21),
this note. One DSP change in `firmware/red-panel/rp_lpg.c` (section 5). Nobody listened: every number below comes from
the offline renderer (the real voice / osc / lpg / seq / spring / leveller); the checklist at the end is for the ear.

## 1. What it is and why

The reference is a 292-style low pass gate with a slow vactrol playing an "acid sounding patch". On a 303 the squelch is
a resonant filter swept by an envelope; here it has to be the **vactrol**: each note lights it, and the resonant cutoff
falls back down through the harmonics the way a vactrol lets go – fast at first, then slower and slower (a hyperbola, not
an exponential), so the peak runs from the kHz range down to a few hundred Hz with a "rubbery", vowel-like curve. Short
DECAY = a bongo-like "bwop", long DECAY = a slow "yeow". Things that follow from the physics and that the patch uses:

- **The source must have something up there to sweep through.** Owner's decision (relayed 17 Dec): an **additive
  sawtooth** – the eight sliders on a 1/n series – "stick to our west coast guns", accepting it is a little funky. Eight
  harmonics of a 46 Hz F#1 end at 370 Hz, so the **wavefolder is used only as a bandwidth extender** (FOLD 0.42, chosen
  by measurement to stay closest to a 1/n envelope, section 2). FM is off. The sliders define the tone.
- **High resonance** (RESO 0.75 – 0.9, Q ~ 8 – 15): the gate's peak stands **+15 … +27 dB** above the spectrum's trend.
- **Accents hit the vactrol harder**: brighter (the peak starts ~2 octaves higher), louder (+7 … +9 dB) and, because
  the vactrol remembers, repeated hits open it further (section 4).
- **Slides glide without restriking**: the sequencer ties a SLIDE step (no note off), the voice glides (PORTA) and does
  not strike, so the gate keeps closing over the new pitch.
- **The envelope is SUSTAINED** (ENV -> LPG +50 / +60): while a step's gate is high it holds a dark floor under the
  vactrol (~0.4 kHz, -15 dB), so tied and slid notes stay audible while the strike's squelch closes over them; at the
  end of the gate the floor goes away with E.DECAY. Short gates = short notes, long gates = tied.

New facts from the reference recording (owner, 17 Dec; a separate analysis will refine this): fundamentals near 46 Hz and
92 Hz (also ~129 Hz), a mostly dark, steeply rolled-off tone with slow openings of the top end to ~5 kHz. So: A03 sits on
**F#1 (46.2 Hz) / F#2 (92.5 Hz) / C3 (130.8 Hz)**, plain notes are struck softly (a dark ~0.6 – 1 kHz squelch), the
accents and the slow-DECAY locks are the "openings" to 3 – 6 kHz.

## 2. The oscillator: the additive saw, and the folder as bandwidth extender

Slider k is set so that harmonic k has amplitude 1/k through rp_osc.c's taper a = L (0.2 + 0.8 L):
L = (−0.2 + √(0.04 + 3.2/k)) / 1.6 → **1.00 0.675 0.533 0.448 0.39 0.348 0.316 0.29** (`SAW` in rp_factory.c).
Deviation from an ideal saw (−20 log k re. the fundamental), gate held open (GATE mode), `acid.py sawfid <note>`:

| FOLD | note | harmonics 1 – 8 (dB vs 1/n) | 9 – 16 | 17 … up to 5 kHz: mean / worst | within 40 dB up to |
|---|---|---|---|---|---|
| 0 | F#1 46 Hz | +0 −1 +1 +1 +1 −1 +1 +1 | absent (−110 … −127) | absent | 370 Hz |
| 0 | F#2 92 Hz | +0 +1 +0 +2 +1 +2 +1 +2 | absent | absent | 740 Hz |
| **0.42** | F#1 46 Hz | +0 −5 −3 +0 −1 −2 −1 −7 | −2 +7 +7 +7 +4 +4 +6 +6 | −11.3 / −27.4 | 2.5 kHz |
| **0.42** | F#2 92 Hz | +0 −3 −4 +1 −1 +1 −1 −6 | −2 +9 +7 +7 +4 +6 +6 +7 | −5.8 / −26.8 | 5.0 kHz |
| **0.42** | C3 131 Hz | +0 −3 −3 +1 −0 +0 −1 −7 | −2 +9 +8 +7 +5 +6 +6 +7 | −3.9 / −26.0 | 5.0 kHz |

RMS deviation of harmonics 1 – 8 / mean of 9 … 4 kHz, by FOLD (F#1 · F#2 · C3): 0.10: 2.3 / −25 · 1.7 / −21 · 1.6 / −17;
0.20: 4.5 / −21 · 3.7 / −16 · 3.6 / −11; 0.25: 6.5 / −17 · …; 0.40: 4.2 / −8 · 3.5 / −3 · 3.5 / 0; **0.42: 3.5 / −8 ·
2.9 / −3 · 2.9 / 0**; 0.45: 3.9 / −6 · 3.6 / 0 · 3.6 / +3 (but harmonic 8 −11); 0.50: 8.5 / −4 (harmonic 2 −23 dB).
The folder is not monotonic in fidelity (0.3 – 0.35 dig a −14 … −27 dB hole in harmonics 2 – 4; 0.5 one in harmonic 2),
so **0.42 is the sweet spot**: the sliders' saw is kept within ~3 dB rms, and the folds continue it to ~5 kHz at a
little above the 1/n line (+4 … +9 dB on 10 – 16, then falling: −4 … −11 dB mean further up). The routes keep FOLD
there: RANDOM -> FOLD only +3 (±0.03, "life"), locks in A03 stay within 0.38 – 0.45. For comparison, the options measured
before the owner's decision (harmonics within 30 dB to 4 kHz at 65 Hz): sliders only 5/61, all sliders up 26/61,
saw + fold 0.6 18/61, saw-ish + fold 0.6 + FM 1:1 0.3 54/72 at 46 Hz – richer, but not a saw.

## 3. The sounds (appended to the pool: 19 ACID 292, 20 ACID COMBO, 21 ACID SLOW)

Every non-default parameter, as `rp_param_format` prints it (`render fmt <idx>`). All three: H1 – H8 = the saw above
(100 / 68 / 53 / 45 / 39 / 35 / 32 / 29 %), FOLD 42 %, WOOD 0 %, VEL 100 %, E.MODE SUSTAINED, FM 0 (default),
routes **ENV -> LPG**, **PRESS -> LPG +40** (pressure / mod wheel opens the gate: the slow "opening of the top end"),
**RANDOM -> FOLD +3**. KEY -> LPG was measured and left out: the plain squelch already starts at 0.6 – 0.7 kHz across
F#1 … C3 (tracking would only make the low notes darker still).

| | ACID 292 | ACID COMBO | ACID SLOW |
|---|---|---|---|
| MODE | LOWPASS | COMBO (default) | LOWPASS |
| DECAY | 62 % | 50 % (default) | 85 % |
| RESO | 88 % | 75 % | 90 % |
| ATTACK | 7.8 ms | 7.8 ms | 9.8 ms |
| E.DECAY | 72 ms | 49 ms | 224 ms |
| PORTA | 34 ms | 34 ms | 64 ms |
| LEVEL | −2.8 dB (0.85) | −1.4 dB (0.92) | −2.8 dB (0.85) |
| SEND | 10 % | 12 % | 25 % |
| ENV -> LPG | +50 | +50 | +60 |

ATTACK 7.8 ms matters: rp_voice.c scales the strike by 5 ms / attack when ENV -> LPG is patched, which keeps the vactrol
in the steep part of its laws, so velocity / accent reach brightness AND level. Levels: peak −9.0 dBFS at velocity 0.8
in their register (F#1 / F#2 / C3), the LOG BASS target (`analyse.py autolevel`: 19 – 21 now in REG / TARGET).

**Sweep vs DECAY** (ACID 292, F#2, velocity 0.8; `acid.py decay 19 38`): the resonant peak stays visible for
56 / 66 / 101 / 226 / **326 (0.6)** / 476 / 706 / 1051 / 1586 ms at DECAY 0 / 0.2 / 0.4 / 0.5 / 0.6 / 0.7 / 0.8 / 0.9 / 1.0
(−40 dB at 91 … 1736 ms), always ending at ~350 Hz. ACID SLOW: 136 … 761 (0.8) … 1621 ms; ACID COMBO 71 … 1911 ms.

## 4. Measurements: plain / accent / slide (`acid.py table`)

Plain = velocity 0.3 (A03's 38), accent = 0.4 + the sequencer's +0.25 (A03's 51 + ACCENT), slide = a plain note,
then a tied SLIDE a fifth up two 16ths later (126 bpm), retrig = the same without SLIDE. "Start" = where the resonant
peak (≥ 8 dB above the spectrum's trend) is 25 ms after the key; "end" = where it still stands out with the level
within 40 dB of the note's maximum; "jump" = the loudest 10 ms after the second key re. the 10 ms before (an attack).

| sound, note | plain: peak / start → end | accent: peak / start → end | accent re. plain | slide: jump / start | retrig: jump |
|---|---|---|---|---|---|
| ACID 292, F#1 | −18.3 dBFS / 681 → 215 Hz | −10.9 / 3487 → 224 Hz | **+7.4 dB, +2.4 oct** | **+0.0 dB** / 716 Hz | +9.2 dB |
| ACID 292, F#2 | −18.7 / 608 → 106 | −9.5 / 1998 → 106 | **+9.2 dB, +1.7 oct** | +0.1 / 555 | +9.9 |
| ACID 292, C3 | −18.7 / 632 → 136 | −9.3 / 2832 → 136 | **+9.4 dB, +2.2 oct** | +1.7 / 392 | +11.7 |
| ACID COMBO, F#1 | −18.1 / 994 → 490 | −10.9 / 4033 → 484 | +7.2 dB, +2.0 oct | +0.7 / 772 | +9.3 |
| ACID COMBO, F#2 | −17.7 / 1062 → 105 | −9.4 / 3722 → 435 | +8.3 dB, +1.8 oct | −0.2 / 1058 | +9.6 |
| ACID SLOW, F#1 | −18.7 / 544 → 540 | −10.6 / 3874 → 228 | +8.1 dB, +2.8 oct | +0.9 / 702 | +7.4 |
| ACID SLOW, F#2 | −18.9 / 619 → 106 | −9.5 / 3763 → 106 | +9.4 dB, +2.6 oct | +0.7 / 630 | +7.8 |

RMS of the first 100 ms: accent +8.0 … +9.4 dB. Onset brightness (amplitude centroid of the first 30 ms): ×1.5 … ×3.1
(ACID 292 F#1 375 → 739 Hz, C3 532 → 1664 Hz). The resonance's prominence: +15 … +27 dB (median over the note). Time to
half (one octave below the start): 170 – 470 ms for plain notes at these DECAYs (they start low, the hyperbolic tail is
slow), 170 – 335 ms for accents. Note: the *power* centroid does not rise with accent (a 1/n saw's power sits in the
fundamental) – the amplitude centroid and the resonant peak do.

**The vactrol's memory** (`acid.py memory`, four 8ths at F#1): plain 534 → 1001 → 1015 → 1001 Hz start, peak −18.3 →
−14.7 → −14.1 → −14.5 dBFS; accents 3487 → 5286 → 4327 → 5608 Hz, −10.9 → −10.0 → −9.5 → −9.6. ACID SLOW stacks more
(plain 543 → 1015 → 2165 → 2235 Hz, −18.7 → −12.0 dBFS): repeated notes open it further, as briefed.

**A resonant sweep is present** (test_factory, f·|X(f)| peak between 1.5 f0 and 8 kHz): ACID 292 F#1 4945 Hz in the
first 60 ms → 469 Hz at 300 ms (3.4 octaves), F#2 5438 → 352 Hz (4.0 octaves), velocity 0.8.

## 5. The DSP change (rp_lpg.c): LOWPASS at high RESO follows the light

**Why it was needed (measured with the original rp_lpg.c):** in LOWPASS the level law has a knee at x = 0.03, i.e. the
mode is a pure filter. With a 1/n saw at bass pitches almost all energy sits under any cutoff the vactrol reaches, so
the accent changed nothing: ACID 292 accent (+0.25 on velocity 0.3) **−0.1 / +0.5 / +0.4 dB** peak at F#1 / F#2 / C3,
RMS −0.8 … −0.1 dB, at any ATTACK / velocity tried (also with the folded / FM sources: +0.0 … +0.7 dB). And a Q-15 – 20
filter closing through the fundamental lifts it by up to +26 dB: the tail 250 ms after the key was **−0.6 … +1.4 dB re.
the attack** – every note ended in a boom.

**The change:** above RESO 0.6, LOWPASS fades COMBO's level law in: level = min(table, x² (1 + a²) / (x² + a²)), a =
0.45 · smoothstep((RESO − 0.6) / 0.3), i.e. full COMBO law at RESO ≥ 0.9; the knee is smoothed like the damping (2 ms),
so a RESO lock does not click. LOWPASS keeps its own (lower) cutoff curve, so it is still not COMBO. Cost: one division
per sample, only in LOWPASS above RESO 0.6. Constants `LP_RES_R0 / R1 / A` in rp_lpg.c.

**After:** accent **+6.4 / +7.7 / +8.1 dB** peak (+6.8 / +7.5 / +7.5 RMS) on the same velocities, +7.5 … +9.4 dB with
A03's accented velocity; the tail 250 ms after the key −3.5 … −4.1 dB re. the attack. LOWPASS strike 0.25 → 0.6 on a
92 Hz saw: RESO 0.5 +0.6 dB (unchanged law), RESO 0.9 +8.9 dB (test_factory checks both).

**Nothing else moved:** RESO ≤ 0.6 and the other modes run the identical code path. All 19 earlier sounds × notes
36 / 48 / 60 / 72 × velocity 0.5 / 1.0, and the A01 and A02 mixes, render **bit-identical** to the original rp_lpg.c
(cmp of the float output; 0 of 152 renders differ). test_lpg.c passes unchanged. rp_voice.c and rp_seq.c are untouched
(the sequencer's ACCENT = velocity + 0.25 is enough once plain notes are played softly; A03 does that).

## 6. Pattern A03 "ACID"

16 steps, F# phrygian, **126 bpm** stored in the pattern (`rp_pattern.bpm`). RP.tempo_per_pattern stays OFF, so out of
the box A03 plays at the project's 108 bpm: **to hear it at 126, PATTERN page → F5 BPM/PAT** (each pattern keeps its
own tempo; the listening files below were rendered that way). Not in the song.

| track | sound | what it plays |
|---|---|---|
| T1 | ACID 292 | F#1(acc) F#1 F#2 · F#1~G1 F#2(acc) · A1 F#1 C#2(acc)~E2 · F#2 ~F#1 G1(acc) – the second pass (2:2) jumps to C3(acc) a step early instead of the F#2 (1:2). Lengths 2 – 3 quarter-steps (short) and 5 – 10 (tied into the slides). 3 slides, 4 accents per pass (5 in pass 2), 3 rests. Locks: DECAY 0.70 / 0.55 / 0.76 / 0.72 (steps 1, 5, 11, 16), RESO 0.95 / 0.80 (7, 14), FOLD 0.38 / 0.45 (3, 11). FILL: a 1/32 roll of F#2 in the rest on step 8. |
| T2 | BONGO LO (LEVEL 1.0) | four on the floor, G2, DECAY lock 0.5 – a low, short, kick-like thump |
| T3 | WOODBLOCK (LEVEL 0.8) | off-beats (steps 3, 7, 11, 15) at D6, a 50 % ghost on 16 |
| T4 | ACID SLOW (LEVEL 0.68, pan R) | the answer: C#3(acc) ~ E3 (1:2), A2(acc) ~ F#2 (2:2), every note locked: DECAY 0.88 – 0.95, RESO 0.85 – 0.95, FOLD 0.40 – 0.45 |
| T5 | ACID COMBO | no trigs – the plucky variant, ready on the keys |
| T6 – T8 | KALIMBA, FOLD LEAD, DRONE | the kit, silent |

Conditions checked against `rp_cond_name()` in the test ("1:2", "2:2", "FILL").

**The mix** (native, 126 bpm, through spring + leveller, first second skipped; test_factory and `analyse.py demo`
with `TEMPO_PP=1`): **RMS −19.0 dBFS, peak before the clipper −4.7 dBFS, mean gain reduction 1.4 dB** (10 – 90 %:
0.6 – 2.5, max 4.4), quietest 250 ms −22.8 dBFS. Tracks alone, dry: ACID 292 −17.0, BONGO LO −23.8, WOODBLOCK −30.5,
ACID SLOW −21.8 dBFS RMS (A01's LOG BASS for comparison: −20.1 in its own denser kit).

## 7. Playing it

Select **A03** on the PATTERN page with **DATA** (bank A, third pattern), PLAY. To hear it at its 126 bpm: F5 BPM/PAT.
The line is on **T1**. Grab, on T1's LPG page: **DECAY** (how long the squelch lasts: 0.5 bongo-tight, 0.62 as stored,
0.8+ long vowels), **RESO** (the "wow"; below 0.6 the gate turns back into a plain lowpass with no level law), **FOLD**
(0.42 is the saw; 0.38 – 0.45 is safe, further changes the saw's character), **LEVEL**. **FILL** (hold F2 on the SEQ page)
adds the 1/32 roll. Pressure / mod wheel opens the gate (+40). For the plucky version put ACID COMBO on T1 (the sound
browser), for long overlapping vowels ACID SLOW. Accent = louder and brighter only if the plain notes are soft:
keep plain velocities around 35 – 45.

## 8. Tests and listening files

- `tests/native/test_factory.c`: the three sounds are appended (index ≥ 19), LOWPASS / COMBO / LOWPASS, RESO ≥ 0.7,
  no FM, sliders on 1/n within 0.3 dB; peak −13 … −5 dBFS at velocity 0.8 on F#1 / F#2 / C3; accent ≥ 5 dB per note,
  ≥ 6 dB on average, first-30-ms amplitude centroid ×1.3; a slide jumps < 3 dB and a retrig ≥ 5 dB more, the slid note
  audible; ACID 292's resonant peak starts ≥ 1.5 kHz and falls ≥ 2 octaves by 300 ms; the LOWPASS law (above); A03 data
  (valid steps / locks, ≥ 3 tied slides, 3 – 5 accents, 2 – 3 rests per pass, DECAY + RESO / FOLD locks, a FILL roll,
  1:2 / 2:2), not in the song, tempo-per-pattern off; A03 rendered: RMS −21 … −16, peak < −1 dBFS before the clipper,
  gain reduction 1 – 4 dB, no gap, the line louder than the answer. PASS (4443 checks).
- `sh tools/test.sh`: ALL PASSED (27 checks); `sh tools/build.sh check`: PASSED.
- `build/listen/` (48 kHz, 16-bit): **acid-a03.wav** (32.0 s, stereo, 6.1 MB: 16 passes of A03 at 126 bpm, FILL held in
  passes 12 and 16 = 20.95 – 22.86 s and 28.57 – 30.48 s; RMS −19.0 dBFS), **acid-dry.wav** (the same voices with spring
  and leveller bypassed, master gain applied: RMS −17.1, peak −2.7 dBFS), **acid-notes.wav** (40.9 s, mono, 3.9 MB:
  ACID 292 0.0 s, ACID COMBO 8.9 s, ACID SLOW 17.8 s – each at F#1, F#2, C3: plain, accent, slide pair; from 26.7 s
  ACID 292 accented F#1s with DECAY 0.0, 0.1 … 1.0). `python3 tools/render/acid.py listen` remakes them.

## 9. A/B listening checklist (against the reference video / recording)

1. Is our squelch too bright / not bright enough overall? → **RESO** first (the peak's size), then the plain velocity
   (35 – 45); for the source itself **FOLD** (0.38 darker … 0.45 brighter; outside that the saw bends) or **TILT**.
2. Does the reference's tail / sweep last longer (or shorter)? → **DECAY** (acid-notes.wav from 26.7 s is the whole range).
3. More (or less) "wow" – the vowel-like peak? → **RESO** (0.9 – 0.95 for more; below 0.6 it stops acting as a gate).
4. Is the reference's sweep curve more "rubbery" (fast drop, long tail) or more even? → DECAY, and ATTACK (longer = a
   softer strike, more velocity range, darker).
5. Do the reference's accents jump out more / less? → the plain velocity (lower = bigger contrast); LPG **VEL**.
6. Does the reference pitch-slide more / slower? → **PORTA** (34 ms now; 60 – 120 ms for a lazier glide).
7. Does the reference sound more like a saw (buzzier, brighter top) or like ours (a little hollow / "funky" above 1 kHz)?
   → FOLD 0.45 (closest overall above 1 kHz at F#2) vs 0.40; tell us – this is the additive saw's limit.
8. Are its notes plucky (bongo) rather than held? → ACID COMBO, or shorter gate lengths, or E.DECAY.
9. Do repeated notes in the reference get brighter as they go (vactrol memory)? → ACID SLOW stacks most; DECAY up.
10. Is the low end as heavy (46 Hz F#1)? → LEVEL; the register (A03 sits F#1 – C3 as measured from the reference).
11. Does it open up slowly to ~5 kHz like the reference? → pressure / mod wheel (PRESS -> LPG +40), DECAY locks.
12. Groove: kick / off-beat click too loud, too quiet, or wrong colour? → T2 / T3 LEVEL; T2 DECAY lock (0.5).
