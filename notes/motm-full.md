# MOTM FULL: the reference's whole synth segment, with an additive 606

Request (owner): *"Could you extend the motm demo to include the full segment adding a tr606 to the instrument but using
additive synthesis with existing modules?"*

What exists now:
* **MOTM FULL** is the whole synth segment of the reference (63.4–247.6 s) as a chain of 19 patterns, **C01 … D03**.
  The patterns hold 74 bars and run 3 min 5 s at 95.9 bpm. They sit in the song table as rows **8–26**, after LANTERN's
  END.
* **A 606-style kit** of six new factory sounds, **30–35**: 606 KICK, 606 SNARE, 606 HAT, 606 OPENHAT, 606 CYMBAL and
  606 TOM. All six are made from the instrument's existing modules: the 8 harmonic sliders, SERIES, TILT, the folder,
  WOOD, the mod oscillator's FM and AM, and the vactrol in GATE mode. There is no noise source and there are no samples.
* **A04 "MOTM"** is untouched. It is still the plain one-bar loop for players who want to sweep by hand, with the drums
  on FILL as before.

Nobody listened to any of this. Every number below comes from a render, measured with the reference scorer's
own frame fits (`score.py`, scratchpad `ref/`).

Files:
* `firmware/red-panel/rp_factory.c`: the sounds 30–35, `mf_drums()` and `motm_full()`, the per-bar data between the
  `MF-DATA` markers, and the song rows.
* `tests/native/test_factory.c`: section 8, plus the song-table checks in section 5.
* `tools/render/m606.c`: the renderer plus a `chain` command (the song from a row, with SONG and BPM/PAT on, solos per
  track mask) and an `info` command.
* `tools/render/m606_build.sh` builds it.
* `tools/render/m606.py`: the analysis, the kit search, the closed-loop sweep fit, the levels, the drum transcription
  and the listening files.

## 1. The segment (A1): the arc and the hand sweep

