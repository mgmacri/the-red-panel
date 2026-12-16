# VOICE – notes (rp_voice.c, rp_mod.c, rp_keys.c, rp_params.c, rp_factory.c)

## Files

| file | what |
|---|---|
| `firmware/red-panel/rp_map.h` | **my private header** (new, not in the original list): mapping functions, `rp_param_format_snd`, `rp_voice_frames` |
| `firmware/red-panel/rp_params.c` | `RP_PARAM[48]`, group / source / destination names, normalised ↔ natural mappings, `rp_param_format` |
| `firmware/red-panel/rp_mod.c` | envelope, pulser, random, sequential voltage source (control rate) |
| `firmware/red-panel/rp_voice.c` | locks, 8 sources → matrix → osc → LPG → level / pan / send, idle voices, `ST.glow/harm/src/gate/note` |
| `firmware/red-panel/rp_keys.c` | note stack, mono last-note + legato, arpeggiator, hold |
| `firmware/red-panel/rp_factory.c` | 19 sounds, the kit (sounds 0–7), `rp_factory_load` with the demo pattern A01 "POSSUM STRUT" |
| `tests/native/test_mod.c`, `test_keys.c`, `test_voice.c` | the tests |
| `tests/native/stub_osc_for_voice.c`, `stub_lpg_for_voice.c`, `stub_seq_for_voice.c`, `stub_voice_for_keys.c/.h` | stubs |

## How to run the tests

```
F=firmware/red-panel; T=tests/native
sh $T/run.sh $T/test_mod.c   $F/rp_mod.c $F/rp_params.c $F/rp_factory.c $F/rp_core.c $T/stub_seq_for_voice.c
sh $T/run.sh $T/test_keys.c  $F/rp_keys.c $T/stub_voice_for_keys.c
sh $T/run.sh $T/test_voice.c $F/rp_voice.c $F/rp_mod.c $F/rp_keys.c $F/rp_params.c $F/rp_factory.c $F/rp_core.c \
   $T/stub_osc_for_voice.c $T/stub_lpg_for_voice.c $T/stub_seq_for_voice.c
# against the real oscillator, gate, rp_pattern_init and RP_FX_PARAM (stub-reading expectations are compiled out):
sh $T/run.sh $T/test_voice.c -DREAL_DSP $F/rp_voice.c $F/rp_mod.c $F/rp_keys.c $F/rp_params.c $F/rp_factory.c $F/rp_core.c \
   $F/rp_osc.c $F/rp_lpg.c $F/rp_fx_params.c $F/rp_edit.c
sh $T/wasmcheck.sh $F/rp_params.c $F/rp_mod.c $F/rp_voice.c $F/rp_keys.c $F/rp_factory.c
```

State on 16 Dec: all four runs PASS under ASan/UBSan, wasmcheck warning-free for the five files.
What they cover: mapping round trips / ranges / monotony, every format string ≤ 11 chars; envelope stage timings per
mode at 44.1k and 96k with fixed and ragged chunks; pulser period FREE and SYNC; random statistics, smoothness,
draw-on-gate; SVS stepping; each matrix destination at its documented depth, OFF routes inert; locks override /
replace / release; strike + velocity; portamento and slide time; pan law; idle voices (call counts); click-free
all_off; a module returning NaN / runaway; arp order per mode, octaves, gate length, sample-exact timing at four
rates and three sample rates; hold / latch; legato; factory sounds and all 64 patterns valid; each kit sound makes
sound from a key with no setup (also with the real DSP); 30 s of random events + a corrupt project, no NaN.

## Decisions (and why)

**Parameters**
- Curves: exponential `lo·(hi/lo)^v` for rates and times; sustain and portamento use `max·(2^(8v)−1)/255` so that 0
  is really 0. Level is a square law (0.5 → −12 dB), printed in dB.
- Mod ratio (HIGH): 0.25..16 over six octaves, snapped to 0.25 0.5 0.75 1 1.5 2 3 4 5 6 7 8 9 10 12 16 within ±0.035
  octave of each; free (inharmonic) in between.
- Pulser SYNC divisions: 1/1 1/2 1/2T 1/4 1/4T 1/8 1/8T 1/16 1/16T 1/32 (10 steps over the knob).
- `daw = 1` on 14: scan center / width / tilt, fold, wood, mod rate, fm, gate level / decay / reso, env decay, level,
  pan, send.
- `CYCLE` is the display name of SELF-CYCLING (11-character limit).

**Modulation sources**
- Envelope: linear attack from the current level (no click on retrigger), decay exponential in shape but ending
  exactly at its time. SUSTAINED: a short trig still completes the attack, then decays.
- **SELF-CYCLING cycles only while the gate is high, and the pulser fires the envelope only while the gate is
  high.** A gate-less Easel would cycle / pulse for ever; here STOP and ALL OFF must be able to silence a track.
  Hold a key, latch it with HOLD, or give a step an endless length (len 255) to let them run.
