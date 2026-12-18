# THE RED PANEL – architecture brief (read this first)

A native Vibe (VIBE FM SDK, plain C → one `.wasm`): a **West Coast** instrument in the Buchla / Verbos / Make Noise
tradition. Named after Buchla's red-panel modules. Two-day hackathon build (16–18 Dec 2026); the VIBE Box Challenge deadline is 27 Dec 2026 (owner, from the contest page).

## Product in one paragraph

Eight tracks. Each track is one monophonic West Coast voice: a **harmonic oscillator** (8 harmonic sliders + scan
centre / width / tilt, à la Verbos Harmonic Oscillator / Buchla 148), a **modulation oscillator** (FM / AM, low or
audio range), a 259-style **wavefolder**, a **"wood" body** (rich, woody harmonics are a product goal), into a
**Buchla 292 low pass gate with a slow vactrol** (the star of the show: pluck it and it rings like a bongo). Per-track
modulation sources in Easel style (attack/sustain/decay envelope, pulser, random, 5-stage sequential voltage source,
pressure, key, preset voltages) go through an **8 × 8 matrix router toggled from the 16 pads**. A **Digitakt-style
sequencer** (64 steps, parameter locks, trig conditions, micro timing, retrigs, per-track length / scale, 64 patterns in
4 banks, mutes, FILL, **song mode**). A **Music Easel keyboard mode** (arpeggiator, hold, portamento, octave,
four preset voltages, pressure). Exactly two effects: a **Buchla-style spring reverb** and an **LA-2A style optical
levelling amplifier**. The screen looks like a Buchla panel; the mascot is an **opossum with its mouth wide open**.

## Where things are

```
red-panel/
  ARCHITECTURE.md            this file
  firmware/red-panel/        THE FIRMWARE (folder name = firmware id). Every *.c here is compiled and linked.
    rp.h                     THE CONTRACT: shared types, RP (project), ST (status), every module's API   [integrator]
    rp_ui.h                  THE UI CONTRACT: palette, layout, widgets, pages, shared UI services        [integrator]
    rp_map.h                 VOICE's private header: normalised <-> natural-unit mappings (rp_params.c)  [VOICE]
    rp_core.c                RP, ST, the command ring                                                    [integrator]
    rp_osc.c                 harmonic osc + mod osc + wavefolder + wood                                  [OSC]
    rp_lpg.c                 vactrol low pass gate                                                       [LPG]
    rp_spring.c rp_comp.c rp_fx_params.c   the two effects + their parameter table                       [FX]
    rp_voice.c rp_mod.c rp_keys.c rp_params.c   voice glue, mod sources, keyboard, parameter tables    [VOICE]
    rp_factory.c rp_factory.h   loads the factory project (no content: see "Content pipeline")       [integrator]
    rp_seq.c rp_edit.c       sequencer engine + editing API                                              [SEQ]
    main.c rp_store.c rp_daw.c   the four callbacks, storage, DAW parameters                             [PLATFORM]
    rp_ui.c rp_ui_pages.c    UI core, widgets, PLAY/SOUND/GATE/KEYS/FX pages                             [UI-CORE]
    rp_ui_seq.c rp_ui_matrix.c   SEQ and MATRIX pages                                                    [UI-SEQ]
    rp_mascot.c rp_art.h     the picture blitter + rpw_possum; the opossum itself is data (ADR 0027)     [ART]
    firmware.json icon.png
  data/factory/              THE FACTORY CONTENT as text: sounds, empty pattern, patterns, song, settings (docs/CONTENT.md)
  data/art/possum/           THE MASCOT as text: palette, sizes, the 32 / 88 px drawings, the icon's scene (CONTENT.md s. 9)
  sdk -> ../sdk              the VIBE FM SDK (read sdk/AGENTS.md, sdk/UI-GUIDE.md, sdk/sdk/include/*.h; NEVER edit it)
  tests/native/              native unit tests (host clang + the SDK's own vd_* maths) + their stubs
  tests/stubs/               PLATFORM's stand-ins for every other module (skeleton build, test_store)
  tests/stubs_ui/            UI-CORE's private-build stubs (toy engine)
  tests/stubs_uiseq/         UI-SEQ's native page test (test.sh) + private-build stubs
  tests/stubs_art/           ART's tests (test_art.c: the blitter on tests/fixtures/art; test_art_shipped.c) + a sheet firmware
  tests/scripts/             wasmtest scripts (scripted performances -> WAV + PNG, optional "expect")
  tests/fixtures/            test data: .rpf patterns, factory/ (the test project of native tests), project/ (of scripts)
  tests/content/             the content export test (a project the firmware saved -> text -> the same bytes)
  tools/build.sh             build [check|emu]
  tools/test.sh              EVERY test in one go: native tests, wasm32 warning check, content guard + export, build +
                             vibe-check, scripts
  tools/factory/             the content pipeline: factory.py (text), rpfac.c (the firmware's own store writer), guard.sh
  tools/art/                 the art pipeline: art.py (stdlib rasteriser -> build/gen/rp_art_data.c, icon.png), guard.sh
  tools/private-build.sh     a private wasm of a subset of files (+ stubs)
  art/                       mascot previews for the owner (art/preview/), build-preview.sh, previews.py, test.sh (the mascot tests)
  docs/                      SRS, operator manual, ADRs, playbook artefacts
  notes/                     one file per agent: contract issues, decisions, what is left (integration.md: the integrator)
```

## Hard rules (from the SDK – the build or `vibe-check` fails otherwise)