Grid: one step is 156.45 ms (95.88 bpm, the reference's measured clock). Reference step k is at t = k · 0.15645 s.
Bar 0 begins at step 398 (62.27 s). A bar is 16 steps (2.503 s). The segment is 74 bars, 0–73.

The bass keeps the 8-step pitch loop F#1 C3 F#1 F#2 C2 F#2 F#2 D#1 (A04's) all through. How it is played changes, bar by
bar. I checked this on per-step plots of the reference:

| bars | time | the bass | the player |
|---|---|---|---|
| 0–4 | 62.3–74.8 s | **legato**: one held, static tone per step. The synth enters at step 7 of bar 0. | Bright first. Bars 3–4 dip to ~0.5 kHz and come back. |
| 5–16 | 74.8–104.8 s | **gated** (A04's 16-step gate). There are voice-overs at 74.5–79 s and 100–104 s. | Sweeps between 0.4 and 5.8 kHz. |
| 17–34 | 104.8–149.9 s | **pings**: a short note on every step | Drums enter at bar 24 (123.5 s). The sweep climbs to ~9.5 kHz by bar 34. |
| 35–64 | 149.9–225 s | gated | Big sweeps, 0.4–8.6 kHz. Drums until bar 63 (221 s). |
| 65–67 | 225–232 s | gated, **dark** | Closed down to 136–186 Hz: the quiet, dark passage. |
| 68–73 | 232–247.5 s | gated | Opens again (0.3–2.3 kHz), then the segment ends. |

Only the cutoff moves audibly. The resonance character and the gate decay stay as A04's MOTM ACID throughout. The
earlier analysis found no resonance change, and neither did I. Q stays inside the fit's noise.

**How the sweep was measured.** For each step, I took the 90th percentile of the scorer's 2-pole cutoff fits. These are
fitted on the known pitch loop with a 5 ms hop. Some steps are lost: under the voice-overs, in the edit before bar 0, and
on drum hits more than 1.5 octaves above their neighbours. Those steps were interpolated in log-frequency.

**Changed 18 Dec 2026 (the velocity refit, notes/accent.md "Velocity refit").** The table below is now the refit's
estimator (`m606.py` `step_fc2`, the same on both sides):
* a finer cutoff grid;
* frames that overlap a drum hit's ring are dropped (the reference's hats had read as ~11 kHz "cutoffs");
* only the steps where the reference can be read are counted (526 of 667 trig steps).

The per-bar figure is the median of the bar's readable trig steps (gated bars: the ON steps). "–" means no step of the
bar is readable: the voice-over in bar 5, the drum-masked bars 56–57, and the dark bars 65–66, which are checked by a
band-energy ratio instead. The ref and ours columns are the current data, after the refit. The table that was here
before was fitted to the hat-inflated readings in the drum bars (bars 27–34, 41, 48–49 read ~1–3 kHz higher).

There is real motion within a bar: a sweep often crosses 1–2 octaves inside one bar. So the chain follows the
reference **step by step**, not bar by bar (section 3). The table below is the per-bar summary.

The sweep amount is in our knob units: the bass's ENV → LPG amount, which equals velocity · 72 / 127 (section 3). The
calibration is the closed-loop one, not the acid-tuning §4 curve.

| bar | ref time | pattern | bass | drums | ref cutoff | ours | error (oct) | readable steps | velocity | sweep (ENV→LPG = v·72/127) |
|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 62.3 s | C01 | legato | – | 776 | 763 | -0.02 | 9 / 9 | 7–49 | 4–28 |
| 1 | 64.8 s | C01 | legato | – | 1550 | 1543 | -0.01 | 16 / 16 | 40–51 | 23–29 |
| 2 | 67.3 s | C01 | legato | – | 1439 | 1441 | +0.00 | 16 / 16 | 44–45 | 25–26 |
| 3 | 69.8 s | C01 | legato | – | 569 | 567 | -0.00 | 16 / 16 | 14–44 | 8–25 |
| 4 | 72.3 s | C02 | legato | – | 1085 | 1105 | +0.03 | 13 / 16 | 7–50 | 4–28 |
| 5 | 74.8 s | C02 | gated | – | – | – | – | 0 / 6 | 24–38 | 14–22 |
| 6 | 77.3 s | C02 | gated | – | 3922 | 3931 | +0.00 | 2 / 6 | 43–77 | 24–44 |
| 7 | 79.8 s | C02 | gated | – | 3213 | 3224 | +0.00 | 6 / 6 | 51–80 | 29–45 |
| 8 | 82.3 s | C03 | gated | – | 3075 | 3105 | +0.01 | 6 / 6 | 54–95 | 31–54 |
| 9 | 84.8 s | C03 | gated | – | 5731 | 5730 | -0.00 | 6 / 6 | 46–90 | 26–51 |
| 10 | 87.3 s | C03 | gated | – | 4798 | 4760 | -0.01 | 6 / 6 | 61–104 | 35–59 |
| 11 | 89.8 s | C03 | gated | – | 1323 | 1337 | +0.02 | 6 / 6 | 26–55 | 15–31 |
| 12 | 92.3 s | C04 | gated | – | 415 | 415 | -0.00 | 6 / 6 | 21–36 | 12–20 |
| 13 | 94.8 s | C04 | gated | – | 2107 | 2088 | -0.01 | 6 / 6 | 36–62 | 20–35 |
| 14 | 97.3 s | C04 | gated | – | 747 | 746 | -0.00 | 6 / 6 | 28–62 | 16–35 |
| 15 | 99.8 s | C04 | gated | – | 449 | 466 | +0.05 | 1 / 6 | 27–28 | 15–16 |
| 16 | 102.3 s | C05 | gated | – | 434 | 439 | +0.02 | 2 / 6 | 26–27 | 15–15 |
| 17 | 104.8 s | C05 | pings | – | 1085 | 1101 | +0.02 | 16 / 16 | 29–59 | 16–33 |
| 18 | 107.3 s | C05 | pings | – | 2213 | 2211 | -0.00 | 16 / 16 | 41–65 | 23–37 |
| 19 | 109.8 s | C05 | pings | – | 763 | 763 | -0.00 | 16 / 16 | 30–42 | 17–24 |
| 20 | 112.3 s | C06 | pings | – | 3736 | 3730 | -0.00 | 16 / 16 | 45–91 | 26–52 |
| 21 | 114.8 s | C06 | pings | – | 2456 | 2445 | -0.01 | 16 / 16 | 46–81 | 26–46 |
| 22 | 117.3 s | C06 | pings | – | 531 | 530 | -0.00 | 16 / 16 | 26–44 | 15–25 |
| 23 | 119.8 s | C06 | pings | – | 375 | 369 | -0.02 | 16 / 16 | 25–26 | 14–15 |
| 24 | 122.3 s | C07 | pings | entry: K 8 11 12, H 10 14 | 871 | 863 | -0.01 | 5 / 16 | 25–39 | 14–22 |
| 25 | 124.8 s | C07 | pings | K+H | 1355 | 1371 | +0.02 | 16 / 16 | 38–53 | 22–30 |
| 26 | 127.4 s | C07 | pings | K+H | 2060 | 2071 | +0.01 | 16 / 16 | 46–62 | 26–35 |
| 27 | 129.9 s | C07 | pings | K+H | 5961 | 5937 | -0.01 | 12 / 16 | 61–111 | 35–63 |
| 28 | 132.4 s | C08 | pings | K+H | 954 | 931 | -0.04 | 13 / 16 | 32–84 | 18–48 |
| 29 | 134.9 s | C08 | pings | K+H | 1238 | 1258 | +0.02 | 16 / 16 | 33–50 | 19–28 |
| 30 | 137.4 s | C08 | pings | K+H | 6261 | 6245 | -0.00 | 15 / 16 | 62–115 | 35–65 |
| 31 | 139.9 s | C08 | pings | K+H | 1717 | 1720 | +0.00 | 15 / 16 | 45–58 | 26–33 |
| 32 | 142.4 s | C09 | pings | K+H | 1862 | 1896 | +0.03 | 15 / 16 | 45–89 | 26–50 |
| 33 | 144.9 s | C09 | pings | K+H | 6572 | 6644 | +0.02 | 16 / 16 | 86–91 | 49–52 |
| 34 | 147.4 s | C09 | pings | K+H | 7599 | 7652 | +0.01 | 9 / 16 | 15–118 | 9–67 |
| 35 | 149.9 s | C09 | gated | K+H | 6062 | 6054 | -0.00 | 4 / 6 | 42–85 | 24–48 |
| 36 | 152.4 s | C10 | gated | K+H | 6514 | 6574 | +0.01 | 4 / 6 | 33–93 | 19–53 |
| 37 | 154.9 s | C10 | gated | K+H | 1021 | 998 | -0.03 | 5 / 6 | 36–53 | 20–30 |
| 38 | 157.4 s | C10 | gated | K+H | 1081 | 1086 | +0.01 | 4 / 6 | 20–45 | 11–26 |
| 39 | 159.9 s | C10 | gated | K+H, S 12 | 1506 | 1501 | -0.00 | 6 / 6 | 46–47 | 26–27 |
| 40 | 162.4 s | C11 | gated | K+H+S | 1465 | 1451 | -0.01 | 3 / 6 | 25–47 | 14–27 |
| 41 | 164.9 s | C11 | gated | K+H+S | 6677 | 6747 | +0.01 | 5 / 6 | 46–102 | 26–58 |
| 42 | 167.4 s | C11 | gated | K+H+S | 1243 | 1237 | -0.01 | 5 / 6 | 40–51 | 23–29 |
| 43 | 169.9 s | C11 | gated | K+H+S | 1557 | 1547 | -0.01 | 4 / 6 | 36–55 | 20–31 |
| 44 | 172.4 s | C12 | gated | K+H+S | 978 | 979 | +0.00 | 4 / 6 | 21–44 | 12–25 |
| 45 | 174.9 s | C12 | gated | K+H+S, OH 13 15 | 405 | 406 | +0.00 | 2 / 6 | 24–26 | 14–15 |
| 46 | 177.4 s | C12 | gated | K+H+S+OH+CY | 450 | 446 | -0.01 | 1 / 6 | 24–28 | 14–16 |
| 47 | 179.9 s | C12 | gated | K+H+S+OH+CY | 663 | 683 | +0.04 | 3 / 6 | 30–108 | 17–61 |
| 48 | 182.4 s | C13 | gated | K+H+S+OH+CY | 8250 | 8361 | +0.02 | 4 / 6 | 88–97 | 50–55 |
| 49 | 184.9 s | C13 | gated | K+H+S+OH+CY | 8173 | 8380 | +0.04 | 4 / 6 | 89–99 | 50–56 |
| 50 | 187.4 s | C13 | gated | K+H+S+OH+CY | 7706 | 7767 | +0.01 | 2 / 6 | 29–95 | 16–54 |
| 51 | 189.9 s | C13 | gated | K+H+S+OH+CY | 416 | 416 | +0.00 | 1 / 6 | 23–34 | 13–19 |
| 52 | 192.4 s | C14 | gated | K+H+S+OH+CY | 873 | 849 | -0.04 | 3 / 6 | 29–42 | 16–24 |
| 53 | 194.9 s | C14 | gated | K+H+S+OH+CY | 1051 | 1046 | -0.01 | 1 / 6 | 28–40 | 16–23 |
| 54 | 197.4 s | C14 | gated | K+H+S+OH+CY | 654 | 639 | -0.03 | 1 / 6 | 32–44 | 18–25 |
| 55 | 199.9 s | C14 | gated | K+H+S+OH+CY | 1015 | 1018 | +0.00 | 2 / 6 | 39–50 | 22–28 |
| 56 | 202.4 s | C15 | gated | K+H+S+OH+CY | – | – | – | 0 / 6 | 28–95 | 16–54 |
| 57 | 204.9 s | C15 | gated | K+H+S+OH+CY | – | – | – | 0 / 6 | 25–93 | 14–53 |
| 58 | 207.5 s | C15 | gated | K 0 4 8 12 | 4074 | 4073 | -0.00 | 5 / 6 | 57–76 | 32–43 |
| 59 | 210.0 s | C15 | gated | K 0 4 8 12 | 1055 | 1066 | +0.02 | 6 / 6 | 31–44 | 18–25 |
| 60 | 212.5 s | C16 | gated | K 0 4 8 12 | 1173 | 1179 | +0.01 | 6 / 6 | 42–42 | 24–24 |
| 61 | 215.0 s | C16 | gated | K 0 4 8 12 | 1893 | 1871 | -0.02 | 6 / 6 | 42–56 | 24–32 |
| 62 | 217.5 s | C16 | gated | K 0 4 8 12 | 3279 | 3302 | +0.01 | 6 / 6 | 63–70 | 36–40 |
| 63 | 220.0 s | C16 | gated | K 0 4 (end) | 3181 | 3157 | -0.01 | 6 / 6 | 62–64 | 35–36 |
| 64 | 222.5 s | D01 | gated | – | 693 | 670 | -0.05 | 3 / 6 | 19–50 | 11–28 |
| 65 | 225.0 s | D01 | gated | – | – | – | – | 0 / 6 | 15–24 | 9–14 |
| 66 | 227.5 s | D01 | gated | – | – | – | – | 0 / 6 | 11–17 | 6–10 |
| 67 | 230.0 s | D01 | gated | – | 215 | 215 | +0.00 | 2 / 6 | 12–18 | 7–10 |
| 68 | 232.5 s | D02 | gated | – | 655 | 656 | +0.00 | 6 / 6 | 22–41 | 12–23 |
| 69 | 235.0 s | D02 | gated | – | 1612 | 1592 | -0.02 | 6 / 6 | 38–69 | 22–39 |
| 70 | 237.5 s | D02 | gated | – | 969 | 983 | +0.02 | 5 / 6 | 24–46 | 14–26 |
| 71 | 240.0 s | D02 | gated | – | 434 | 434 | +0.00 | 6 / 6 | 24–36 | 14–20 |
| 72 | 242.5 s | D03 | gated | – | 271 | 259 | -0.06 | 6 / 6 | 15–32 | 9–18 |
| 73 | 245.0 s | D03 | gated | – | 2258 | 2246 | -0.01 | 6 / 6 | 41–96 | 23–54 |

## 2. The drums (A2): what the reference plays

The method:
* I subtracted the bass, using bars without drums at the same pitch-loop position as a template.
* I split the signal into bands: 30–150 Hz, 1–4 kHz, 4–16 kHz, and narrow bands around the metallic lines.
* I detected onsets per step on the 16-step grid and averaged the hits of each voice.

The drum section runs from **123.55 s (bar 24, step 8) to about 221.2 s (bar 63)**.

| bars | time | pattern (16-step positions, 0 = the downbeat) |
|---|---|---|
| 24 | 123.5 s | entry: kick 8, 11, 12; closed hat 10, 14 |
| 25–38 | 124.8–159.9 s | **kick 0, 4, 8, 11, 12**; **closed hat 2, 6, 10, 14** (the off-beat 8ths) |
| 39 | 159.9 s | + snare 12 (the pickup) |
| 40–44 | 162.4–174.9 s | + **snare 4, 12** |
| 45 | 174.9 s | + open-hat "tick" 13, 15 (a pickup) |
| 46–57 | 177.4–207.5 s | the full kit: kick 0 4 8 11 12, snare 4 12, hat 2 6 10 14, **metallic cymbal 3, 5, 11, 13** (3 and 11 strongest), **5.8 kHz tick 1, 7, 9, 15** |
| 58–62 | 207.5–220 s | the break-down: **kick alone 0, 4, 8, 12** (four on the floor) |
| 63 | 220 s | kick 0, 4, then the drums stop |

Swing: none. The onsets sit +0.9 ms from the straight grid (σ ≈ 2 ms). Accents: the kick is the same every time. The
cymbal alternates loud and soft (3 and 11 loud, 5 and 13 about −3 dB).

**Confidence.** High for the kick, closed hat and snare: they are clean in every bar of their sections. Medium for the
open-hat tick versus the cymbal split: both are metallic, and I separate them by band (5.8 kHz line versus 8.5–9 kHz
cluster) and by decay. Low for the bar-45 pickup: there are only two hits.

**Is it a 606?** Mostly yes. The hats and cymbal are clusters of inharmonic metallic lines, the sound of six detuned
square oscillators: 2666 2848 3032 3410 4099 4374 5080 5540 8748 9920 10233 11520 12296 13122 Hz. The snare is a noise
band with almost no tone. The closed hat is short and bright. **The kick is not a 606 kick.** A 606 kick is a short
damped sine at one pitch. This kick falls from 226 Hz to 47 Hz over 200 ms, which is an 808-style pitch drop. The kick
also clips in the reference (its peaks reach 0 dBFS).

Per-voice measurements (averaged hits, bass template subtracted):

| voice | pitch / lines | spectrum (1/3 oct, dB re max) | centroid | decay (dB at ms) | level |
|---|---|---|---|---|---|
| kick | 226 → 217 → 202 → 150 → 100 → 85 → 56 → 47 Hz at 1/5/10/15/30/60/100/160 ms | click: 2–8 kHz −12 dB re all in the first 5 ms. HF −10 dB at 6.5 ms, −20 at 10 ms. | – | −6/17, −10/20, −20/84 | peaks ~0 dBFS |
| snare | no stable tone | flat 0.9–11 kHz: 897 0 · 1131 −8.5 · 1425 −9.5 · 1795 −8.3 · 2262 −7.7 · 2850 −6.5 · 3591 −5.7 · 4525 −4.6 · 5701 −3.8 · 7183 −4.1 · 9050 −3.9 · 11403 −6.2 | 3782 Hz | −6/24, −10/66, −20/126 (1–16 kHz) | |
| closed hat | metallic | 2850 −19 · 3591 −11.2 · 4525 −8.1 · 5701 −4.4 · 7183 −2.8 · 9050 −0.2 · 11403 −3.5 | 5832 Hz | −6/12, −10/18, −20/42, −30/54 (4–16 kHz) | |
| open-hat tick | a 5.8 kHz peak with skirts | 2262 −8.9 · 2850 −11.5 · 3591 −10.1 · 4525 −8.5 · 5701 0 · 7183 −8.6 · 9050 −12.4 · 11403 −15 | ~5.8 kHz | −6/36, −10/60, −20/132 | |
| cymbal | the 14 lines above (line contrast ~14 dB) | 2262 −9.2 · 2850 −13.3 · 3591 −12.5 · 4525 −6.2 · 5701 −2.9 · 7183 −6.7 · 9050 0 · 11403 −1.3 | 5767 Hz | −20 dB at ~90 ms (8.5–9 kHz) | |

Balance: the synth alone (bars 5–16) is −12.9 dBFS RMS; with the full kit (bars 46–57) it is −10.8 dBFS. So the drums
together are about **−15 dBFS RMS, 2.1 dB under the bass**.

## 3. How the instrument plays it (C)

### The sweep without a player

The matrix amount (ENV → LPG, the "sweep knob" of A04) **cannot be locked**: lock lanes hold sound parameters, not route
amounts. A04's hand sweep is that amount. The equivalent that can be locked is **velocity**:
* `rp_voice.c` scales the ENV → LPG route by `1 − LPG_VEL · (1 − vel)`.
* With LPG VEL at 1.0, a step's velocity is exactly the fraction of the route amount.
* MOTM ACID's gate is a bare gate (E.DECAY 0, no strike), so the velocity changes nothing else.

So each chain pattern's T1 is MOTM ACID with three changes: **LPG VEL 1.0, ENV → LPG 72, LEVEL 0.757** (−2 dB, for the
drum balance). Every trig's velocity is the knob position for that step: amount = v · 72 / 127, from 1 to 72.