- Pulser: fires the moment it is switched on; in SYNC it starts over when `ST.playing` goes 0 → 1. It is tempo-
  locked in rate but not phase-locked to the sequencer's position (no API for that) – see gaps.
- Random: new value at RND RATE, on every note and on every envelope firing (so a pulsed / cycling patch gets a new
  value per event, as a 266 clocked by the pulser would). SMOOTH = the fraction of the clock period spent sliding.
- SVS: before the first note it sits on stage 1; the first note plays stage 1, the next stage 2 … Legato notes
  (slide) do not step it.

**Voice**
- The envelope reaches the gate only through the route ENV → LPG (as briefed). A note itself STRIKES the vactrol:
  `strike = 1 − LPG_VEL·(1 − velocity)`.
- Two additions I judged musically necessary: (1) the same velocity factor scales the ENV → LPG route, otherwise
  sustained sounds ignore velocity; (2) when ENV → LPG is ON and the attack is longer than 5 ms the strike is
  scaled by `5 ms / attack`, otherwise slow-attack sounds (DRONE, HARM SWEEP) would always start with a ping.
- A slide (`slide = 1`) onto a voice whose gate is low strikes after all (303-style: a slide only ties notes that
  overlap). The glide still happens.
- Portamento: exponential approach in the pitch domain, PORTA = the time to cover ~95 %. A slide with PORTA off
  glides in 60 ms. Only the key glides; tune, bend and PITCH modulation are added after it.
- KEY source = (glided note − 60) / 48, clamped ±1. PRESSURE and PRESET are slewed (15 ms).
- `rp_voice_preset(track, which)` overrides the keyboard's choice for that track until `RP.keys.preset` changes.
- `rp_voice_all_off` releases gates **and drops the track's parameter locks** (a lock on LPG LEVEL or the pulser
  would otherwise keep sounding after STOP).
- IDLE: a voice is skipped (no osc, no LPG call) when nothing can open its gate (no strike, control ≤ 0.001 –
  counting the full reach of a MOD → LPG route, since an idle voice's mod oscillator is frozen) and its vactrol has
  been dark (glow < 0.001, or the output below −90 dB) for 100 ms. The last chunk fades; waking up snaps the mixer
  gains so a strike out of silence keeps its edge. A held but silent key idles too.
- Safety net: a chunk whose energy is NaN / infinite / absurd is dropped and the track's osc + LPG are reset.
  Parameters read from `RP` are clamped; a NaN falls back to the default.

**Keyboard**
- The arpeggiator runs on the voices' sample clock (`rp_voice_frames()`), events are absolute frame positions with
  the fractional step length carried over: no drift, and it does not matter how main.c combines its horizon with
  the sequencer's. It starts the instant the first key lands (not quantised to the sequencer's grid).
- UP-DOWN does not repeat the end notes; RANDOM never plays the same position twice running.
- Releasing all keys lets the sounding arp note finish its gate time.
- HOLD: keys latch; the first key played when all keys are up replaces the chord; switching HOLD off drops what is
  only latched. Switching the arp on / off hands the held keys to the other player.
- `RP.keys.legato` defaults to 0 in `rp_factory_load`: with percussive LPG sounds, legato would make overlapping
  playing silent – house rule 1.

**Factory**
- Sounds are written as differences from the INIT sound + routes. Routes that are OFF still carry a default amount
  (+40, PITCH +8) so that toggling a pad on the MATRIX page does something at once.
- Levels were balanced by ear-less measurement through the real rp_osc / rp_lpg (peaks 0.2 – 0.5 per voice). The
  demo through the real sequencer: all 8 tracks sound, mix peak ≈ 1.1 and −15 dBFS RMS **before** the levelling
  amplifier / master / soft clip.

## CPU

Per chunk and track: copy 48 parameters, `rp_mod_tick` (one `vd_exp2`, mappings cached), the matrix (only ON
routes), and for a sounding voice 3–4 `vd_exp2` (pitch, mod rate, glide) + two `vd_sin`; per sample only the mix
(3 multiply-adds + 3 ramps) and an energy sum. Native x86, 8 voices: sounding 1.9 % of real time (almost all of it
in rp_osc / rp_lpg), all idle 0.08 %.

## Known gaps

- The SYNC pulser and the arpeggiator follow the tempo but are not phase-locked to the sequencer's position.
- While a voice is idle `ST.harm` keeps its last values (the oscillator is not called): the display should draw
  sliders from the sound, and use `ST.harm` for the lit, modulated state.
- The factory sounds and the demo were designed by reasoning and level measurement, not by ear. They want an hour
  of listening and tuning.
- Arp + sequencer on the same track share the mono voice (last event wins) – by design, but untested musically.
