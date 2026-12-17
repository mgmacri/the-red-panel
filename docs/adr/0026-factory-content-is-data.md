# ADR 0026 – Factory content is data, built into the firmware as store files

> **Summary.** The factory sounds, the empty pattern, the demo patterns, the song and the fresh project's settings are text files in `data/factory/`. The build turns them into the firmware's own store files with the firmware's own writer, and builds those bytes into the `.wasm` as a generated table. The firmware loads them with the same loader as a saved project. No C code builds content. The bytes travel inside the `.wasm` only because the platform cannot ship data files with a firmware.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-17 |
| Deciders | Owner (CLAUDE.md rule 1: "There's no excuse for hardcoded content"); Integrator |
| Relates to | CLAUDE.md rules 1 and 2; ADR 0002, ADR 0004, ADR 0012, ADR 0024, ADR 0025; SRS OI-40 (closed), F5.1.4, REQ-PLATFORM-024 to REQ-PLATFORM-026, NFR-MAINT-001 to NFR-MAINT-003; `rp_factory.c`, `rp_factory.h`, `rp_store.c`, `data/factory/`, `tools/factory/`, `docs/CONTENT.md` |

## Context

The owner's rule (CLAUDE.md rule 1, after the ISE Engineering Fundamentals Playbook): content and configuration live in data, never in code, and are loaded by the same code that loads a saved project.

Before this decision `rp_factory.c` built the whole factory project in C:

1. 29 factory sounds as a C table of parameter differences and routes.
2. The empty pattern (lengths, speed, swing, tempo 108, the kit) in `rp_pattern_init()` (`rp_edit.c`).
3. A01 "MOTM" and MOTM FULL (C01 to D03) by C functions (`trig()`, `lock()`) and hand-typed tables (`MF_VEL`, `MF_MODE`, `MF_DRUM`).
4. The song rows, song mode, BPM/PAT, tempo 108, the effects, the keyboard settings in `rp_factory_load()`; tempo 112 and three keyboard settings in `rp_core_init()`.

**The platform constraint.** We checked the VIBE FM SDK (`sdk/README.md` "Storage" and "Shipping"; `sdk/tools/build.sh`; `sdk/tools/emulator.py`):

1. A firmware package is `<id>.wasm`, `<id>.json`, an optional `icon.png` and an optional `editor/` page. Nothing else goes into the zip.
2. A firmware's files (`vibe_store_*`) start empty on a fresh install: in VIBE FM VST they live inside the DAW project, per plugin instance; in the browser in its storage; on the hardware on the microSD.
3. Only the developer emulator copies a `<id>.seed` folder, and only for the SDK's own bundled firmwares (`emulator.py`). The plugin and the hardware have no such step.

So a fresh instrument cannot read a data file that ships beside the firmware. The data must travel inside the `.wasm`. This is the "platform constraint that makes data [files at run time] impossible" of CLAUDE.md rule 1.

## Decision

We will keep the content as human-editable text, and let the build carry it into the `.wasm` as bytes in the firmware's own project format.

1. **Source of truth.** Text files in `data/factory/`: `sounds.txt` (the library, by name, each sound as differences from an `init` sound), `blank.txt` (the empty pattern), `project.txt` (settings and song rows), `patterns/<slot>.txt` (one per used pattern). Parameters by their `rp_params.c` ids, values normalised 0..1 or by step name, notes by name. Comments allowed. The format is in `docs/CONTENT.md`.
2. **One format authority.** `tools/factory/rpfac` is a host program linked with the firmware's own `rp_store.c`. It reads a plain listing of values (`rp_ops.h`) and writes the files with `rp_store.c`'s writer. Python (`tools/factory/factory.py`, standard library) only reads the text, checks every name against the firmware's own tables (`rpfac names`) and resolves defaults. Python never writes the binary format.
3. **Two new kinds, append-only.** `rp/sounds.bin` (kind 3, the sound library) and `rp/blank.bin` (kind 4, the empty pattern). Version stays 1. Kinds 1 and 2 are unchanged, byte for byte. Kinds 3 and 4 are never written to a card.
4. **Embedding.** The build writes `build/gen/rp_factory_data.c` (a `const` table of the files). It is generated, never edited, never committed (`build/` is ignored).
5. **Loading.** `rp_factory_load()` reads the library and the empty pattern, makes every pattern slot empty, then calls `rp_store_load_files()`, which runs the same loader as `rp_store_load()` over the files in memory. `rp_core_init()` sets no values of its own.
6. **The way back.** `factory.py export` turns a saved project (a store folder, or the phone player's storage) into the same text, so content made on the instrument can become factory content.
7. **The guard.** `tools/test.sh` fails when content comes back into C, when the generated file is tracked by git, when the data does not rebuild to the same bytes, or when a test other than the tests of the content reads the factory data.
8. **Tests use their own data.** Native tests that link `rp_factory.c` load `tests/fixtures/factory` (`tests/native/run.sh` builds it the same way); the scripts start from `tests/fixtures/project`, loaded as a saved project. Only `test_content` (round trip and a pin of the fresh project), `test_factory` (how the content sounds) and `tests/scripts/play.json` read the factory data.
9. **Physics and protocol stay in code.** Each parameter's `.def` in `rp_params.c` stays: it is the DAW's reset value and the value an appended parameter loads with (ADR 0012), a protocol value, not content. The values the owner has not yet ruled on are listed in SRS OI-42.

## Consequences

| Good | Bad or costly |
|---|---|
| A sound, pattern or the song is changed by editing text; no C | The `.wasm` grows by the raw store files: 226 633 bytes for 20 patterns and the library (1011 KB to 1229 KB; the limit is 4 MB) |
| One loader for factory and saved projects; one writer for the format | Anything that links `rp_factory.c` also links `rp_store.c` and the generated file (the build scripts do it) |
| A project made on the instrument can become factory content with one command | The build needs Python 3 and a host C compiler (already needed by the tests) |
| The fresh project, every sound, the MOTM loop and the whole song render bit-identical to before (git `8ccd626`) | The pattern format stores every step and lane, so a pattern file is 10.8 KB however empty |
| Every name is checked against the firmware's own tables at build time | Lock values are normalised in the text (TUNE +1 semitone = +0.0208), not natural units |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Ship data files next to the `.wasm` and read them at run time | The package cannot carry them and a fresh install has an empty store (Context) |
| A `.seed` folder | Only the developer emulator reads it, and only for the SDK's own firmwares |
| Python writes the binary files itself | A second implementation of the format that can drift from `rp_store.c`; ADR 0012 has one authority |
| Generate C code (tables, builder calls) from the data | Still a second loader path; the factory would not load like a saved project |
| JSON instead of a line format | No comments; a pattern of 64 steps is hard to read and to diff |
| A new compressed container for the embedded bytes | Smaller `.wasm`, but a second format to keep; 1.2 MB is far below the 4 MB limit (`vibe-check`) |
