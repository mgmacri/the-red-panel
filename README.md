# THE RED PANEL

A West Coast instrument for the VIBE FM: eight monophonic voices – a harmonic oscillator, a modulation oscillator, a
wavefolder and a "wood" body into a vactrol low pass gate – patched through an 8 × 8 matrix from the pads, played from an
Easel-style keyboard and a 64-step sequencer with parameter locks, trig conditions and a song mode. Two effects: a spring
reverb and an optical levelling amplifier. Each voice also has a noise source (LOW, FLAT or HIGH, after the Buchla 266's noise outputs) and a second envelope, a function generator after one channel of the Buchla 281e, with its own depths for pitch, gate and noise. A voice has 57 parameters. Plain C, compiled to one `.wasm` that runs in the VIBE FM VST plugin, in the
browser and on the VIBE FM hardware. Built with the VIBE FM SDK.

It ships with 30 factory sounds (29 and INIT, the plain init sound), 20 factory patterns (A01 and banks C and D) and one demo, the 19-row song MOTM FULL: PLAY
plays it in a fresh project (song mode is on) and it stops by itself. MOTM FULL is a 3 min 5 s song
of the whole segment of a reference recording of a resonant low pass gate, with its filter sweep written into the notes'
velocities. Its drums are a 606-style kit made by additive synthesis from
the instrument's own modules (the additive oscillator, the noise source and the function generator): no samples. The factory song loads into a fresh project only. All of it is
checked by measurement and tests; nobody has listened to it yet. See `docs/OPERATOR-MANUAL.md` sections 10.4 to 10.6.

## Build

```sh
git clone https://github.com/Vibe-FM-SDK/vibe-fm-sdk sdk     # the SDK is not vendored (pinned in CI: bf4b58f)
pip install ziglang==0.13.0                                   # Zig 0.13.0; or a `zig` on your PATH
printf '#!/bin/sh\nexec python3 -m ziglang "$@"\n' > ~/bin/zig && chmod +x ~/bin/zig   # … as a command named zig
# also needed: Python 3 (standard library only) and a host C compiler (cc: clang or gcc) – the factory content is built
# from text with the firmware's own code (data/factory, docs/CONTENT.md)
sh tools/build.sh                                             # -> build/red-panel.wasm + build/red-panel.zip
sh tools/build.sh check                                       # … and the SDK's vibe-check on it
```

## Run

```sh
sh tools/build.sh emu                # build, check, then the device in the browser: http://127.0.0.1:8766
# in a DAW: drop build/red-panel.zip onto the VIBE FM VST window
# keys play the selected track at once; PLAY plays the demo, MOTM FULL, from row 1 (fresh project); HOME shows every control
# loop one pattern instead: K6 SEQ, tap SONG, F1 SONG (off), DATA to the pattern, PLAY; F1 SONG again = the song
# K1 SOUND · K2 GATE · K3 MATRIX · K4 KEYS · K5 FX · K6 SEQ · RETURN = the playing page
# the project saves itself a few seconds after an edit, and whenever the DAW saves
# PROJECT (the chip above the four values, SHIFT + REC or MENU, on every page): SAVE / SAVE AS (7 named slots) / LOAD /
# NEW (blank: INIT on every track) / CLEAR ALL, each erase confirmed by a 1.5 s hold (ADR 0028)
```

## Test

```sh
sh tools/test.sh                     # native unit tests (ASan/UBSan), warnings, content guard + export, build + vibe-check,
                                     # scripted performances
sh tools/test.sh --native            # the unit tests only (needs clang or gcc, no Zig)
sh tools/test.sh --skeleton          # the platform skeleton with stub modules (tests/stubs)
node sdk/tools/wasmtest.mjs build/red-panel.wasm tests/scripts/play.json out/    # one script by hand: audio.wav + PNGs
# results: build/wasmtest/<script>/ (audio.wav, pictures, result.json) and build/test-logs/
```

## Layout

```
ARCHITECTURE.md          the brief: product, rules, who owns what, the signal flow
firmware/red-panel/      the firmware (folder name = firmware id); every *.c here is compiled and linked
  rp.h rp_ui.h           the contracts: shared types, the project (RP), the status (ST), every module's API
  main.c                 the four callbacks: events in, commands to the audio flow, the output chain
  rp_store.c rp_daw.c    the project on the host's storage; parameters, mixer and Editor for the DAW
  rp_osc.c rp_lpg.c rp_voice.c rp_mod.c rp_keys.c   the voice and its keyboard
  rp_seq.c rp_edit.c     the sequencer and its editing
  rp_spring.c rp_comp.c  the two effects
  rp_ui*.c               the display and the controls
  rp_factory.c           loads the factory project; the content itself is data (below)
data/factory/            the factory sounds, patterns, demo song and fresh-project settings, as text (docs/CONTENT.md)
tests/native/            unit tests (host compiler + the SDK's own vd_* maths)
tests/scripts/           wasmtest scripts: boot, play, tour, torture …
tests/stubs/             stand-ins for modules, for private builds and unit tests
tests/fixtures/          test data (tests never read data/factory, except the tests of the content itself)
tools/                   build.sh, test.sh, private-build.sh; factory/ = the content pipeline and its guard
docs/  notes/  art/      requirements and manual; one note per module; the artwork's sources
sdk/                     the VIBE FM SDK – a clone or a link, never edited, not part of this repository
```

## Licence

The firmware is free software: **GPL-3.0-or-later** (SPDX lines in every file). The VIBE FM SDK is Apache-2.0, belongs
to its authors and is not included here; it is fetched at build time. "VIBE FM" is a trademark of its owner – this is a
firmware *built with the VIBE FM SDK*.

## Credits and inspirations

Written for the VIBE Box Challenge, December 2026. The instrument is an original design. It stands in the West Coast
tradition and names its inspirations as inspirations only – no code, circuits' schematics or artwork of any product
were copied, and none of the companies below is affiliated with or endorses it:

- Don Buchla's instruments: the Music Easel, the complex oscillator and its wavefolder, the low pass gate, the source of
  uncertainty, the sequential voltage source – and the red panels that gave it its name
- Verbos Electronics (the harmonic oscillator idea) and Make Noise
- the Teletronix LA-2A (optical levelling), spring reverb tanks
- Elektron's Digitakt (how a step sequencer with parameter locks, conditions and a kit per pattern feels)
- OberVave 3 in the SDK (GPL), read for how a firmware talks to a DAW