The velocities were fitted in a **closed loop**:
1. Render the chain.
2. Measure every step with the same 90th-percentile fit used on the reference.
3. Correct each step's target by 0.8 × its log error.
4. Repeat, three rounds.

`m606.py gen iter` rewrote the `MF-DATA` block in rp_factory.c (the data lives in data/factory since ADR 0026).
Result then: per-bar error rms 0.036 octave, max 0.25 octave (bar 34), 0 of 74 bars over 0.3 octave. **That figure no
longer holds.** It was measured with the SERIES band limit at 11.6 kHz under the bright peaks, and with the reference's
hats read as bass in the drum bars. With the current engine the same tool reads rms 0.092, max 0.56 octave. Per step,
on the refit's estimator, it was rms 0.260, max 1.91 octave over the 526 readable steps.

**Refit, 18 Dec 2026, at the owner's request** (`python3 tools/render/m606.py refit`; notes/accent.md "Velocity refit"):
* The loop works on velocity directly: −0.8 × error / the measured slope per round, at most 16 per round.
* It changes only the `vel` of the bass's existing trigs in C01 – D03.
* It ran four rounds plus two that did not improve. 245 of 667 velocities changed; the range is now 7–118.
* **Per-step error over the 526 readable steps: rms 0.027 octave, max 0.11 octave, none over 0.15.**
* The quantisation floor: ±0.018 octave at 6–13 kHz and ±0.043 octave at 0.2–1 kHz (half a velocity step).
* Per bar (the table in section 1): at most 0.06 octave. The old tool reads rms 0.031, max 0.12.