- No heap, no libc, no `<math.h>`, no `<string.h>` / `<stdio.h>`. Maths: `vd_sin` (phase in TURNS 0..1 – and it is a
  cheap parabolic approximation, ~0.1 % distortion: build your own table at init if you need a pure sine), `vd_exp2`,
  `vd_log2`, `vd_pow`, `vd_tanh`, `vd_sqrt`, `vd_mtof`, `vd_coef`. `memset` / `memcpy` & co. are declared in `rp.h`.
- All memory `static`. Nothing at load time except constant data. Use the sample rate from init (44.1k–96k).
- Audio code: no logging, no storage, no drawing, no unbounded loops, no NaN / infinity (guard feedback paths against
  denormals with a tiny DC or a flush), keep output within ±1.
- Two flows: control flow writes `RP`, audio flow writes `ST`, requests go through `rp_send()`. See the top of `rp.h`.
- Audio is rendered in chunks of ≤ `RP_MAX_CHUNK` (32) frames; that is also the control rate.
- CPU matters (target: a Cortex-A53, 8 voices must fit comfortably; think ≤ ~150 instructions per voice per sample).
  No per-sample `vd_pow` / `vd_exp2` / `vd_tanh` chains where a per-chunk computation + interpolation will do.

## Working agreements (every agent)

1. **Own only your files** (list above). Never edit `rp.h`, `rp_ui.h`, `rp_core.c`, another agent's files, or `sdk/`.
   Contract problem? Write it to `notes/<your-module>-contract.md`, work around it in your files, carry on.
2. **Do not run `tools/build.sh`** (it links everything; other modules are still being written). Check your own
   files with:
   - `sh tests/native/wasmcheck.sh firmware/red-panel/<your>.c …` – compiles for the real target, fails on libc use.
   - `sh tests/native/run.sh tests/native/test_<module>.c firmware/red-panel/<your>.c [stubs…]` – native unit
     tests with ASan/UBSan and the SDK's own `vd_*` maths. Tests may use `<math.h>` / `<stdio.h>` (tests only).
     If you need another module to link, write a stub in `tests/native/stub_<module>_for_<you>.c`.
3. **Tests are part of done** (ISE playbook): unit tests for your module in `tests/native/test_<module>.c`, printing
   PASS / FAIL and returning non-zero on failure. Test behaviour that matters musically (see your brief).
4. **Definition of done:** your files compile warning-free with `wasmcheck.sh`; your tests pass; no file outside your
   ownership touched; `notes/<your-module>.md` written: what you built, decisions + why, known gaps, CPU notes.
5. Code style: C11, 2-space indent, `static` for everything file-local, a comment block at the top of each file saying
   what it models and how. Comments explain *why*, not *what*. Lines ≤ 140 columns. SPDX line `GPL-3.0-or-later`.
6. Do not create git commits; the integrator commits.
7. Be original: model circuits and behaviours, do not copy code or artwork from products. Buchla, Verbos, Make Noise,
   Teletronix / LA-2A, Elektron / Digitakt are named only as inspirations in comments and docs.

## Content pipeline (ADR 0026)

Content and default settings are data, never C code (`CLAUDE.md` rule 1). A firmware package cannot ship data files
(only `.wasm`, `.json`, `icon.png`, `editor/`), and a fresh install has an empty store, so the data travels inside the
`.wasm` as the firmware's own store files, and loads through the same loader as a saved project:

```
data/factory/*.txt                    sounds.txt, blank.txt, project.txt, patterns/<slot>.txt (text, by name)
   │ tools/factory/factory.py         checks every name against the firmware's tables (rpfac names), resolves defaults
   ▼
ops listing (plain numbers)
   │ build/factory/rpfac pack         a host program linked with firmware/red-panel/rp_store.c: ITS writer
   ▼
rp/head.bin rp/pNN.bin                kinds 1 and 2, the same bytes a saved project has
rp/sounds.bin rp/blank.bin            kinds 3 (sound library) and 4 (empty pattern), never written to a card
   │ factory.py                       bytes -> a const C table
   ▼
build/gen/rp_factory_data.c           generated, never edited, never committed (build/ is ignored)
   │ compiled into the .wasm (tools/build.sh links it beside the firmware's files)
   ▼
rp_core_init → rp_factory_load        library + empty pattern, every slot empty, then rp_store_load_files():
                                      the loader of rp_store_load(), over the embedded files → RP
rp_store_init                         a saved project, if there is one, loads over it (as before)

The way back:  a saved store (folder, or the phone player's localStorage as JSON)
   → rpfac dump (rp_store.c's loader) → factory.py export → text in the data/factory format
```

The tests never read `data/factory`, except the two tests of the content itself (`test_content`: round trip and the
pin; `test_factory`: how it sounds) and `tests/scripts/play.json`. Native tests start from `tests/fixtures/factory`,
scripts from `tests/fixtures/project`. `tools/factory/guard.sh` (run by `tools/test.sh`) fails when content comes back
into C. How to change content: [`docs/CONTENT.md`](docs/CONTENT.md).

## Signal flow (audio flow, per chunk ≤ 32 frames)

```
rp_cmd_pop → rp_keys_cmd / rp_seq_cmd / rp_voice_*        (main.c)
rp_seq_run + rp_keys_run → trigs, notes, locks → rp_voice_note_on / _off / _set_locks
rp_voice_render:  for each track
     params in force = sound.p[] overridden by locks
     rp_mod_tick → env, pulser, random, svs      (+ pressure, key, preset, rp_osc_mod_value)  = 8 sources
     matrix: for each ON route, dst += src * amt
     rp_osc_render (harmonic osc ← FM/AM mod osc → wavefolder → wood)  →  rp_lpg_render (vactrol)  →  level, pan, send
main.c:  spring(send) → + dry → levelling amplifier → master → soft clip → out
```