Bar 34 is no longer short. The earlier "ping regime saturates" was the hats in the old reading. Bar 34 now reads 7.6 kHz
against the reference's 7.6 kHz.

The three regimes:

| regime | how it is written |
|---|---|
| gated | A04's way: trigs only on the ON steps, with lengths 1/2/3 steps. Every step carries a TUNE lock; the off steps are trigless lock trigs. |
| pings | a trig on every step, length 3/4 step (`MF_PING`), TUNE 0 |
| legato | a trig on every step, length 1 step, so the gate stays open |

### The drums

Drums are on their own tracks, unmuted and unconditional. Nothing is behind FILL any more.

| track | sound | note | velocity | length |
|---|---|---|---|---|
| T2 | 606 KICK | F#1 (30) | 127 | 1 step |
| T3 | 606 SNARE | G3 (55) | 127 | 1 step |
| T4 | 606 HAT | F#4 (66) | 127 | ½ step |
| T5 | 606 OPENHAT (track LEVEL 0.5) | F#4 | 100 | 1 step |
| T6 | 606 CYMBAL (track LEVEL 0.6) | F#3 (54) | 127 on 3 and 11, 90 on 5 and 13 | 2 steps |
| T7, T8 | | | | LEVEL 0 |

The per-bar section code is `MF_DRUM`, written out by `mf_drums()`. The render plays the transcription exactly. Each
track was rendered solo and its onsets detected: **370 of 370 track-bars match**, and the onsets are −0.2 ms from the
grid (max 0.5 ms).

### The chain and the song rows

| row | pattern | name | bars | ref time | what happens |
|---|---|---|---|---|---|
| 1–7 | B01–B07 | LANTERN | | | the other piece (notes/demo-song.md). **END on row 7.** |
| **8** | **C01** | MF 01 | 0–3 | 62.3 s | **start here**: the bass enters at step 7, legato, bright |
| 9 | C02 | MF 02 | 4–7 | 72.3 s | legato → gated |
| 10–12 | C03–C05 | MF 03–05 | 8–19 | 82.3 s | gated sweeps; pings from bar 17 |
| 13 | C06 | MF 06 | 20–23 | 112.3 s | pings |
| 14 | C07 | MF 07 | 24–27 | 122.3 s | **the drums enter** (bar 24, step 8) |
| 15–17 | C08–C10 | MF 08–10 | 28–39 | 132.4 s | kick + hat; gated again from bar 35; the snare pickup in bar 39 |
| 18 | C11 | MF 11 | 40–43 | 162.4 s | + snare |
| 19 | C12 | MF 12 | 44–47 | 172.4 s | open-hat pickup, then the full kit from bar 46 |
| 20–21 | C13–C14 | MF 13–14 | 48–55 | 182.4 s | the full kit |
| 22 | C15 | MF 15 | 56–59 | 202.4 s | full kit → kick alone (bar 58) |
| 23 | C16 | MF 16 | 60–63 | 212.5 s | four on the floor; the drums stop in bar 63 |
| 24 | D01 | MF 17 | 64–67 | 222.5 s | **the dark passage** (bars 65–67) |
| 25 | D02 | MF 18 | 68–71 | 232.5 s | opens again |
| 26 | D03 | MF 19 | 72–73 (32 steps) | 242.5 s | the tail. **END**: the song stops. |

Each row plays its pattern once, with no mutes. The length is the real one: **185.2 s** (74 × 16 steps at 95.9 bpm;
the reference is 185.25 s). The 64-step patterns hold four bars, so 19 patterns fit easily and nothing had to be
condensed.

### How to play it on the instrument

Changed 17 Dec 2026 (ADR 0024): LANTERN was removed, so MOTM FULL is now the only song, on rows **1 – 19**, with its
END on row 19. BPM/PAT is on in the factory project, so it plays at 95.9 bpm with no extra key.

The factory content loads only into a **fresh project**. A saved project keeps its own song.

1. Press **K6 (SEQ)**.
2. Open the **SONG** tab.
3. Press **F1 SONG** so it is lit.
4. Press **PLAY**. MOTM FULL runs for 3:05 from row 1 and stops by itself after D03 (row 19).
5. To hear it again, press **PLAY** again. STOP once pauses; STOP twice goes back to row 1.

A host transport now reaches the whole song: it starts on row 1. `test_factory.c` (`test_mf_mix`) plays it this way.
The row numbers 8 – 26 elsewhere in this note are from before the change; subtract 7 to get today's rows.

To sweep by hand instead, load **A04 "MOTM"** (PATTERN tab, pad 4) and turn the ENV → LPG amount of T1. That is the
reference's one bar, unchanged. Hold FILL for its old kick and hat.

**F5 END** on the SONG page sets or clears the one END. An END on an earlier row makes the song stop there.
With no END, the song still stops after its last row, row 19. Press F5 on row 19 to put the END back.

## 4. The kit (B): recipes and scores

Every voice is the harmonic oscillator (sliders, SERIES, TILT), the folder, the mod oscillator (FM/AM), WOOD and the
vactrol in **GATE** mode (its cutoff stays above 10 kHz, so it works as a VCA) with LPG VEL 1.

The design followed the physics in the brief, mapped onto these modules:
* **The 606 kick and tom are damped sines.** H1 alone, its pitch pulled by ENV → PITCH.
* **A 606 snare is a tone plus band-passed noise.** We have no noise source. RANDOM runs at control rate, at most 50 Hz,
  far too slow for audio. So the "noise" is a dense spray of FM/AM sidebands from a near-sine modulator at an inharmonic
  ratio, on eight sliders an octave down.
* **606 hats and cymbals are six detuned squares through band-pass filters.** Here they are the series (SERIES) tilted
  upward, folded, then FM'd and AM'd at non-integer ratios. That gives clusters of inharmonic lines, which is the same
  kind of spectrum.

The recipes were found by a random/local search (`m606.py search`) against the reference measurements of section 2,
then rounded. The cost combines four terms: the 1/3-octave shape, the centroid, the decay times, and the line contrast
for the cymbal. The searches also required a sane level at LEVEL 1.

Below are the non-default parameters, as `render fmt` prints them through `rp_param_format`:

| | 606 KICK (30) | 606 SNARE (31) | 606 HAT (32) | 606 OPENHAT (33) | 606 CYMBAL (34) | 606 TOM (35) |
|---|---|---|---|---|---|---|
| TUNE | 0 | −12 st | +2 st | −1 st | −9 st | 0 |
| H1–H8 % | 100 0 0 0 0 0 0 0 | 79 42 72 84 4 88 10 91 | 56 100 7 6 50 8 29 83 | 90 33 63 53 83 12 12 72 | 18 66 48 68 61 25 0 83 | 100 0 0 0 0 0 0 0 |
| SERIES | – | – | 100 % | – | 100 % | – |
| TILT | – | −6 | +53 | +5 | +15 | – |
| FOLD / SYM | 0 | 4 % / +23 | 80 % / +21 | 10 % / +40 | 73 % / −1 | 0 |
| WOOD / W.TONE | 0 | 39 % / 0 % | 31 % / 22 % | 2 % / 91 % | 8 % / 57 % | 20 % / 30 % |
| M.RATE | 1:16.0 | 1:8.26 | 1:5.00 | 1:2.27 | 1:2.21 | 1:16.0 |
| M.SHAPE | – | 17 % | 86 % | 0 % | 3 % | – |
| FM / AM | 0 / 0 | 38 % / 31 % | 27 % / 52 % | 100 % / 55 % | 75 % / 13 % | 0 / 0 |
| MODE | GATE | GATE | GATE | GATE | GATE | GATE |
| DECAY / RESO | 60 % / 0 | 77 % | 40 % | 73 % | 53 % | 55 % / 0 |
| VEL | 100 % | 100 % | 100 % | 100 % | 100 % | 100 % |
| E.DECAY | 224 ms | 159 ms | 39 ms | 68 ms | 249 ms | 153 ms |
| LEVEL | 0.0 dB | −1.4 dB | 0.0 dB | 0.0 dB | 0.0 dB | −2.8 dB |
| SEND | 0 | 0 | 0 | 0 | 0 | 5 % |
| routes | ENV→LPG +50, ENV→PITCH +100, ENV→FM +22 | ENV→LPG +50, ENV→FM +20 | ENV→LPG +100, PRESS→FM +30 | ENV→LPG +50, PRESS→FM +30 | ENV→LPG +50, PRESS→FM +30 | ENV→LPG +50, ENV→PITCH +60, ENV→FM +18 |

Notes on the table:
* The PRESS → FM routes do nothing in the sequencer, where pressure is 0. Played from the keys with pressure, they dirty
  the metal. They are also there because the factory rule (test_voice) wants at least two routes per sound.
* "606 OPENHAT" is spelled that way because names have at most 11 characters.

Scores: each voice was rendered alone at its chain note, velocity 1, and measured with the same functions as the
reference (`python3 tools/render/m606.py kit`).

| voice | measured | reference | biggest miss |
|---|---|---|---|
| KICK | pitch 165 161 150 135 104 73 57 49 Hz; decay −6/22 −10/32 −20/78 ms; click −11.4 dB; peak −4.7 dBFS | 226 217 202 150 100 85 56 47; −6/17 −10/20 −20/84; −12 dB | The **start pitch is 165 Hz, not 226**. ENV → PITCH stops at 24 st, and a higher start would raise the whole fall. The **click lasts longer**: HF −20 dB at 26 ms against 10 ms. There is one envelope per voice, so the click's FM cannot die faster than the pitch fall. |
| SNARE | centroid 3687 Hz; decay −6/24 −10/62 −20/134 ms; shape rms 2.1 dB | 3782 Hz; 24/66/126 | **Too much 1.1–1.8 kHz** (+4–5 dB re the band at 897 Hz), and the noise is grainier: sidebands, not noise. The decay is right. |
| HAT | centroid 5724 Hz; decay −6/14 −10/22 −20/40 −30/66 ms; shape rms 1.4 dB | 5832 Hz; 12/18/42/54 | **5.7–7.2 kHz is 5–7 dB low and 11.4 kHz 5 dB low** against the 9 kHz peak: a narrower band than the reference. The tail to −30 dB is 12 ms longer. |
| OPENHAT | centroid 5264 Hz; decay −6/38 −10/60 −20/130 ms; shape rms 1.9 dB | ~5.8 kHz; 36/60/132 | **Skirts too strong** at 4.5 and 7.2 kHz (+4–5 dB), so the 5.8 kHz peak is less isolated. The decay is right. |
| CYMBAL | centroid 5745 Hz; −20 dB at 88 ms; line contrast 14.3 dB; shape rms 4.1 dB | 5767 Hz; ~90 ms; ~14 dB | **2.8–4.5 kHz is 4–8 dB too strong** (the reference has a hole there). The lines are where our partials fall, not at the reference's 2666/2848/3032… Hz. |
| TOM | pitch 196 → 93 Hz; −20 dB at 72 ms | – (no tom in the reference) | Not scored. It is the kick's recipe with a 14-semitone fall. |

The test checks (`test_factory.c` §8, at velocity 1 and each voice's chain note):
* peaks: kick −4.7, snare −8.1, hat −9.0, open hat −7.3, cymbal −4.9, tom −8.1 dBFS;
* −20 dB times: 118, 165, 38, 130, 112, 82 ms (a 5 ms RMS envelope, full band);
* centroids: snare 3.7 kHz, hat 5.7 kHz, open hat 5.3 kHz, cymbal 5.75 kHz;
* kick pitch: 151 Hz (4–16 ms) → 50 Hz (100–180 ms);
* tom pitch: 183 → 93 Hz.

## 5. Measurements (D)

Everything was rendered through `m606 chain` from row 8, with SONG and BPM/PAT on: the voices, then spring, leveller,
master and soft clip, with the default effects. The reference figures are from section 2.

| quantity | ours | reference / target |
|---|---|---|
| sweep, per-step error (refit 18 Dec 2026, 526 readable steps) | **rms 0.027 oct, max 0.11 oct**, 0 steps over 0.15 (was 0.036 / 0.25 per bar, a figure that no longer held: notes/accent.md "Velocity refit") | rms ≤ 0.05, max ≤ 0.2 oct |
| drum pattern | **370/370** track-bars right; onsets −0.2 ms from the grid | the transcription of §2 |
| drums re bass (dry, RMS) | kick + hat −2.2 dB · + snare −2.2 · full kit −1.9 · four on the floor −4.3 | about −2.1 dB |
| section RMS (after the effects) | legato −20.4 · gated −20.1 · pings −20.0 · kick + hat −19.2 · + snare −19.2 · **full kit −19.1** · floor −19.4 · after −20.5 dBFS | peak section about −17 dBFS |
| whole RMS | −19.7 dBFS | |
| true peak before the clipper | **−1.44 dBFS** (4× oversampled); sample peak −1.53 | < −1 dBFS |
| NaN / clipping / stuck notes | 0 / none at the output / −89 dBFS 3 s after the END | |
| length | 185.2 s, stops at its END (test ±0.5 s) | 185.25 s |
| leveller | mean gain reduction 0.6 dB | |
| native render cost | 186.7 s in 3.3 s CPU, 1.8 % of real time (LANTERN: 5.7 %) | |
| `sh tools/build.sh check` | **PASSED**: CPU mean 4.8 %, 99.9th percentile 10.7 %, peak 14 % of a 128-frame block (its own random-play scenario, Node/V8) | |

**The peak section is 2 dB under the −17 dBFS target.** The kit's levels are at their maximum: kick, snare and hat sit
at LEVEL 0 dB / −1.4 dB. With the 2 dB balance held, the coincident kick + snare + cymbal hits set the true peak at
−1.4 dBFS. Raising everything by 2 dB would put those peaks into the soft clipper. The reference does exactly that: its
kick clips. Turning MASTER up 2 dB gives −17 dBFS, with the clipper taking the kick's tips.

**MOTM's matched numbers still hold** (notes/acid-tuning.md §5/§9). Sound 22 and A01–A04 are bit-identical, and
`test_factory` hashes them. Sounds 23–29, B01–B07 and song rows 1–7 are bit-identical to the other agent's version as
well (hashes in §8).

Tests:
* `sh tools/test.sh`: **ALL PASSED** (15/15 native, wasm warning check, build + vibe-check, 10/10 scripted).
* `sh tools/build.sh check`: **PASSED**.
* `sh tests/a11y/flash-check.sh`: **PASSED**.

`test_factory.c` section 8 checks:
* the kit's names and ids, GATE mode and LPG VEL 1;
* per-voice level, decay, centroid and kick/tom pitch fall;
* every chain pattern's header, sounds, steps, conditions (none) and locks;
* **the drum transcription bar by bar**;
* that the dark bars carry low velocities;
* the whole render from row 8: length, all 19 patterns heard and none of LANTERN, no NaN, peak < −1 dBFS, RMS −23…−16,
  drums over the bass alone by 0.3–4 dB, no gap over 2 s under −40 dBFS, silence 3 s after the END.

Section 5 now expects the two ENDs, and the 26-row song table.

## 6. What differs from the reference, and why

* **Kick**: a 165 → 49 Hz fall, against 226 → 47. The click is longer (section 4). These are the limits of one
  envelope per voice and a 24-semitone ENV → PITCH.
* **Snare, hats and cymbal are sidebands, not noise.** Up close they are more "pitched", the "funky" part the owner
  accepted. The snare has too much low-mid; the cymbal is too strong at 3–4.5 kHz, and its lines are not the reference's.
* **No high-pass**: the vactrol is a low pass (GATE mode keeps it open). Anything under a metallic voice's band comes
  from the spectrum itself, which is why the hats' low skirts are only shaped by TILT and the sliders.
* ~~**Bar 34** opens to 6.5 kHz instead of 7.7 kHz.~~ Since the refit (18 Dec 2026) it reads 7.6 kHz against 7.6. The
  earlier shortfall was the reference's hats in the old reading.
* **Tempo**: 95.9 bpm against the reference's 95.88. Over 185 s that is 44 ms; the analyses use our own grid.
* **The voice-overs** (74.5–79 s, 100–104 s) are not reproduced. The sweep under them is interpolated.
* **Level**: 2 dB under target (section 5). Our mix keeps its peaks out of the clipper; the reference clips.

## 7. Engine limits hit, and what a small change would buy

1. **Matrix amounts cannot be locked.** Worked around: velocity × LPG VEL. A lockable "route amount" lane would let A04
   itself carry the sweep. Then the chain could reuse MOTM ACID unchanged, and velocity would stay free for accents.
2. **No noise source**, and RANDOM is control-rate (≤ 50 Hz). Worked around: FM/AM/fold sidebands. An audio-rate RANDOM
   (a "noise" shape on the mod oscillator) would give the snare and hats real noise.
3. **One envelope per voice.** The kick's click cannot be shorter than its pitch fall. A second fast decay (or a
   "strike" that also goes to FM) would fix the click.
4. **The vactrol is low-pass only.** A high-pass or band-pass mode for GATE would carve the hats.
5. **Song rows after an END cannot be reached by a host transport** (`locate()` stops at the first END), and the SONG
   page allows one END. A "song start row" field (or a second song) would make two pieces first-class.
6. **No tempo-neutral path**: no track scale gives 95.9 / 108. BPM/PAT is required.

## 8. Listening files (build/listen/, 48 kHz 16-bit)

| file | what |
|---|---|
| `motm-full.wav` | the whole chain, dry and mono like the reference, normalised to −1 dBFS peak (the dry sum peaks +2.8 dBFS) |
| `motm-full-fx.wav` | the same through spring, leveller, master and soft clip (default effects), stereo |
| `motm-ab-drums.wav` | the reference bars 46–50 (177.4–189.9 s, the full kit), 0.5 s of silence, ours (dry), RMS matched |
| `606-kit.wav` | each voice alone four times a beat apart (kick, snare, hat, open hat, cymbal, tom), then the kit's pattern alone for bars 46–49 |

## 9. Listening checklist for the owner

| question | if the answer is no |
|---|---|
| Does the sweep follow the reference's hand in `motm-ab-drums.wav` and over the whole `motm-full.wav`? | Run `m606.py chain` for the bar. The velocities are in rp_factory.c `MF_VEL` (`m606.py gen` rewrites them). Scale the whole sweep with the bass's ENV → LPG (`MF_AMT` 72). |
| Is the kick heavy enough, and does it "drop" like the reference's? | 606 KICK: ENV → PITCH (100 = 24 st), E.DECAY 224 ms (longer = slower fall), DECAY 60 % (70 % = more low tail). |
| Is the kick's click too long or too clicky? | 606 KICK: ENV → FM 22 (lower = softer click). |
| Does the snare sound like a snare, or like a ringing metal plate? | 606 SNARE: AM 31 % and FM 38 % (more = denser); H2/H4 lower to cut the 1–2 kHz ring; WOOD 39 % for the shell. |
| Are the closed hats bright and short enough? | 606 HAT: E.DECAY 39 ms, DECAY 40 %; TILT +53 (higher = brighter). |
| Is the open-hat tick (bars 45–57) audible but not in front? | T5's LEVEL in the chain patterns (0.5), or its velocity 100. |
| Does the cymbal sound metallic, not like a second snare? | 606 CYMBAL: FOLD 73 % and M.RATE 1:2.21 (move them to change the lines); T6 LEVEL 0.6. |
| Do the drums sit about 2 dB under the bass, as in the reference? | Bass `MF_BASS_LV` 0.757; kick LEVEL. |
| Is the dark passage (from 225 s in the reference, row 24 D01) dark and quiet enough? | `MF_VEL` bars 65–67 (velocities 11–24 = amounts 6–14). MOTM ACID's GATE LEVEL floor. |
| Is it loud enough next to LANTERN and A04? | MASTER +2 dB gives the −17 dBFS target (the clipper then takes the kick's tips). |
| Does it start and stop cleanly from row 8? | SONG page: row 8 GO, PLAY. END must be on rows 7 and 26. |

## 10. Reproduce

```
sh tools/render/m606_build.sh                       # build/render/m606 (renderer + chain)
python3 tools/render/m606.py chain                  # per-bar sweep table and error (renders the chain, bass solo)
python3 tools/render/m606.py chain iter && python3 tools/render/m606.py gen iter   # one closed-loop round (the old fit)
python3 tools/render/m606.py refit                  # the velocity refit (18 Dec 2026): bass trig velocities only
python3 tools/render/m606.py refit-report           # per-step error of the current data, with why a step is unreadable
python3 tools/render/m606.py bar-table              # the per-bar table of section 1
python3 tools/render/m606.py drums                  # the drum transcription of our render
python3 tools/render/m606.py level                  # section levels, true peak, drum / bass balance
python3 tools/render/m606.py kit [voice …]          # the kit against the reference
python3 tools/render/m606.py listen                 # build/listen/*.wav
SEED=1 START=… FIXED=level=1 ROUTES=ENV:LPG:50 python3 tools/render/m606.py search hat 1200   # the recipe search
build/render/m606 info                              # the song rows of the chain
```
The reference recording and `score.py` live outside the tree (scratchpad `ref/`, or `$MOTM_REF`).
