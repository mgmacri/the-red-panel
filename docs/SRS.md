# THE RED PANEL – Software Requirements Specification (SRS)

> **Summary**
>
> - **What this is.** The requirements for THE RED PANEL, a West Coast synthesiser firmware for the VIBE FM SDK.
> - **How it is organised.** Milestones > Epics > Features > Stories > Tasks, classified by [`TAXONOMY.md`](TAXONOMY.md).
> - **Size.** 7 milestones, 26 epics, 89 features, 138 stories, 458 tasks. 204 requirements in section 7,
>   31 non-functional requirements, 15 constraints (recounted 19 Dec 2026 with `tools/docs/srs_count.py`, after the song
>   slots, NEW, the two big clears and the hold to confirm, F3.3.3, ADR 0028, and again after its addendum: the blank project as data, INIT, the PROJECT section).
> - **How to use it.** Find your work by ID in section 7. Check the brief in section 10. Open questions for the owner are
>   in section 11.
> - **Status.** Version 0.2, 16 Dec 2026, checked against the repository and the gate. 112 of 138 stories and 411 of 458 tasks are `done`, and 4 stories and 20 tasks are `deferred` (recounted 19 Dec 2026 by `tools/docs/srs_count.py` after the song slots and the hold to confirm, F3.3.3, which wait for the owner to try them, OI-45; before that 18 Dec 2026 by script after the owner chose the first drawing's side view with the see-through mouth, S2.4.2.5; before that after the mascot was redrawn a third time, seen from above with a see-through mouth, S2.4.2.4; before that after it was redrawn from above with a pale mouth, S2.4.2.3; before that after it was redrawn as authored data, ADR 0027, F2.4.2; before that by script 17 Dec 2026 after the factory content became data, ADR 0026, F5.1.4; before that after MOTM FULL became the demo, ADR 0025, F1.6.13; before that after the removal of LANTERN, ADR 0024; before that after the acid / MOTM work, F1.6.4, LANTERN, the dark-range pass, MOTM FULL and the 606-style kit, F1.6.5 to F1.6.8, and the noise source, the function generator, their controls and the rebuilt kit, F1.6.9 to F1.6.12); the rest
>   waits for the owner or is listed in section 11. Nobody has listened to the new content (OI-30), and the owner has not yet accepted MOTM FULL as what PLAY plays (OI-39). The factory content is data since 17 Dec 2026, loaded like a saved project (ADR 0026, F5.1.4; OI-40 closed). Gate: 36 of 36 checks on 19 Dec, after the song slots and again after the PROJECT section and INIT (`tools/test.sh`, with the new `test_slots`, `test_project` and the `project-tour` script; 33 of 33 on 18 Dec, with the content and art guards, the content export, and the mascot's tests `test_art` and `test_art_shipped`; see 7.2). The mascot was redrawn true to life as authored data on 18 Dec (ADR 0027, F2.4.2) and accepted (OI-43); the same day the owner asked for it to be seen from above with a pale mouth (S2.4.2.3), and then to push the view further with nothing behind the open mouth (S2.4.2.4); having seen it, the owner chose to go back to the first drawing's side view with the see-through mouth (S2.4.2.5), which the owner has not yet accepted (OI-44).

| | |
|---|---|
| Document ID | RP-SRS |
| Version | 0.2 (closed out against the build, 16 Dec 2026) |
| Owner | Matt Macri |
| Author | DOCS agent |
| Standard | Shaped after ISO/IEC/IEEE 29148, kept lean |
| Related | [`TAXONOMY.md`](TAXONOMY.md) · [`FUTURE-MODULES.md`](FUTURE-MODULES.md) · [`playbook/`](playbook/README.md) · [`adr/`](adr/README.md) · [`../ARCHITECTURE.md`](../ARCHITECTURE.md) |

**Contents:** [1 Purpose](#1-purpose) · [2 Scope](#2-scope) · [3 Stakeholders](#3-stakeholders) ·
[4 Product perspective](#4-product-perspective) · [5 Assumptions and dependencies](#5-assumptions-and-dependencies) ·
[6 How to read the requirements](#6-how-to-read-the-requirements) · [7 Requirements](#7-requirements) ·
[8 Non-functional requirements](#8-non-functional-requirements) · [9 Constraints](#9-constraints) ·
[10 Traceability matrix](#10-traceability-matrix) · [11 Open issues and validation](#11-open-issues-and-validation) ·
[12 Risk register](#12-risk-register) · [Appendix A](#appendix-a-requirement-catalogue)

## 1. Purpose

This document says what THE RED PANEL must do and how we will know that it does.

It serves three readers:

- **The owner.** To check that every line of the brief is covered (section 10) and to see what needs a decision (section 11).
- **The agents.** To know what "done" means for each piece of work (section 7).
- **The integrator.** To verify the release (sections 7 to 9).

The technical contract is in the code: `firmware/red-panel/rp.h` and `rp_ui.h`. If this document and the contract
disagree, **the contract wins** and this document is corrected.

## 2. Scope

THE RED PANEL is a firmware ("native Vibe") for the VIBE FM platform. It is named after Buchla's red-panel modules.
It is built in a two-day hackathon (16 to 18 December 2026) for the VIBE Box Challenge.

| In scope | Out of scope |
|---|---|
| Eight monophonic West Coast voices: harmonic oscillator, modulation oscillator, wavefolder, wood body, noise source, function generator, low pass gate | Polyphony within a track |
| Modulation sources and an 8 x 8 matrix router toggled from the pads | Sample playback, audio input processing |
| A Digitakt-style sequencer with song mode | MIDI output, clock output |
| A Music Easel style keyboard mode | A custom Editor page (SDK 16), a stage (SDK 23) |
| Exactly two effects: spring reverb, levelling amplifier | Any third effect (delay, chorus, tape echo ...) |
| Buchla-coloured screen, opossum mascot, icon | Changes to the SDK, the host or the emulator |
| Storage, DAW parameters, mixer, `vibe-check` compliance | Controller-specific code |
| SRS, taxonomy, playbook, ADRs, operator manual, video | Circuit-exact emulation or use of any product's code or artwork |
| A ranked list of future modules (M6, optional) | Building those modules, unless the owner says so |

## 3. Stakeholders

| ID | Stakeholder | Interest | How they are served |
|---|---|---|---|
| STK-1 | **Owner** (Matt Macri) | The brief is met; few interruptions; a submission by the deadline | Traceability (section 10); short approval list (section 11) |
| STK-2 | **Players**: keyboard players, sequencer programmers, sound designers | A playable, good-sounding instrument | Milestones M1 to M4 |
| STK-3 | **Neurodivergent players and players with limited dexterity** | A calm, predictable, readable instrument that needs no fast or held gestures | NFR-A11Y-001 to NFR-A11Y-013 |
| STK-4 | **VIBE Box players** (no pads, no keys) | Everything works with encoders, buttons and touch | NFR-A11Y-004, NFR-A11Y-005 |
| STK-5 | **DAW users** | Automation, mixer, sync | E5.1 |
| STK-6 | **The agent swarm** (roles in section 6.3) | Clear contracts, clear ownership, clear "done" | The contract; [`playbook/`](playbook/README.md) |
| STK-7 | **SDK maintainers and the hub** | A compliant firmware; useful feedback | `vibe-check`; [`playbook/engineering-feedback.md`](playbook/engineering-feedback.md) |
| STK-8 | **Makers of the instruments that inspired this one** | Their names and artwork are not misused | NFR-COMP-003, CON-010 |

## 4. Product perspective

### 4.1 The platform

A VIBE FM firmware is plain C compiled to one WebAssembly file. The same file runs as a plugin (VST3 / AU / CLAP), in
the browser emulator and natively on the VIBE FM hardware (a quad-core ARM Cortex-A53).

| Platform fact | Value |
|---|---|
| Entry points | Four callbacks: `vibe_on_init`, `vibe_on_event`, `vibe_on_audio`, `vibe_on_draw` |
| Flows | Two: **audio** (`vibe_on_audio`) and **control** (everything else). They may run at the same time |
| Display | 480 x 320 pixels, colour, touch on some hosts |
| Controls (VIBE FM) | 25 keys, 16 RGB pads, encoders 1 - 4, A, B, DATA, F1 - F6, K1 - K6, SHIFT, OCT -/+, ENTER, RETURN, HOME, REC, STOP, PLAY |
| Controls (VIBE Box) | **No keys, no pads, no ENTER.** Encoders, buttons and a touch screen. Notes arrive over MIDI |
| Sample rate | Given by the host: 44.1 kHz to 96 kHz |
| Block size | 1 to 256 frames, changes from call to call |
| Compliance tool | `vibe-check` must end with `PASSED` |

### 4.2 Hard constraints from the platform

These come from the SDK. Breaking one fails the build or `vibe-check`. They are listed as constraints in section 9.

- No heap, no libc, no `<math.h>`. All memory is static. Maths comes from the SDK (`vd_*`).
- Nothing runs at load time except constant data.
- The audio flow never logs, stores, draws or loops without bound. No NaN. Output within +/-1.
- Data shared by the two flows: 32 bits or less with one writer, or a single-writer / single-reader ring.
- The house layout, FOCUS, HOME help and "it plays at once" are house rules.

### 4.3 The product in one picture

```
keys / MIDI / pads / encoders ──► control flow ──► RP (project)  ──┐
                                        │ rp_send()                │ read
                                        ▼                          ▼
audio flow:  commands ► sequencer + keyboard ► 8 x voice ► mix ► spring ► levelling amplifier ► master ► out
             voice = mod sources ► matrix ► harmonic osc (FM / AM) ► wavefolder ► wood ► (+ noise) ► low pass gate ► level / pan / send
                    function generator ► pitch / gate / noise depths (not a matrix source)
                                        │
                                        ▼ ST (status) ──► display, pad lights
```

### 4.4 Inspirations

The instrument is in the tradition of Buchla, Verbos and Make Noise instruments, the Teletronix LA-2A and the Elektron
Digitakt. These names are used **only to say what inspired a behaviour**. No code, artwork or trademark of theirs is
used. See NFR-COMP-003.

## 5. Assumptions and dependencies

| ID | Assumption or dependency | If it is wrong |
|---|---|---|
| A-1 | The VIBE FM SDK in `sdk/` is not changed during the build, and is never edited by us | Re-run the quality gate; file the difference as engineering feedback |
| A-2 | Zig 0.13.0, clang (with ASan / UBSan) and Node are available in the build environment | The gate cannot run; the integrator reports it to the owner |
| A-3 | No VIBE hardware is available. Hardware behaviour is inferred from `vibe-check` and the SDK documents | CPU and touch behaviour on the device stay unverified (OI-10) |
| A-4 | The reference video for the low pass gate cannot be reached from the build environment | The match is judged by the owner's ears (OI-01) |
| A-5 | The owner is reachable for a small number of approvals but is not watching the build | Agents proceed on documented defaults (section 11) |
| A-6 | The challenge deadline is 27 Dec 2026 (owner, from the contest page https://thefirmwarehub.com/lab/#contest; the SDK README says 15 December and the brief said 18 December, both superseded) | OI-06 closed on the owner's word; the page itself could not be read from the build environment |
| A-7 | Only the owner can submit to the hub and publish a video | The swarm prepares everything else (F5.4.3, F5.4.4) |
| A-8 | Numbers marked † are targets set by this SRS, not taken from the contract | Module notes may refine them; the integrator updates the story |

## 6. How to read the requirements

### 6.1 The hierarchy

| Level | ID example | Meaning (full definitions in [`TAXONOMY.md`](TAXONOMY.md)) |
|---|---|---|
| Milestone | `M1` | A stage of the hackathon with exit criteria |
| Epic | `E1.4` | A large capability, usually one module |
| Feature | `F1.4.1` | One thing the product can do |
| Story | `S1.4.1.1` | One need of one user, with acceptance criteria |
| Task | `T1.4.1.1.a` | Half a day or less of work for one agent |

### 6.2 What each story shows

- A **facet row**: domain, requirement type, priority (MoSCoW), risk, verification method, status.
- The **story** in the form "As a ..., I want ..., so that ...".
- The **requirements** it delivers (`REQ-<DOMAIN>-nnn`) and the non-functional requirements it also verifies.
- **Acceptance criteria** in Gherkin (Given / When / Then). They are written to be tested by a machine where possible.
- A **task table**. Tasks inherit the story's priority and risk. Each has an owner role, a verification method and a status.

A dagger (†) marks a number that this SRS set as a target. All other numbers come from the contract or the owner's brief.

### 6.3 Owner roles

| Role | Owns (from `ARCHITECTURE.md`) |
|---|---|
| INTEGRATOR | `rp.h`, `rp_ui.h`, `rp_core.c`, tools, integration, commits, the quality gate |
| OSC | `rp_osc.c` |
| LPG | `rp_lpg.c` |
| FX | `rp_spring.c`, `rp_comp.c`, `rp_fx_params.c` |
| VOICE | `rp_voice.c`, `rp_mod.c`, `rp_keys.c`, `rp_params.c`, `rp_factory.c`, `rp_map.h` |
| SEQ | `rp_seq.c`, `rp_edit.c` |
| PLATFORM | `main.c`, `rp_store.c`, `rp_daw.c`, `tools/test.sh`, `.github/workflows/ci.yml`, `README.md` |
| UI-CORE | `rp_ui.c`, `rp_ui_pages.c` |
| UI-SEQ | `rp_ui_seq.c`, `rp_ui_matrix.c` |
| DOCS | `docs/SRS.md`, `docs/TAXONOMY.md`, `docs/FUTURE-MODULES.md`, `docs/playbook/`, `docs/adr/` |
| MANUAL | `docs/OPERATOR-MANUAL.md` (a later agent) |
| ART | `rp_mascot.c`, `rp_art.h`, `icon.png`, `data/art/`, `tools/art/`, `art/` |
| OWNER | Approvals, listening tests, hub submission, video |

## 7. Requirements

### 7.1 Map of milestones and epics

| Milestone | Epics |
|---|---|
| **M0 Foundations** | E0.1 Toolchain and build · E0.2 The contract · E0.3 Test harness and CI · E0.4 Engineering process |
| **M1 The Voice** | E1.1 Harmonic oscillator · E1.2 Modulation oscillator · E1.3 Timbre: wavefolder and wood · E1.4 Low pass gate · E1.5 Modulation sources · E1.6 Voice glue |
| **M2 The Player** | E2.1 Matrix router · E2.2 Easel keyboard mode · E2.3 UI core and look · E2.4 Mascot |
| **M3 The Sequencer** | E3.1 Sequencer engine · E3.2 Patterns and performance · E3.3 Song mode · E3.4 Sequencer UI |
| **M4 Effects and Mix** | E4.1 Spring reverb · E4.2 Levelling amplifier · E4.3 Mixer and master |
| **M5 Ship** | E5.1 Platform integration · E5.2 Compliance and performance · E5.3 Documentation · E5.4 Release |
| **M6 Stretch** | E6.1 Future modules |

### 7.2 Status roll-up

Counted by script from the tables in this document, first on 16 Dec 2026 and again on 17 Dec 2026 after features F1.6.4 to F1.6.12 and story S5.3.1.2 (the task and story status cells; the 16 Dec table had one M5 task counted as ready that the cell says is done, corrected now). Added on 17 Dec: four features, 12 stories, 36 tasks (F1.6.5 to F1.6.8 and S5.3.1.2), 14 requirements; then four features, 10 stories, 29 tasks and 15 requirements (F1.6.9 to F1.6.12, the noise source, the function generator, their controls and the rebuilt kit). Changed on 17 Dec, recounted: LANTERN removed at the owner's request (ADR 0024), so feature F1.6.5, its 3 stories and its 9 tasks are `deferred`; two tasks added (T1.6.7.3.e, T5.3.1.2.e). Changed again on 17 Dec, recounted by script: MOTM FULL became the demo (ADR 0025), so feature F1.6.13 adds one story and six tasks, and four tasks that wrote the removed demo patterns are `deferred` (T1.6.3.1.d, T1.6.3.2.c, T1.6.3.2.e, T1.6.4.4.b). Changed again on 17 Dec, recounted by script: the factory content became data (ADR 0026), so feature F5.1.4 adds two stories (`done`), 13 tasks (`done`) and four requirements (REQ-PLATFORM-024 to 027), section 8 adds NFR-MAINT-001 to 003, and T1.6.13.1.f is `done`. Changed on 18 Dec: T1.6.7.2.d (the velocity refit of MOTM FULL, at the owner's request) added, `done`. Changed again on 18 Dec, recounted: the mascot was redrawn as authored data at the owner's request (ADR 0027), so feature F2.4.2 adds two stories (S2.4.2.1 `in progress` until the owner accepts the drawing, OI-43; S2.4.2.2 `done`), 11 tasks (10 `done`, 1 `ready`) and three requirements (REQ-ART-004 to 006). Changed again on 18 Dec, recounted by script: the owner accepted the mascot (OI-43, T2.4.2.1.f `done`, S2.4.2.1 `done`) and asked for it to be seen from above with a pale mouth, so story S2.4.2.3 adds 7 tasks (6 `done`, 1 `ready`) and one requirement (REQ-ART-007); F2.4.2 stays `in progress` until the owner accepts it (OI-44). Changed again on 18 Dec, recounted by script: the owner looked at the second drawing and named changes ("Push it further and make it so there's no background where the mouth opens"), so T2.4.2.3.g and S2.4.2.3 are `done` and story S2.4.2.4 adds 8 tasks (7 `done`, 1 `ready`) and one requirement (REQ-ART-008); OI-44 now covers the third drawing. Changed again on 18 Dec, recounted by script: offered "Go back to the first drawing, optionally with the see-through mouth", the owner chose it, so T2.4.2.4.h and S2.4.2.4 are `done`, REQ-ART-007 (the view from above) is `deferred`, and story S2.4.2.5 adds 8 tasks (7 `done`, 1 `ready`) and one requirement (REQ-ART-009); OI-44 now covers this fourth drawing. Epic E1.6 stays `in progress`. Changed on 19 Dec 2026, recounted with `tools/docs/srs_count.py` (it reads the status cells of every story and task table and derives features, epics and milestones by the rule below): the owner asked for a blank song, a Digitakt-like save flow and two big clears with a warning and a hold to confirm (B22, ADR 0028), so feature F3.3.3 adds four stories (`in progress`, awaiting the owner, OI-45), 17 tasks (13 `done`, 4 `ready` for the owner) and ten requirements (REQ-SEQ-025 to 029, REQ-PLATFORM-028 and 029, REQ-UI-034 to 036); M3 and E3.3 are `in progress` again until the owner accepts them. Changed again on 19 Dec, recounted with the script: the owner tried it and answered (B23), so stories S3.3.3.5 (INIT) and S3.3.3.6 (the PROJECT section) add 9 tasks (7 `done`, 2 `ready` for the owner) and three requirements (REQ-SEQ-030, REQ-UI-037, REQ-UI-038); REQ-SEQ-025 and 027 changed. The script also found the 18 Dec table one task behind its cells (M2: 1 `ready`, 90 `done`; corrected). Epics, features and milestones have no status cell of their own: their status is derived from their stories (rule below).

**Tasks by milestone.**

| Milestone | proposed | ready | in progress | done | deferred | Total |
|---|---|---|---|---|---|---|
| M0 | 0 | 3 | 0 | 32 | 0 | 35 |
| M1 | 0 | 8 | 0 | 136 | 13 | 157 |
| M2 | 0 | 1 | 1 | 90 | 0 | 92 |
| M3 | 0 | 6 | 0 | 78 | 1 | 85 |
| M4 | 0 | 0 | 0 | 18 | 0 | 18 |
| M5 | 0 | 8 | 0 | 56 | 3 | 67 |
| M6 | 0 | 0 | 0 | 1 | 3 | 4 |
| **All** | 0 | 26 | 1 | 411 | 20 | 458 |

**All levels.**

| Level | proposed | ready | in progress | done | deferred | Total |
|---|---|---|---|---|---|---|
| Milestones | 0 | 0 | 5 | 2 | 0 | 7 |
| Epics | 0 | 0 | 10 | 16 | 0 | 26 |
| Features | 0 | 2 | 15 | 70 | 2 | 89 |
| Stories | 0 | 2 | 20 | 112 | 4 | 138 |
| Tasks | 0 | 26 | 1 | 411 | 20 | 458 |

**How the statuses are decided.**

- A **task** is `done` when the code or document exists **and** a named test, script, screenshot or note shows it. Each story's **Evidence** line names it.
- A **story** is `done` when all its tasks are `done` or `deferred` (with a reason), none is open, and its acceptance criteria pass. A story whose only open criterion is an owner listening test or approval stays `in progress` and says "awaiting owner".
- A **feature**, **epic** or **milestone** is `done` when all its stories are `done` or `deferred`; `in progress` when some are `done` or `in progress`; `ready` when none has started.
- `deferred` always says to when, or why. `proposed` means an idea nobody has accepted.
- Acceptance criteria that the build changed are marked **Changed 16 Dec 2026** in the story. Numbers marked † are still targets set by this SRS.
- What is not done (16 Dec 2026, updated 17 Dec): the owner's listening tests and approvals (OI-01 to OI-05, OI-30, now including the noise, the function generator and the rebuilt kit), the manual's readability pass, `LICENSE`, the tag, `fmhub.json`, the 60-second video, the first CI run, and the three small tests listed under the stories that are `in progress`.

### M0 · Foundations

| | |
|---|---|
| **Goal** | Everything the swarm needs before it can write modules in parallel: a toolchain, a contract and tests. |
| **Exit criteria** | The contract headers compile; one command builds; one command tests a module; the process documents exist. |
| **Status (16 Dec 2026)** | in progress. 11 of 13 stories done, 2 in progress, 0 ready, 0 deferred. 32 of 35 tasks done. |

#### E0.1 · Toolchain and build

##### F0.1.1 · One-command build

###### S0.1.1.1 · Build the firmware with one command

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | constraint | Must | L | inspection | done |

**Story.** As a integrator, I want to build, check and play the firmware with one command, so that I never lose time on build steps.

**Requirements.**

- **REQ-PLATFORM-001** (constraint, Must, inspection): The project shall build to one `.wasm` and one `.zip` with a single command.

**Acceptance criteria.**

```gherkin
Given a clone with `sdk/` linked and Zig 0.13.0 available
When I run `sh tools/build.sh`
Then `build/red-panel.wasm` and `build/red-panel.zip` exist and the exit code is 0
  And `sh tools/build.sh check` also runs `vibe-check` on the result
```

**Evidence (16 Dec 2026).** `tools/build.sh` builds `build/red-panel.wasm` (992 KB) and the zip; step 3 of `tools/test.sh` passed on 16 Dec.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.1.1.1.a | Write `tools/build.sh` (build, `check`, `emu`) | PLATFORM | INTEGRATOR | inspection | done |
| T0.1.1.1.b | Create `firmware/red-panel/firmware.json` (name, version, author, description, licence) | PLATFORM | INTEGRATOR | inspection | done |

##### F0.1.2 · Private per-module builds

###### S0.1.2.1 · Check my module without the others

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | constraint | Must | L | inspection | done |

**Story.** As a module agent, I want to compile only my files for the real target, so that I am not blocked by modules that are still being written.

**Requirements.**

- **REQ-QA-001** (constraint, Must, inspection): Each module shall be checkable for the wasm target on its own, without linking the whole firmware.

**Acceptance criteria.**

```gherkin
Given only my `.c` files and the contract headers
When I run `sh tests/native/wasmcheck.sh firmware/red-panel/<my>.c`
Then it prints `ok` per file with no warnings
  And it fails with a clear message if a libc or libm symbol is used
```

**Evidence (16 Dec 2026).** `tests/native/wasmcheck.sh` is step 2 of the gate: 21 files, no warnings. `tools/private-build.sh` exists (`notes/platform.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.1.2.1.a | Write `tests/native/wasmcheck.sh` (compile-only, forbidden-symbol scan) | QA | INTEGRATOR | inspection | done |
| T0.1.2.1.b | Write `tools/private-build.sh` (subset + stubs to `build/private/<id>.wasm`) | QA | INTEGRATOR | inspection | done |

#### E0.2 · The contract

##### F0.2.1 · Shared types and module APIs (`rp.h`)

###### S0.2.1.1 · One header that every module agrees on

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | constraint | Must | H | inspection | done |

**Story.** As a module agent, I want one header with every shared type and every module's API, so that ten agents can write code at the same time without talking.

**Requirements.**

- **REQ-PLATFORM-002** (constraint, Must, inspection): All shared types, state and module APIs shall be declared in `rp.h`, tagged with the flow allowed to call them.
- **REQ-PLATFORM-003** (constraint, Must, inspection): Track parameters shall be stored normalised 0..1 and described by one descriptor table (`RP_PARAM[]`); their order is append-only.

**Acceptance criteria.**

```gherkin
Given `rp.h`
When any module includes it
Then it finds the 57 track parameters (48 on 16 Dec; SERIES and then the eight noise and function generator parameters were appended on 17 Dec), the 8 x 8 matrix, the sequencer data, the keyboard config, the 9 effect parameters, `RP`, `ST`, the command set and every module API
  And every function is tagged [A], [C], [I] or [*] for the flow that may call it
```

**Evidence (16 Dec 2026).** `rp.h` compiles in all 21 files (gate step 2). The contract issues in `notes/*-contract.md` were folded into `rp.h` in the integration pass (`notes/integration.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.2.1.1.a | Write `rp.h`: parameters, matrix, sequencer, keys, fx, RP, ST, commands, module APIs | PLATFORM | INTEGRATOR | inspection | done |
| T0.2.1.1.b | Fold `notes/*-contract.md` issues back into `rp.h` at integration | PLATFORM | INTEGRATOR | inspection | done |

##### F0.2.2 · The UI contract (`rp_ui.h`)

###### S0.2.2.1 · One look and one layout for every page

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | constraint | Must | M | inspection | done |

**Story.** As a UI agent, I want a shared palette, layout grid, widget set and page interface, so that pages written by different agents look and behave alike.

**Requirements.**

- **REQ-UI-001** (constraint, Must, inspection): All pages shall use the shared palette, layout constants, widgets and page interface of `rp_ui.h`.

**Acceptance criteria.**

```gherkin
Given `rp_ui.h`
When a page is written
Then it uses only the `RPC_*` palette, the `RPL_*` layout constants and the `rpw_*` widgets
  And it plugs in through one `rp_page` record (draw, event, pads, help)
```

**Evidence (16 Dec 2026).** `rp_ui.h` is used by all three UI files; `ui-tour.json` takes 30 screenshots of every page in the house layout.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.2.2.1.a | Write `rp_ui.h`: palette, 480 x 320 house layout, page interface, UI state, widgets | UI | INTEGRATOR | inspection | done |

##### F0.2.3 · Project, status and the command ring (`rp_core.c`)

###### S0.2.3.1 · Safe hand-over between the two flows

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Must | H | unit test | in progress |

**Story.** As a module agent, I want the control flow and the audio flow to share data by fixed rules, so that the firmware never glitches or races on a multi-core device.

**Requirements.**

- **REQ-PLATFORM-004** (constraint, Must, inspection): Only the control flow shall write `RP`; only the audio flow shall write `ST`; every field shared across flows shall be at most 32 bits.
- **REQ-PLATFORM-005** (functional, Must, unit test): Control-to-audio requests shall travel through a single-writer / single-reader ring that refuses ordinary requests (and reports it) when nearly full; critical requests are never dropped (REQ-PLATFORM-020).

**Also verifies.** NFR-RT-002

**Acceptance criteria.**

```gherkin
Given the control flow pushes ordinary commands without the audio flow running
When it has pushed 224 of them
Then the next `rp_cmd_push` returns 0 and nothing is overwritten (32 slots stay free)
  And critical commands (note off, all off, stop, pedal up) are still accepted (S0.2.3.2)
  And when the audio flow pops, the commands arrive in order and unchanged
```

**Changed 16 Dec 2026.** The ring keeps 32 slots for critical commands, so 224 ordinary commands are accepted, not 256 (ADR 0017).

**Evidence (16 Dec 2026).** `test_main` `t_stalled_ring` and the 60 s fuzz in `vibe-check` exercise the ring. There is no stand-alone ring unit test yet (T0.2.3.1.b stays ready).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.2.3.1.a | Write `rp_core.c`: `RP`, `ST`, the ring with `VIBE_RELEASE` / `VIBE_ACQUIRE`, `rp_core_init` | PLATFORM | INTEGRATOR | inspection | done |
| T0.2.3.1.b | Unit test the ring: order, full, empty, wrap-around | PLATFORM | INTEGRATOR | unit test | ready |

###### S0.2.3.2 · Never lose a note-off

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Must | H | unit test | done |

**Story.** As a player, I want a held note to end when I let go, so that a busy moment never leaves a note stuck.

**Requirements.**

- **REQ-PLATFORM-020** (functional, Must, unit test): The command ring shall never drop a critical command (note off, all off, stop, pedal up); it shall coalesce bend and pressure (newest wins) and refuse only ordinary commands when it is nearly full.

**Also verifies.** REQ-PLATFORM-005

**Acceptance criteria.**

```gherkin
Given the audio flow does not run and the control flow keeps pushing
When the ring is nearly full
Then ordinary commands are refused after 224 are accepted (32 slots are kept free)
  And NOTE_OFF, ALL_OFF, STOP and pedal-up are still accepted or wait in a pending list of 16
  And a full pending list collapses to ALL_OFF and STOP
  And PRESSURE and BEND enter only while the ring is at most half full, and the newest replaces the older
```

**Evidence (16 Dec 2026).** `test_main` `t_stalled_ring` (stalled audio flow), `t_pedal`. Added after review finding A1 (`notes/review-audio.md`); ADR 0017.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.2.3.2.a | `rp_core.c`: `Q_RESERVE` 32, pending list `PN` 16, `rp_cmd_retry` at every push and from `vibe_on_draw` | PLATFORM | PLATFORM | inspection | done |
| T0.2.3.2.b | Test: the stalled ring keeps note-offs, refuses ordinary commands, collapses an overflow | PLATFORM | PLATFORM | unit test | done |

#### E0.3 · Test harness and CI

##### F0.3.1 · Native unit tests

###### S0.3.1.1 · Unit-test a module on the host with the device's maths

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | functional | Must | M | inspection | done |

**Story.** As a module agent, I want to run my module natively with sanitizers and the SDK's own `vd_*` maths, so that a pass on my machine means the same numbers as on the device.

**Requirements.**

- **REQ-QA-002** (constraint, Must, unit test): Every module shall have native unit tests that run with ASan / UBSan against the SDK's own `vd_*` maths and exit non-zero on failure.

**Acceptance criteria.**

```gherkin
Given `tests/native/test_<module>.c` and my module
When I run `sh tests/native/run.sh tests/native/test_<module>.c firmware/red-panel/<my>.c`
Then the test builds with ASan and UBSan, prints PASS or FAIL lines and exits 0 only if all pass
```

**Evidence (16 Dec 2026).** `tests/native/run.sh` builds 14 test programs under ASan / UBSan; all pass (`build/test-logs/`, gate run of 16 Dec).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.3.1.1.a | Write `tests/native/run.sh` (clang, ASan / UBSan, per-caller binary) | QA | INTEGRATOR | inspection | done |
| T0.3.1.1.b | Write `tests/native/mkshim.sh` (extract the SDK's `vd_*` maths to `vd_native.c`) | QA | INTEGRATOR | inspection | done |

##### F0.3.2 · Scripted end-to-end tests

###### S0.3.2.1 · Replay a performance and keep the evidence

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | functional | Should | M | scripted wasmtest | done |

**Story.** As a integrator, I want scripted performances that render audio to WAV and the screen to PNG, so that I can check the whole firmware without a DAW or a device.

**Requirements.**

- **REQ-QA-003** (functional, Should, scripted wasmtest): The linked firmware shall have scripted `wasmtest` performances covering each page and the main play paths.

**Also verifies.** NFR-PERF-002

**Acceptance criteria.**

```gherkin
Given a linked `build/red-panel.wasm` and a script in `tests/scripts/`
When I run `node sdk/tools/wasmtest.mjs build/red-panel.wasm tests/scripts/<name>.json build/out/<name>`
Then `audio.wav` and the named screenshots are written
  And the reported `draw_max_ms` is at most 5 ms
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** `draw_max_ms` 2.1 ms (mean 0.23 ms) on UI-CORE's private build (`notes/ui-core.md`).

**Evidence (16 Dec 2026).** Ten scripts in `tests/scripts/` run in the gate and pass their `expect` blocks. `nopads.json` and `box-locks.json` edit with encoders and buttons only.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.3.2.1.a | Scripts `boot.json`, `play.json`, `tour.json`, `torture.json` with `expect` blocks | QA | PLATFORM | scripted wasmtest | done |
| T0.3.2.1.b | Script `ui-tour.json`: 30 screenshots of every page, tab, HOME overview, locks, FOCUS | QA | UI-CORE | scripted wasmtest | done |
| T0.3.2.1.c | Script `uiseq-tour.json`: the SEQ and MATRIX pages | QA | UI-SEQ | scripted wasmtest | done |
| T0.3.2.1.d | Script `nopads.json`: reach and edit a step, a route and a mute with encoders and buttons only | QA | INTEGRATOR | scripted wasmtest | done |
| T0.3.2.1.e | Run every script against the integrator's linked build and review the screenshots | QA | INTEGRATOR | scripted wasmtest | done |

##### F0.3.3 · The quality gate

###### S0.3.3.1 · One gate before every commit to main

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | compliance | Must | M | vibe-check | in progress |

**Story.** As a integrator, I want one ordered list of checks that must be green, so that nothing broken is committed.

**Requirements.**

- **REQ-QA-004** (compliance, Must, vibe-check): A change shall be committed to main only after the quality gate is green: wasmcheck, native tests, build, `vibe-check`, smoke script.

**Acceptance criteria.**

```gherkin
Given a candidate change
When I run `sh tools/test.sh` (native unit tests, warning check, full build, `vibe-check`, every script)
Then the exit code is 0 and `vibe-check` ends with `PASSED`
  And every script shows no NaN, a peak of at most 1.0 and its own `expect` block met
  And otherwise the change is not committed
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** `tools/test.sh --skeleton` (PLATFORM's skeleton with stubs): `vibe-check` PASSED, four scripts ok. The full mode and the GitHub workflow have not been run yet (`notes/platform.md`).

**Evidence (16 Dec 2026).** `sh tools/test.sh` passed 26 of 26 checks. `ci.yml` has never run (OI-16). Commit messages carry no gate result (T0.3.3.1.e). `tests/a11y/flash-check.sh` is outside the gate (T0.3.3.1.f).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.3.3.1.a | Write `tools/test.sh`: native tests, warning check, build + `vibe-check`, every script; `--skeleton`, `--native` | QA | PLATFORM | inspection | done |
| T0.3.3.1.b | Write `.github/workflows/ci.yml` (SDK pinned to a commit, Zig 0.13.0, Node) | QA | PLATFORM | inspection | done |
| T0.3.3.1.c | Run `sh tools/test.sh` in full mode on the linked firmware | QA | INTEGRATOR | vibe-check | done |
| T0.3.3.1.d | Run the CI workflow once on a real runner (needs the repository on GitHub) | QA | OWNER | inspection | ready |
| T0.3.3.1.e | Record the gate result in the commit message of each integration commit | QA | INTEGRATOR | inspection | ready |
| T0.3.3.1.f | Add `tests/a11y/flash-check.sh` to `tools/test.sh` and to `ci.yml` (it is outside both today) | PLATFORM | PLATFORM | inspection | done |

##### F0.3.4 · Accessibility checks

###### S0.3.4.1 · Measure the flash rate

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | accessibility | Must | M | scripted wasmtest | done |

**Story.** As a player who is sensitive to flashing, I want the flash rate of the animated parts measured and not guessed, so that I can trust the screen.

**Requirements.**

- **REQ-QA-009** (accessibility, Must, scripted wasmtest): A script shall measure the flash rate of the PLAY mascot, the vactrol lamp and the header mascot: at most 2 bright-dark cycles in any one second in MOTION FULL, and at most 1 cycle in the whole run in MOTION CALM.

**Also verifies.** NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the demo A01 plays on the PLAY page for 8 s
When `tests/a11y/flash-check.sh` takes a screenshot every 50 ms
Then in MOTION FULL no region has more than 2 cycles in any one second
  And in MOTION CALM no region has more than 1 cycle in the whole run
  And a model check of the smoothing helper on hostile inputs (square waves to 25 Hz, noise, 1/64 retrigs at 31, 60 and 120 fps) stays within 2 cycles per second
```

**Evidence (16 Dec 2026).** `sh tests/a11y/flash-check.sh` PASSED on 16 Dec 2026. FULL: mouth 0.62 per second (worst second 2), whole possum 0, lamp 1.25 per second (worst second 2), header possum 0. CALM: all 0. Origin: review finding R02 (`notes/review-ui.md`). Not part of `tools/test.sh` or `ci.yml` yet (T0.3.3.1.f).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.3.4.1.a | Write `tests/a11y/flash_check.py` (model check, wasmtest script writer, region measurement) | QA | INTEGRATOR | unit test | done |
| T0.3.4.1.b | Write `tests/a11y/flash-check.sh` and run it | QA | INTEGRATOR | scripted wasmtest | done |

#### E0.4 · Engineering process

##### F0.4.1 · Requirements and taxonomy

###### S0.4.1.1 · A requirement set the owner can trace

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | compliance | Must | L | inspection | done |

**Story.** As a owner, I want an SRS built as milestones, epics, features, stories and tasks with a taxonomy, so that every line of my brief can be followed to a test.

**Requirements.**

- **REQ-DOCS-001** (compliance, Must, inspection): The project shall have an SRS organised as Milestone > Epic > Feature > Story > Task, classified by a written taxonomy.
- **REQ-DOCS-002** (compliance, Must, inspection): Every line of the owner's brief shall trace to requirement IDs and a verification method.

**Also verifies.** NFR-DOC-001

**Acceptance criteria.**

```gherkin
Given `docs/SRS.md` and `docs/TAXONOMY.md`
When I pick any line of the brief in the traceability matrix
Then I find at least one requirement ID, one story and one verification method for it
  And every ID follows the grammar in the taxonomy
```

**Evidence (16 Dec 2026).** This SRS and `docs/TAXONOMY.md`, rewritten from the repository on 16 Dec 2026. Roll-up in 7.2 is counted by script.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.4.1.1.a | Write `docs/TAXONOMY.md` (levels, ID grammar, facets, glossary) | DOCS | DOCS | inspection | done |
| T0.4.1.1.b | Write `docs/SRS.md` (this document) | DOCS | DOCS | inspection | done |
| T0.4.1.1.c | Update statuses in the SRS from `notes/*.md` at the end of the build | DOCS | INTEGRATOR | inspection | done |

##### F0.4.2 · Playbook and decision records

###### S0.4.2.1 · Engineering fundamentals that fit a two-day swarm

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | compliance | Must | L | inspection | done |

**Story.** As a owner, I want the ISE Engineering Fundamentals Playbook applied to this project, so that speed does not cost quality.

**Requirements.**

- **REQ-DOCS-003** (compliance, Must, inspection): The project shall apply the ISE Engineering Fundamentals Playbook and record which practices are adopted, adapted or skipped.
- **REQ-DOCS-004** (compliance, Should, inspection): Significant design decisions shall be recorded as ADRs in `docs/adr/`.

**Acceptance criteria.**

```gherkin
Given `docs/playbook/`
When I open `README.md`
Then each playbook practice is marked adopted, adapted or skipped, with a reason
  And there is a definition of done, a test strategy, a code-review checklist and an agent-swarm protocol
```

**Evidence (16 Dec 2026).** Playbook pages, ADR 0001 - 0021, and `docs/playbook/retrospective.md`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.4.2.1.a | Write the playbook pages in `docs/playbook/` | DOCS | DOCS | inspection | done |
| T0.4.2.1.b | Write ADR 0001 - 0012 in `docs/adr/` | DOCS | DOCS | inspection | done |
| T0.4.2.1.c | Run the retrospective and fill `retrospective-template.md` | DOCS | INTEGRATOR | inspection | done |

##### F0.4.3 · Swarm working agreement

###### S0.4.3.1 · Push forward without the owner

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | usability | Must | M | inspection | done |

**Story.** As a owner, I want the agents to keep working without me and to ask only when truly stuck, so that my two days are spent on decisions only I can make.

**Requirements.**

- **REQ-DOCS-005** (usability, Must, inspection): Agents shall work without the owner and raise only brief, actionable approval requests when blocked.
- **REQ-DOCS-006** (constraint, Must, inspection): Each agent shall edit only the files it owns and hand over through `notes/<module>.md`.

**Acceptance criteria.**

```gherkin
Given an agent is blocked by something only the owner can decide
When it asks
Then the request is brief, states one decision, gives options and a default, and says what happens if there is no answer
  And contract problems never block: they go to `notes/<module>-contract.md` and the agent works around them
```

**Evidence (16 Dec 2026).** Section 11 is the single list of owner approvals. Every role left a `notes/<module>.md` hand-over.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T0.4.3.1.a | Write the working agreements in `ARCHITECTURE.md` | DOCS | INTEGRATOR | inspection | done |
| T0.4.3.1.b | Write `docs/playbook/agent-swarm-protocol.md` (ownership, hand-offs, approval gates) | DOCS | DOCS | inspection | done |
| T0.4.3.1.c | Collect open approvals into one short list for the owner (SRS section 11) | DOCS | INTEGRATOR | inspection | done |

### M1 · The Voice

| | |
|---|---|
| **Goal** | One monophonic West Coast voice per track: harmonic oscillator, modulation oscillator, wavefolder, wood body, low pass gate, modulation sources. |
| **Exit criteria** | Each DSP module passes its native unit tests and `wasmcheck`; a struck note rings and decays like a plucked low pass gate. |
| **Status (16 Dec 2026)** | in progress. 38 of 48 stories done, 7 in progress, 0 ready, 3 deferred. 134 of 156 tasks done, 13 deferred (recounted 17 Dec 2026, ADR 0024 and ADR 0025). |

#### E1.1 · Harmonic oscillator

##### F1.1.1 · Eight harmonics

###### S1.1.1.1 · Mix eight harmonics with eight sliders

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want eight sliders that set the level of harmonics 1 to 8, so that I can build a tone additively, as on a harmonic oscillator.

**Requirements.**

- **REQ-OSC-001** (functional, Must, unit test): The oscillator shall produce harmonics 1 - 8 of the principal pitch, each with its own level (`RP_H1` .. `RP_H8`).
- **REQ-OSC-002** (functional, Must, unit test): The oscillator output shall stay at a nominal peak of +/-1 and contain no NaN or infinity for any parameter values.

**Acceptance criteria.**

```gherkin
Given a note at 220 Hz with FOLD, WOOD, FM and AM at 0 and SCAN MIX at 0
When only slider H3 is up
Then the spectrum has its peak at 660 Hz and every other harmonic is at least 40 dB lower †
  And with all sliders down the output is silent (below -90 dBFS †)
```

**Evidence (16 Dec 2026).** `test_osc`: each slider alone gives its harmonic, all down is silent, 10 s of random parameters has no NaN (`notes/osc.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.1.1.1.a | Build a pure sine table at init (`vd_sin` is a parabolic approximation) | DSP-OSC | OSC | unit test | done |
| T1.1.1.1.b | Render eight phase-locked partials with per-chunk level interpolation | DSP-OSC | OSC | unit test | done |
| T1.1.1.1.c | Test: each slider alone gives its harmonic; all down gives silence | DSP-OSC | OSC | unit test | done |
| T1.1.1.1.d | Test: random parameters for 10 s give no NaN and \|out\| within the nominal range | DSP-OSC | OSC | unit test | done |

###### S1.1.1.2 · Hear no aliasing at high notes

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Should | M | unit test | done |

**Story.** As a player, I want harmonics above the audio band to fade out, so that high notes stay clean at every sample rate.

**Requirements.**

- **REQ-OSC-003** (functional, Should, unit test): Harmonics at or above the Nyquist frequency shall be faded out, at any supported sample rate.

**Also verifies.** NFR-PERF-003

**Acceptance criteria.**

```gherkin
Given the sample rate is 44100 Hz and all eight sliders are up
When I play note 108 (4186 Hz)
Then no harmonic above half the sample rate is rendered
  And no alias component is above -60 dBFS † with FOLD at 0
```

**Evidence (16 Dec 2026).** `test_osc`: partials fade towards Nyquist at 44.1, 48 and 96 kHz; measured alias floor -54.9 dB / -42.5 dB at 44.1 kHz with FOLD 1 (`notes/osc.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.1.1.2.a | Fade each partial towards Nyquist (per-chunk gain) | DSP-OSC | OSC | unit test | done |
| T1.1.1.2.b | Test at 44.1 kHz, 48 kHz and 96 kHz | DSP-OSC | OSC | unit test | done |

##### F1.1.2 · Harmonic scan

###### S1.1.2.1 · Sweep a window across the harmonics

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want a scan window with centre, width and tilt, so that one gesture or one modulation source can move through the spectrum.

**Requirements.**

- **REQ-OSC-004** (functional, Must, unit test): The oscillator shall have a scan window over the harmonics with centre, width, tilt and a mix against the sliders (`RP_SCAN_*`).
- **REQ-OSC-005** (functional, Must, unit test): The oscillator shall report the harmonic levels in force for the display (`rp_osc_harm`).

**Acceptance criteria.**

```gherkin
Given SCAN MIX at 1 and SCAN WIDTH at 0
When SCAN CENTER moves from 0 to 1
Then the loudest harmonic moves from the 1st to the 8th without clicks
  And with SCAN WIDTH at 1 all eight harmonics sound
  And SCAN TILT below 0.5 favours low harmonics, above 0.5 high harmonics
  And `ST.harm[track][]` reports the eight levels in force
```

**Evidence (16 Dec 2026).** `test_osc`: centre sweep moves the peak, width 0 / 1, tilt direction; `rp_osc_harm()` agrees with the rendered spectrum.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.1.2.1.a | Compute the scan window and tilt per chunk; combine with the sliders by SCAN MIX | DSP-OSC | OSC | unit test | done |
| T1.1.2.1.b | Test: centre sweep moves the peak; width 0 / 1; tilt direction | DSP-OSC | OSC | unit test | done |
| T1.1.2.1.c | Expose `rp_osc_harm()` and test it against the rendered spectrum | DSP-OSC | OSC | unit test | done |

##### F1.1.3 · Pitch

###### S1.1.3.1 · Stay in tune

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | L | unit test | done |

**Story.** As a player, I want the oscillator to track notes exactly, so that I can play it with other instruments.

**Requirements.**

- **REQ-OSC-006** (functional, Must, unit test): The oscillator shall track notes at 1 V/oct equivalent with TUNE (+/-24 semitones) and FINE (+/-100 cents).

**Also verifies.** NFR-PERF-003

**Acceptance criteria.**

```gherkin
Given TUNE and FINE at their centre
When I play note 69
Then the fundamental is 440 Hz within 3 cents † including the slow drift, at 44.1 kHz, 48 kHz and 96 kHz
  And TUNE covers +/-24 semitones in semitone steps and FINE +/-100 cents
  And a new pitch is reached by a glide inside the chunk, with no step
```

**Changed 16 Dec 2026.** The pitch tolerance is 3 cents including the oscillator's analogue drift; the measured worst case is +0.61 cent (`notes/osc.md`).

**Evidence (16 Dec 2026).** `test_osc`: worst pitch error +0.61 cent including drift at three sample rates; purity -113.9 dB.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.1.3.1.a | Glide the phase increment to `rp_osc_in.freq` within the chunk | DSP-OSC | OSC | unit test | done |
| T1.1.3.1.b | Test: measured frequency at three sample rates | DSP-OSC | OSC | unit test | done |

#### E1.2 · Modulation oscillator

##### F1.2.1 · FM and AM

###### S1.2.1.1 · Modulate the principal oscillator

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want a second oscillator that can frequency- or amplitude-modulate the first, so that I get the bell and clang tones of a complex oscillator.

**Requirements.**

- **REQ-OSC-007** (functional, Must, unit test): A modulation oscillator shall frequency-modulate (`RP_FM`) and ring-modulate (`RP_AM`) the principal oscillator.
- **REQ-OSC-008** (functional, Must, unit test): The modulation oscillator shall have a LOW range (0.05 - 50 Hz) and a HIGH range (ratio 0.25 - 16 of the principal pitch) and a shape morph sine - triangle - saw - square.
- **REQ-OSC-009** (functional, Must, unit test): The modulation oscillator's value shall be available as matrix source MOD (`rp_osc_mod_value`).

**Acceptance criteria.**

```gherkin
Given MOD RANGE is HIGH and MOD RATE gives a ratio of 2
When FM rises from 0
Then sidebands appear at multiples of the modulator frequency and grow with FM
  And with FM and AM at 0 the spectrum is the same as without the modulation oscillator
  And AM gives balanced (ring) modulation: sum and difference tones
```

**Evidence (16 Dec 2026).** `test_osc`: modulation oscillator with shape morph, FM and AM (`notes/osc.md` documents the FM type).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.2.1.1.a | Render the modulation oscillator with the shape morph | DSP-OSC | OSC | unit test | done |
| T1.2.1.1.b | Apply FM (through-zero or exponential: document which in `notes/osc.md`) and AM | DSP-OSC | OSC | unit test | done |
| T1.2.1.1.c | Test: sideband positions; FM = AM = 0 is neutral; LOW and HIGH range limits | DSP-OSC | OSC | unit test | done |

#### E1.3 · Timbre: wavefolder and wood

##### F1.3.1 · Wavefolder

###### S1.3.1.1 · Fold the wave for more harmonics

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want a wavefolder with depth and symmetry, so that a simple tone becomes rich and animated when I turn or modulate TIMBRE.

**Requirements.**

- **REQ-OSC-010** (functional, Must, unit test): A wavefolder shall add harmonics with depth (`RP_FOLD`) and symmetry (`RP_SYM`); at depth 0 it shall be transparent.

**Acceptance criteria.**

```gherkin
Given a sine (only H1 up) at 110 Hz
When FOLD rises from 0 to 1
Then the brightness rises with FOLD, monotonic within a tolerance †: the spectral centroid is at most 15 % below that of a lower setting, and the energy above the 8th harmonic at most 2.5 dB below
  And at FOLD 0 the folder adds no harmonics (measured -133 dB)
  And SYM away from 0.5 adds even harmonics
  And the output stays within +/-1
```

**Changed 16 Dec 2026.** The folder is now a flat-shouldered trapezoid (period 5, shoulders 1.5, slopes 2, drive 0.9 - 12, 2x ADAA, Thiran allpass, half-band filter), not the 259 resistor-ratio zigzag. Brightness rises in steps, so "monotonic" became "monotonic within a tolerance": measured worst 6 % (sine) and 11 % (1/k) in the centroid and 1.6 dB in the energy; the old curve failed with 35 % and 4.2 dB. ADR 0016; `notes/osc.md`.

**Evidence (16 Dec 2026).** `test_osc` fold tests: bounded output, FOLD 0 adds nothing (-133 dB), SYM adds even harmonics, brightness rises in steps within a tolerance (ADR 0016). Cost 14.2 / 35.7 / 45.9 ns per sample per voice.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.3.1.1.a | Implement the folder stages with bounded output | DSP-OSC | OSC | unit test | done |
| T1.3.1.1.b | Limit aliasing of the folder (band-limit or oversample: decide and note the CPU cost) | DSP-OSC | OSC | unit test | done |
| T1.3.1.1.c | Test: brightness monotonic within a tolerance (changed 16 Dec, ADR 0016); transparency at 0; even harmonics with SYM | DSP-OSC | OSC | unit test | done |

##### F1.3.2 · Wood body

###### S1.3.2.1 · Make it sound like wood

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | M | listening test | in progress |

**Story.** As a player, I want a body resonance and soft saturation called WOOD, so that tones are rich and woody, like struck wood, not thin.

**Requirements.**

- **REQ-OSC-011** (functional, Must, unit test): A 'wood' stage (resonant body plus soft asymmetric saturation) shall add woody harmonics with amount (`RP_WOOD`) and size (`RP_WOOD_TONE`); at amount 0 it shall be transparent.
- **REQ-OSC-012** (functional, Must, listening test): The voice as a whole shall maximise rich, woody harmonics, as judged by the owner in a listening test.

**Acceptance criteria.**

```gherkin
Given a struck note
When WOOD rises from 0
Then resonant peaks appear in the spectrum and odd-and-even harmonic content rises
  And WOOD TONE moves the body from large and dark (0) to small and bright (1)
  And at WOOD 0 the stage is transparent within 0.1 dB †
  And the owner rates the factory kit as 'rich and woody' in the listening test (OI-02)
```

**Evidence (16 Dec 2026).** `test_osc` wood tests: resonance follows WOOD TONE, transparent at 0, stable. The wood character itself is awaiting the owner's listening test (OI-02).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.3.2.1.a | Implement the body resonator bank with per-chunk coefficients | DSP-OSC | OSC | unit test | done |
| T1.3.2.1.b | Implement the soft asymmetric saturation | DSP-OSC | OSC | unit test | done |
| T1.3.2.1.c | Test: resonance moves with WOOD TONE; transparency at 0; stability (no runaway) | DSP-OSC | OSC | unit test | done |
| T1.3.2.1.d | Listening test of the wood character on the factory kit | DSP-OSC | OWNER | listening test | ready |

#### E1.4 · Low pass gate

##### F1.4.1 · The vactrol

###### S1.4.1.1 · Pluck it and it rings

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Must | H | unit test | done |

**Story.** As a player, I want a struck note to open fast and close slowly, like a vactrol, so that every note has the organic 'bongo' decay of a low pass gate.

**Requirements.**

- **REQ-LPG-001** (functional, Must, unit test): The gate shall respond to a strike with a fast attack (90 % within 5 ms) and a slow, smooth vactrol decay.
- **REQ-LPG-002** (functional, Must, unit test): The decay time (T60) shall rise monotonically with `RP_LPG_DECAY`, from tight to a long ringing tail.
- **REQ-LPG-003** (functional, Must, unit test): The gate shall report its lamp level 0..1 for the display and pad lights (`rp_lpg_glow`).

**Acceptance criteria.**

```gherkin
Given LPG LEVEL at 0 and a steady input tone
When a strike of 1.0 arrives
Then the output reaches 90 % of its peak within 5 ms
  And it decays smoothly with no step
  And the T60 rises monotonically with LPG DECAY
  And `rp_lpg_glow()` follows the gate between 0 and 1
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Attack to 90 %: 1.0 - 1.25 ms for a strike, 2.25 - 2.75 ms for a control step. T60 (COMBO, 220 Hz, strike 1.0) at DECAY 0 / 0.25 / 0.5 / 0.75 / 1: 39 ms / 98 ms / 275 ms / 770 ms / 2.16 s. Same T60 within 0.4 ms at 44.1, 48 and 96 kHz. The decay is hyperbolic, not one exponential: fast first drop, long tail. 44 checks pass (`notes/lpg.md`).

**Evidence (16 Dec 2026).** `test_lpg` `test_attack`, `test_t60`, `test_bongo`, `test_memory`: attack 1.0 - 2.75 ms; T60 39 ms to 2.16 s (COMBO, 220 Hz); 13.5 ns per sample per voice.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.4.1.1.a | Model the vactrol: asymmetric attack / release, level-dependent decay | DSP-LPG | LPG | unit test | done |
| T1.4.1.1.b | Test: attack to 90 % within 5 ms at three sample rates | DSP-LPG | LPG | unit test | done |
| T1.4.1.1.c | Test: T60 against DECAY is monotonic; write the measured table to `notes/lpg.md` | DSP-LPG | LPG | unit test | done |
| T1.4.1.1.d | Test: `rp_lpg_glow` range and tracking | DSP-LPG | LPG | unit test | done |

###### S1.4.1.2 · Close completely

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Must | M | unit test | done |

**Story.** As a player, I want a closed gate to be silent, so that tails end in silence and tracks do not bleed.

**Requirements.**

- **REQ-LPG-004** (functional, Must, unit test): A closed gate shall attenuate by at least 70 dB.

**Also verifies.** NFR-RT-003

**Acceptance criteria.**

```gherkin
Given a full-scale input tone and no strike
When the control is 0 (LPG LEVEL 0, no modulation) for 2 s
Then the output is at or below -70 dB relative to the open gate
  And there is no click when a note ends
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Digital silence 4 s after a strike at DECAY 0.5; -185 dB 11.5 s after a held note at DECAY 1 (`notes/lpg.md`).

**Evidence (16 Dec 2026).** `test_lpg` `test_closed`: a closed gate is silent (`notes/lpg.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.4.1.2.a | Test: closed attenuation at or below -70 dB in all three modes | DSP-LPG | LPG | unit test | done |
| T1.4.1.2.b | Flush denormals in the filter state | DSP-LPG | LPG | unit test | done |

##### F1.4.2 · Modes and resonance

###### S1.4.2.1 · Choose lowpass, combo or gate

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want the three classic modes, so that I can choose between a filter, an amplifier, or both at once.

**Requirements.**

- **REQ-LPG-005** (functional, Must, unit test): The gate shall offer three modes: LOWPASS, COMBO and GATE (`RP_LPG_MODE`).
- **REQ-LPG-006** (functional, Should, unit test): The gate shall have resonance (`RP_LPG_RESO`) that stays stable and bounded at every setting.
- **REQ-LPG-007** (functional, Should, unit test): Velocity shall scale the strike by `RP_LPG_VEL`.

**Acceptance criteria.**

```gherkin
Given a bright input and a decaying control
When the mode is COMBO
Then the level and the brightness fall together (the tail gets darker as it gets quieter)
  And in GATE the spectrum changes least: the centroid falls by about 1.6 against 6.7 in COMBO and 8.8 in LOWPASS
  And in LOWPASS the cutoff follows the control and the passband level stays
  And RESO adds a resonant peak without self-oscillation run-away
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** From 20 ms to 600 ms after a strike at DECAY 1: LOWPASS centroid / 8.8, level -3.9 dB; COMBO centroid / 6.7, level -18.8 dB; GATE centroid / 1.6, level -24.6 dB. So GATE is not spectrally flat: it gets 'a little duller when quiet' by design, and the 1 dB † target in this story should be relaxed by the integrator. Resonance never self-oscillates; with full-scale noise at RESO 1 the output peaks at 1.85, so the module can exceed +/-1 and relies on the master soft clip (`notes/lpg.md`).

**Changed 16 Dec 2026.** GATE is not flat. The vactrol still darkens a little in GATE mode; the measured fall is 1.6 against 6.7 and 8.8 (`notes/lpg.md`).

**Evidence (16 Dec 2026).** `test_lpg` `test_modes`, `test_reso`: centroid falls by 6.7 (COMBO) and 8.8 (LOWPASS); GATE is not flat (centroid falls by 1.6); stable at RESO 1 for every DECAY and mode.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.4.2.1.a | Implement the three modes on one control signal | DSP-LPG | LPG | unit test | done |
| T1.4.2.1.b | Implement resonance with a bounded feedback path | DSP-LPG | LPG | unit test | done |
| T1.4.2.1.c | Test: spectral centroid falls in COMBO and LOWPASS, constant in GATE | DSP-LPG | LPG | unit test | done |
| T1.4.2.1.d | Test: stability at RESO 1 with every DECAY and mode | DSP-LPG | LPG | unit test | done |

##### F1.4.3 · Reference match

###### S1.4.3.1 · Sound like the reference recording

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Must | H | listening test | in progress |

**Story.** As a owner, I want the gate to behave like the low pass gate in my reference recording, so that the instrument has the slow-vactrol character I am after.

**Requirements.**

- **REQ-LPG-008** (functional, Must, listening test): The gate's behaviour shall match the owner's reference recording as closely as possible, with a slow vactrol; acceptance is by the owner's listening test.

**Acceptance criteria.**

```gherkin
Given the reference recording (OI-01; not reachable from the build environment)
When the owner compares struck notes at three DECAY settings by ear
Then the owner accepts the attack, the decay shape and the darkening of the tail
Or the owner names what differs and LPG tunes its constants
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Not compared by ear with the reference: no audio output in the build environment. The constants to turn after listening are `T_REL0`, `T_REL_OCT`, `REL_C`, `COMBO_A`, `COMBO_F1` (`notes/lpg.md`).

**Evidence (16 Dec 2026).** All vactrol constants sit in one block of `rp_lpg.c`. The A/B WAV is not rendered yet (T1.4.3.1.b). The reference video could not be reached from the build environment (OI-01). Awaiting owner.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.4.3.1.a | Keep every vactrol constant in one named block at the top of `rp_lpg.c` for fast tuning | DSP-LPG | LPG | inspection | done |
| T1.4.3.1.b | Render an A/B WAV: struck notes at DECAY 0.2 / 0.5 / 0.9 in each mode | DSP-LPG | INTEGRATOR | scripted wasmtest | ready |
| T1.4.3.1.c | Listening test against the reference video; record the verdict in SRS section 11 | DSP-LPG | OWNER | listening test | ready |

#### E1.5 · Modulation sources

##### F1.5.1 · Envelope

###### S1.5.1.1 · Shape with attack, sustain and decay

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want an envelope with attack, sustain time and decay, in three modes, so that I can shape notes the Easel way.

**Requirements.**

- **REQ-MOD-001** (functional, Must, unit test): Each track shall have an attack / sustain / decay envelope with TRANSIENT, SUSTAINED and SELF-CYCLING modes.
- **REQ-MOD-002** (functional, Must, unit test): The envelope shall be triggered by KEY (notes and sequencer trigs), by the PULSER, or by BOTH (`RP_ENV_TRIG`).

**Acceptance criteria.**

```gherkin
Given ENV MODE is TRANSIENT
When a note triggers
Then the envelope rises in ATK (1 ms - 2 s), holds for SUS (0 - 4 s) and falls in DEC (5 ms - 10 s), whatever the gate does
  And in SUSTAINED it holds while the gate is high
  And in SELF-CYCLING it restarts by itself at the end of the decay, for as long as the gate is high (key held, HOLD on, or a step of endless length)
  And measured times are within 10 % † of the displayed values
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built and tested at 44.1 and 96 kHz. **Deviation from the Easel, on purpose:** self-cycling and pulser-fired envelopes run only while the track's gate is high, so that STOP and ALL OFF can silence a track (`notes/voice.md`; OI-15).

**Evidence (16 Dec 2026).** `test_mod`: `env_transient`, `env_sustained`, `env_cycling`, `env_retrigger_no_jump` (cycling only while a key is held: OI-15).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.5.1.1.a | Implement the three-stage envelope at control rate | MOD | VOICE | unit test | done |
| T1.5.1.1.b | Implement the three modes and the trigger select | MOD | VOICE | unit test | done |
| T1.5.1.1.c | Test: stage times at the range ends; each mode; each trigger source | MOD | VOICE | unit test | done |

##### F1.5.2 · Pulser

###### S1.5.2.1 · Pulse free or in time

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Must | L | unit test | done |

**Story.** As a player, I want a pulser that runs free or in sync with the tempo, so that I can get repeating strikes without the sequencer.

**Requirements.**

- **REQ-MOD-003** (functional, Must, unit test): Each track shall have a pulser with OFF, FREE (0.1 - 40 Hz) and SYNC (1/1 - 1/32 including triplets) modes.

**Acceptance criteria.**

```gherkin
Given PULSE MODE is SYNC and the tempo is 120 BPM
When PULSE RATE selects 1/8
Then the pulser fires every 250 ms within one control chunk
  And in FREE mode the rate covers 0.1 - 40 Hz
  And in OFF mode it never fires
  And each pulse gives a falling ramp 0..1 as matrix source PULSER
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** SYNC has 10 divisions: 1/1, 1/2, 1/2T, 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32. It is tempo-locked in rate but not phase-locked to the sequencer's position (`notes/voice.md`).

**Evidence (16 Dec 2026).** `test_mod`: `count_pulses`, `pulser` (free and tempo-synchronised).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.5.2.1.a | Implement the pulser with free and tempo-synced rates | MOD | VOICE | unit test | done |
| T1.5.2.1.b | Test: period at 120 BPM for each division; OFF is silent | MOD | VOICE | unit test | done |

##### F1.5.3 · Random

###### S1.5.3.1 · Add uncertainty

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Must | L | unit test | done |

**Story.** As a sound designer, I want a random voltage that can be stepped or smooth, so that patches breathe and never repeat exactly.

**Requirements.**

- **REQ-MOD-004** (functional, Must, unit test): Each track shall have a random source with rate (0.05 - 50 Hz) and a stepped-to-smooth control; a note also draws a new value.

**Acceptance criteria.**

```gherkin
Given RND SMOOTH at 0
When the random source runs at RND RATE
Then its value changes in steps at that rate, within -1..+1
  And a note or trig also draws a new value
  And with RND SMOOTH at 1 the value moves continuously with no steps
  And over 10 s the mean is within 0.1 † of 0
```

**Evidence (16 Dec 2026).** `test_mod`: `random_src` (mean within 0.1 of 0 over 10 s).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.5.3.1.a | Implement stepped and smoothed random with `vd_rand` | MOD | VOICE | unit test | done |
| T1.5.3.1.b | Test: range, rate, new value per note, smoothness | MOD | VOICE | unit test | done |

##### F1.5.4 · Sequential voltage source

###### S1.5.4.1 · Step through five voltages

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Must | L | unit test | done |

**Story.** As a player, I want a five-stage sequential voltage source, so that I get the Easel's small voltage sequences on every track.

**Requirements.**

- **REQ-MOD-005** (functional, Must, unit test): Each track shall have a sequential voltage source with 3, 4 or 5 stages, clocked by KEY or by the PULSER.

**Acceptance criteria.**

```gherkin
Given SVS STAGES is 4 and SVS CLOCK is KEY
When I play five notes
Then the source outputs stage 1, 2, 3, 4, 1 in turn
  And with SVS CLOCK set to PULSER each pulse advances it
  And each stage's level is its `RP_SVS_n` value 0..1
```

**Evidence (16 Dec 2026).** `test_mod`: `svs` (sequential voltage source).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.5.4.1.a | Implement the stage counter and the clock select | MOD | VOICE | unit test | done |
| T1.5.4.1.b | Test: stage order for 3 / 4 / 5 stages and both clocks | MOD | VOICE | unit test | done |

#### E1.6 · Voice glue

##### F1.6.1 · The voice

###### S1.6.1.1 · Hear a full voice on every track

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | H | unit test | done |

**Story.** As a player, I want eight tracks that each play one complete voice, so that I can layer up to eight West Coast parts.

**Requirements.**

- **REQ-OSC-013** (functional, Must, unit test): The instrument shall have eight tracks; each track is one monophonic voice: oscillator, wavefolder, wood, low pass gate, level, pan, send.
- **REQ-PLATFORM-006** (functional, Must, unit test): The voice shall fill the status fields the display needs (`ST.glow`, `ST.harm`, `ST.src`, `ST.gate`, `ST.note`).

**Also verifies.** NFR-PERF-001, NFR-RT-003

**Acceptance criteria.**

```gherkin
Given the factory kit
When I play a note on each of the 8 tracks
Then each track sounds through oscillator, folder, wood, gate, level, pan and send
  And a new note on a track replaces the old one without a click (monophonic)
  And `ST.glow`, `ST.harm`, `ST.src`, `ST.gate` and `ST.note` are filled for every track
```

**Evidence (16 Dec 2026).** `test_voice` `plays_at_once`, `factory`, `torture`; `test_factory`: every sound renders at note 60 with no NaN, DC or clipping.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.1.1.a | Write `rp_voice.c`: map normalised parameters to natural units per chunk | DSP-OSC | VOICE | unit test | done |
| T1.6.1.1.b | Chain `rp_mod_tick`, the matrix, `rp_osc_render`, `rp_lpg_render`, level, pan, send | DSP-OSC | VOICE | unit test | done |
| T1.6.1.1.c | Note on / off / slide / pressure / bend / all-off without clicks | DSP-OSC | VOICE | unit test | done |
| T1.6.1.1.d | Test with stubs: 8 tracks render, status filled, no NaN | DSP-OSC | VOICE | unit test | done |

###### S1.6.1.2 · Lock a parameter to one step

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | M | unit test | done |

**Story.** As a sequencer programmer, I want the voice to accept per-step parameter overrides, so that one step can sound different from the rest of the track.

**Requirements.**

- **REQ-SEQ-001** (functional, Must, unit test): The voice shall apply per-step parameter locks that override the sound's values until the next trig.

**Acceptance criteria.**

```gherkin
Given a locks array with FOLD set to 0.9 and every other entry below 0
When `rp_voice_note_on` is called with it
Then the voice uses FOLD 0.9 and the sound's own values for everything else
  And the locks hold until the next note-on or `rp_voice_set_locks`
  And a trigless lock changes the parameters without a new strike
```

**Evidence (16 Dec 2026).** `test_voice` `locks`: a step lock changes one parameter for one step; `strike`, `glide_time`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.1.2.a | Implement 'parameters in force = sound overridden by locks' | DSP-OSC | VOICE | unit test | done |
| T1.6.1.2.b | Test: lock applies, holds and clears; a trigless lock does not strike | DSP-OSC | VOICE | unit test | done |

##### F1.6.2 · Parameter table

###### S1.6.2.1 · See real units

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | usability | Must | L | unit test | done |

**Story.** As a player, I want every parameter described once, with a name, a short name and a natural unit, so that the screen, the DAW and the manual all say the same thing.

**Requirements.**

- **REQ-PLATFORM-007** (usability, Must, unit test): Every parameter shall have a permanent id, a name, an abbreviation of at most 7 characters, a default and a natural-unit formatter.

**Also verifies.** NFR-A11Y-006

**Acceptance criteria.**

```gherkin
Given any parameter index 0..47
When the display formats its value
Then `rp_param_format` writes at most 11 characters with a unit (for example `440 Hz`, `+7 st`, `COMBO`)
  And every `id` is unique, lower case and never changes
  And every `abbr` is at most 7 characters
```

**Evidence (16 Dec 2026).** `test_voice` `params` and `fmt_is`: names, units and ranges of the 48 parameters of 16 Dec (57 since SERIES and the noise and function generator parameters) (`rp_params.c`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.2.1.a | Write `RP_PARAM[]`, the group names and the source / destination names in `rp_params.c` | PLATFORM | VOICE | unit test | done |
| T1.6.2.1.b | Write `rp_param_format` for all 48 parameters (57 since SERIES, the noise and the function generator) | PLATFORM | VOICE | unit test | done |
| T1.6.2.1.c | Test: unique ids, abbr length, format length, stepped choices round-trip | PLATFORM | VOICE | unit test | done |

##### F1.6.3 · Factory kit and demo

###### S1.6.3.1 · It plays at once

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | usability | Must | M | scripted wasmtest | done |

**Story.** As a new player, I want sound from the first key press and a demo pattern on PLAY, so that I hear what the instrument is within seconds.

**Requirements.**

- **REQ-PLATFORM-008** (usability, Must, scripted wasmtest): The firmware shall play at once after start: a factory kit of 8 distinct sounds and a demo pattern in A01.
- **REQ-OSC-014** (functional, Should, demo): The firmware shall ship a pool of factory sounds that show the harmonic oscillator, the folder, the wood body and the gate.

**Acceptance criteria.**

```gherkin
Given a fresh start with no saved project
When I press a key
Then I hear a note at once
  And when I press PLAY, pattern A01 plays a demo that uses several tracks
  And the default kit has 8 distinct sounds
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** 19 factory sounds; the kit is sounds 0 - 7; demo pattern A01 'POSSUM STRUT' at 108 BPM. Each kit sound makes sound from a key with no set-up (tested with the real oscillator and gate). **Designed by reasoning and level measurement, not by ear** (`notes/voice.md`; OI-02).

**Changed 17 Dec 2026 (ADR 0025).** The demo pattern A01 'POSSUM STRUT' was removed at the owner's request on 2026-12-17; MOTM FULL is the demo and plays on PLAY. A01 is now the one-bar MOTM loop, with a named, audible sound on every track. The criterion "when I press PLAY, pattern A01 plays a demo" now reads "when I press PLAY, the song MOTM FULL plays from row 1" (S1.6.13.1).

**Evidence (16 Dec 2026).** `test_voice` `factory`, `plays_at_once`; `test_factory` (3571 checks); `boot.json` and `play.json`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.3.1.a | Design 8 kit sounds (for example: log drum, bongo, wood block, bass, bell, lead, drone, noise-like) | DSP-OSC | VOICE | demo | done |
| T1.6.3.1.b | Write the factory sound pool and `rp_factory_kit` | DSP-OSC | VOICE | unit test | done |
| T1.6.3.1.c | Write the A01 demo pattern, keys, fx and tempo defaults in `rp_factory_load` | DSP-OSC | VOICE | scripted wasmtest | done |
| T1.6.3.1.d | Re-voice the factory kit and write the demo A01 `POSSUM STRUT` (see S1.6.3.2). Removed at the owner's request on 2026-12-17; MOTM FULL is the demo and plays on PLAY (ADR 0025). The pattern is kept as test data in `tests/fixtures/`. | VOICE | VOICE | unit test | deferred |

###### S1.6.3.2 · Factory sounds worth hearing

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| VOICE | functional | Should | M | listening test | done |

**Story.** As the owner, I want the factory kit and the demo to sound good and not only to be valid, so that the first minute with the instrument is musical.

**Requirements.**

- **REQ-OSC-015** (functional, Should, listening test): The factory kit and the demo pattern A01 shall be voiced against measured targets (level, DC, decay, spread) and then judged by the owner's ears.

**Also verifies.** NFR-PERF-001

**Acceptance criteria.**

```gherkin
Given the factory project
When A01 `POSSUM STRUT` (32 steps, 108 bpm, swing 54 %) plays through sequencer, spring, leveller and master
Then the RMS is -22 to -16 dBFS (measured -18.5) and the peak before the soft clip is below -1 dBFS
  And the mean gain reduction is 0.3 to 5 dB and the per-track RMS spread is at most 10 dB
  And every sound at note 60 peaks between -18 and -4 dBFS with DC below -40 dB re. peak
  And the owner answers the 13-point listening checklist in `notes/sound-qa.md`
```

**Evidence (16 Dec 2026).** `test_factory` (3571 checks, all pass on 16 Dec) holds the measured targets. The demo has 85 trigs, 37 locks, 27 conditional trigs and 28 micro-timed trigs; measured on A01: RMS -18.5 dBFS, peak -1.4 dBFS before the soft clip, mean gain reduction 2.5 dB. Nobody has listened yet (OI-02). The leveller default is now PEAK RD 0.44 with MASTER 0.88 (`notes/sound-qa.md`, `rp_fx_params.c`); `test_voice.c` was relaxed to match. A02 `BACKBONE` and the factory song (22.2 s, 3 rows) are in. Listening files are in `build/listen/` (`demo-a01.wav`, `song.wav`, `sounds-tour.wav`). Nobody has listened yet (OI-02). `notes/sound-qa.md` has the 13-point listening checklist.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.3.2.a | Write `tools/render/` (offline renderer and analyser used for the sound QA) | VOICE | INTEGRATOR | inspection | done |
| T1.6.3.2.b | Re-voice the 19 factory sounds and the kit against the measured targets | VOICE | VOICE | unit test | done |
| T1.6.3.2.c | Write the demo A01 `POSSUM STRUT`: 85 trigs, 37 locks, 27 conditional trigs. Removed at the owner's request on 2026-12-17; MOTM FULL is the demo and plays on PLAY (ADR 0025). The pattern is kept as test data in `tests/fixtures/`. | VOICE | VOICE | unit test | deferred |
| T1.6.3.2.d | Extend `test_factory.c` to the level, DC, spread and demo checks | VOICE | VOICE | unit test | done |
| T1.6.3.2.e | A02 `BACKBONE` (the breakdown) and the factory song (A01 x2, A02 x1 with two mutes, A01 x2, END). Removed at the owner's request on 2026-12-17; MOTM FULL is the demo and plays on PLAY (ADR 0025). The pattern is kept as test data in `tests/fixtures/`. | VOICE | VOICE | unit test | deferred |
| T1.6.3.2.f | The owner's listening checklist (13 points) in `notes/sound-qa.md` | OWNER | OWNER | listening test | done |

##### F1.6.4 · Reference-matched acid / MOTM patch

The owner supplied the reference as audio ("Resonant Lowpass Gate Demo w/ slow Vactrol – MOTM 006"), which closes the access problem behind OI-01. The work measured the recording, extended the oscillator, retuned the gate, added four sounds and two patterns, gave the new parameter a control, and rendered A/B listening files. Added 17 Dec 2026. Sources: `notes/reference-analysis.md`, `notes/acid.md`, `notes/acid-tuning.md`.

###### S1.6.4.1 · Measure the supplied reference

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Should | M | inspection | done |

**Story.** As the owner, I want my reference recording measured, so that the gate and the patch are tuned to numbers and not to guesses.

**Requirements.**

- **REQ-LPG-009** (functional, Should, inspection): The supplied reference recording shall be analysed for tempo, pitch and gate patterns, source waveform, filter, vactrol dynamics, level and effects, and the results shall be kept as a table of 19 targets with tolerances that a script can score a render against.

**Acceptance criteria.**

```gherkin
Given the reference (48 kHz, 267 s; the synth is in 63.4 - 247.6 s, the rest is narration)
When it is analysed
Then notes/reference-analysis.md gives a table of 19 targets, each with a tolerance and a way to measure it
  And the step is 156.45 ms (95.9 bpm in 16ths) and the pitch pattern is F#1 C3 F#1 F#2 C2 F#2 F#2 (tie) D#1
  And the gate pattern is 16 steps: ON 0,2,4-5,7-9,11,13-14
  And the filter is a 2-pole resonant low pass, Q about 4.8, boost +13.5 dB, roll-off -13 dB/oct (output -19 dB/oct)
  And the level follows the cutoff only when the cutoff nears the fundamental (H1 +0.4 dB per octave of cutoff above 3 f0)
```

**Evidence (17 Dec 2026).** `notes/reference-analysis.md` (structure table, sequence, source waveform, filter, vactrol dynamics, level, effects, the TARGETS table). The scorer (`score.py`) and the excerpts (`ref-open`, `ref-tail`, `ref-dark`) are in the analysis session's scratchpad, not in the repository.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.4.1.a | Segment the recording; find the step grid, the pitch pattern and the 16-step gate pattern | DSP-LPG | LPG | inspection | done |
| T1.6.4.1.b | Fit a 2-pole resonant low pass to the harmonic amplitudes (fc, Q, gain) in 1/6-octave bands | DSP-LPG | LPG | inspection | done |
| T1.6.4.1.c | Measure the vactrol: cutoff attack and decay, and the amplitude behaviour in the closed section | DSP-LPG | LPG | inspection | done |
| T1.6.4.1.d | Write the 19-row TARGETS table and a scorer; cut three reference excerpts (open, tail, dark) | DSP-LPG | LPG | inspection | done |

###### S1.6.4.2 · Extend the oscillator with additive SERIES partials

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Must | H | unit test | done |

**Story.** As a player, I want the harmonic series to continue past the eighth harmonic, so that a saw setting gives a full sawtooth for the low pass gate to sweep, and the oscillator stays additive.

**Requirements.**

- **REQ-OSC-016** (functional, Must, unit test): A per-track parameter `RP_SERIES` (appended to `enum rp_param`, default 0) shall add true sine partials 9 to 512 that continue the 1/k series from H7 (odd) and H8 (even), band-limited below Nyquist and following TILT; at 0 the output shall be bit-identical to the output without it.

**Also verifies.** NFR-PERF-001, NFR-RT-003. Decision: ADR 0022.

**Acceptance criteria.**

```gherkin
Given SERIES at 100 % and the eight sliders on a 1/k series
When partials 9 to 200 are measured at F#1
Then they follow 1/k within 0.03 dB
  And the energy off the harmonic lines is at most -80.6 dB from 233 Hz to 7 kHz
  And the level above 0.47 of the sample rate is -132 dB
  And a 6-octave glide has no step bigger than the static waveform's
  And with SERIES at 0 the output is bit-identical to the output before the change
  And with all sliders up the peak is 1.05 at most
```

**Evidence (17 Dec 2026).** `test_osc` `test_series` (off is clean, 1/k fidelity, TILT, aliasing, above Nyquist, peak bound, glide). Six nested shared tables, built at init, no heap. Native timing: about 10 ns per sample per voice (`notes/acid-tuning.md` 5 and 7). The conventional-saw alternatives are weighed in ADR 0022.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.4.2.a | Design the extension: 1/k on from H7 and H8, six nested tables N = 16 x 2^j, Catmull-Rom read, band-limit 0.40 / 0.47 fs | DSP-OSC | OSC | inspection | done |
| T1.6.4.2.b | Implement it in `rp_osc.c`; append `RP_SERIES` to `rp.h`, `rp_params.c` and `float series` to `rp_osc_in`; `oi.series` in `rp_voice.c` | DSP-OSC | OSC | unit test | done |
| T1.6.4.2.c | Add `test_series` to `test_osc.c` | DSP-OSC | OSC | unit test | done |
| T1.6.4.2.d | Write ADR 0022 | DOCS | DOCS | inspection | done |

###### S1.6.4.3 · Retune the gate to the measured reference

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Must | H | unit test | done |

**Story.** As the owner, I want the gate in LOWPASS to move the brightness and leave the loudness, as the reference does, so that the sweep sounds like the recording.

**Requirements.**

- **REQ-LPG-010** (functional, Must, unit test): In LOWPASS the level shall stay flat as the cutoff moves, up to RESO about 0.72, with an extra pole that steepens the roll-off; the fix for very high resonance shall stay.
- **REQ-LPG-011** (functional, Should, unit test): The cutoff attack shall creep to its final value as the reference does, and the release shall be fast and then slower.
- **REQ-LPG-012** (functional, Should, unit test): In the dark setting the gate shall close between steps by 20 dB or more and the ON steps shall swell as in the reference. **Met 17 Dec 2026 by the dark-range pass (F1.6.6): 23.2 dB.**

**Acceptance criteria.** Measured by the scorer against the three excerpts (`notes/acid-tuning.md` 5). "Ours" is the render; "ref" is the reference.

```gherkin
Given MOTM ACID in A04, rendered dry and mono, loudness-matched, scored against ref-open
When the targets in notes/reference-analysis.md are measured
Then the resonance Q is 4.76 (ref 4.76; target +-0.35 oct) and the boost is 13.5 dB (ref 13.5; target +-2.5)
  And the roll-off above fc is -16.7 dB/oct (ref -16.6; target +-3)
  And H1 moves 0.02 dB per octave of cutoff (ref 0.14; target at most 1) with a spread of 0.5 dB (target at most 3)
  And the harmonic profile k2 - 24 differs by 1.2 dB rms (target at most 2; 10.6 before SERIES)
  And the long-term spectrum differs by 1.6 dB rms from 40 Hz to 12 kHz (target at most 4; 3.8 before)
  And the attack, measured with a 2 kHz gate, differs by 0.08 oct rms (target 0.2 at each point)
  And the cutoff decay is -28.2 oct/s (ref -24.4; within the 0.5 oct tolerance, +0.21 oct)
Given the tail excerpt
Then Q is 4.76 (ref 5.66; -0.25 oct, inside 0.35), H1 moves 0.00 dB/oct, the harmonic profile differs by 1.3 dB rms and the long-term spectrum by 3.0 dB rms
Given the dark excerpt (ramp 14 to 8 over 8 s)
Then the roll-off is -15.2 dB/oct (ref -14.8) and the long-term spectrum differs by 6.9 dB rms (target at most 4; 29.9 before)
  And the gate closes 15 dB between ON and OFF steps (ref 21.6; target 20 or more)
```

**Closed 17 Dec 2026 (F1.6.6, S1.6.6.1).** The paragraph below is what was open that morning; the dark-range pass closed it (rests 23.2 dB deep, swell 10.9 dB; see S1.6.6.1). **Changed 17 Dec 2026:** the dark long-term spectrum criterion was re-stated, because the reference's stationary hiss cannot be matched by a clean render: it is now measured with the reference's floor added (1.9 dB, target at most 4). Earlier text: the dark section did not yet meet its targets: the gate closes 15 - 20 dB on rests where the reference closes 20 - 35 dB; the ON steps swell by 3 - 4 dB where the reference swells by 9 dB over 150 - 180 ms; the long-term spectrum is 6.9 dB rms off against a target of 4. A faster low-light release would deepen the gating (21 dB with DECAY 0.5) but moves the mid-range release to -29 oct/s against -24. Another agent is working on it (T1.6.4.3.g). The tail Q (4.76 against 5.66) is one quantisation step of the scorer's fit; RESO 0.75 would fit 5.66 but brings back the level law, so 0.70 stays.

**Evidence (17 Dec 2026).** `test_lpg` `test_motm` (peak +15 dB, no self-oscillation, skirt -18.7 dB/oct, fundamental flat within 0.15 dB over cv 0.12 .. 0.62, release from 2 kHz), the attack test (70 % within 5 ms, 90 % within 12 ms), `test_factory` (the RESO 0.70 pure-filter check). Regression (`motm.py cmpgolden`, 182 renders): of the 19 original sounds 128 of 152 renders are bit-identical and the rest move at most 0.49 dB and 2.9 % in centroid; A01 and A02 are bit-identical; sounds 20 - 22 were not retuned and their checks pass. `sh tools/test.sh` ALL PASSED (27 checks), `sh tools/build.sh check` PASSED.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.4.3.a | LOWPASS level law starts at RESO 0.72 (`LP_RES_R0`) | DSP-LPG | LPG | unit test | done |
| T1.6.4.3.b | A skirt pole at 2.5 x fc in LOWPASS, clamped to +-2 | DSP-LPG | LPG | unit test | done |
| T1.6.4.3.c | The acid cutoff law between RESO 0.6 and 0.7 (linear term 1500 to 1000) | DSP-LPG | LPG | unit test | done |
| T1.6.4.3.d | The turn-on creep (kappa 0.15, rising to 0.30 at DECAY 0.50 and up) | DSP-LPG | LPG | unit test | done |
| T1.6.4.3.e | One-knob depth: below +50 the ENV -> LPG amount also scales the strike (`rp_voice.c`) | VOICE | VOICE | unit test | done |
| T1.6.4.3.f | `test_motm`, the attack test and the pure-filter check; `cmpgolden` regression | DSP-LPG | LPG | unit test | done |
| T1.6.4.3.g | Deepen the dark-section gating to 20 dB or more and the ON-step swell to about 9 dB without moving the mid-range release (done as F1.6.6) | DSP-LPG | LPG | unit test | done |

###### S1.6.4.4 · Ship the acid sounds and the MOTM pattern

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| VOICE | functional | Should | M | unit test | done |

**Story.** As a player, I want four acid sounds and two bass patterns ready to play, so that I hear the reference's patch in under a minute.

**Requirements.**

- **REQ-OSC-017** (functional, Should, unit test): The factory pool shall be appended (never reordered) with sounds 20 ACID 292, 21 ACID COMBO, 22 ACID SLOW and 23 MOTM ACID, and patterns A03 "ACID" (126 bpm stored) and A04 "MOTM" (95.9 bpm stored).

**Acceptance criteria.**

```gherkin
Given the factory project
When I browse the sounds with B
Then there are 23, and sounds 1 - 19 are unchanged
Given MOTM ACID
Then SERIES is on, the sliders are 1.0 0.509 0.3925 0.2823 0.25 0.2074 0.1993 0.1824, FINE is -25 ct, MODE is LOWPASS, RESO is 0.70, and ENV -> LPG is +32
Given A04 "MOTM"
Then the gate trigs on T1 give the pattern 1010110111010110 and the steps carry the pitches F#1 C3 F#1 F#2 C2 F#2 F#2 D#1 by TUNE locks (trigless on the steps without a strike)
  And T2 and T3 play only on the FILL condition
Given A03 "ACID"
Then ACID 292 plays accents of +5 to +8 dB, tied slides, a FILL roll and the answer on ACID SLOW
```

**Changed 17 Dec 2026 (ADR 0025).** A03 "ACID" was removed at the owner's request on 2026-12-17; MOTM FULL is the demo and plays on PLAY. A03 is kept as a test fixture. A04 "MOTM" moved unchanged to A01. The four sounds stay at 20 - 23.

**Evidence (17 Dec 2026).** `test_factory` (the MOTM settings, A04's gate, pitch loop and FILL-only drums, A04 playing; A03's data and mix: RMS -19.0 dBFS, peak -4.7 dBFS before the clipper, mean gain reduction 1.4 dB). Manual section 10.4 and the QUICKSTART recipe. Not heard (OI-01, OI-02).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.4.4.a | Append sounds 20 - 23 to the pool | VOICE | VOICE | unit test | done |
| T1.6.4.4.b | Write A03 "ACID" (126 bpm stored; T1 to T4). Removed at the owner's request on 2026-12-17; MOTM FULL is the demo and plays on PLAY (ADR 0025). The pattern is kept as test data in `tests/fixtures/`. | VOICE | VOICE | unit test | deferred |
| T1.6.4.4.c | Write A04 "MOTM" (95.9 bpm stored; trigless TUNE locks; T2 and T3 on FILL). Moved unchanged to A01 on 17 Dec 2026 (ADR 0025) | VOICE | VOICE | unit test | done |
| T1.6.4.4.d | Extend `test_factory.c` for sounds 20 - 23, A03 and A04 | VOICE | VOICE | unit test | done |
| T1.6.4.4.e | Manual section 10.4 "Acid and the MOTM patch", the sound and pattern lists, the QUICKSTART recipe | DOCS | MANUAL | inspection | done |

###### S1.6.4.5 · Control SERIES from the panel

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Should | L | scripted wasmtest | done |

**Story.** As a player on the VIBE Box (no pads, no keys), I want a SERIES control next to the harmonic controls, so that I can turn the full sawtooth on and off without leaving the SOUND page.

**Requirements.**

- **REQ-UI-030** (accessibility, Should, scripted wasmtest): SOUND · SCAN shall offer SERIES on F2 (encoder 1, beside TILT on encoder 2), reachable by encoder and touch only; the panel shall state the state in words ("SERIES OFF: 8 HARMONICS" / "SERIES ON: HARMONICS 9 UP") and the value in % through `rp_param_format`; the SOUND page's HOME shall list it.

**Also verifies.** REQ-UI-014, REQ-UI-021, NFR-A11Y-001.

**Acceptance criteria.**

```gherkin
Given the SOUND page, SCAN tab, on a VIBE Box (no pads, no keys)
When I press F2 and turn encoder 1
Then SERIES shows 0 to 100 % and the panel reads SERIES ON: HARMONICS 9 UP above 0 and SERIES OFF: 8 HARMONICS at 0
  And the state is also given by the word, never by colour alone
  And HOME on the SOUND page lists SERIES and the F1 / F2 captions SCAN / SERIES
```

**Evidence (17 Dec 2026).** Two edits in `rp_ui_pages.c`: the SCAN tab's F-key sets and the status line, and the SOUND help rows. The picture is `docs/img/manual/sound-series.png` (made by `docs/manual-shots/gen_shots.py`). `sh tools/test.sh` ALL PASSED (27 checks), `sh tools/build.sh check` PASSED (vibe-check Editor checks pass), `tests/a11y/flash-check.sh` PASSED. SERIES was not a DAW automation parameter when this story was done (`daw` flag 0); it became one on 17 Dec 2026 with the noise and function generator parameters (S1.6.10.3; OI-35 closed).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.4.5.a | SCAN tab: F1 SCAN / F2 SERIES; set 2 = SERIES, TILT | UI | UI-CORE | scripted wasmtest | done |
| T1.6.4.5.b | State in words on the SCAN panel; shorten the panel title so nothing overlaps | UI | UI-CORE | inspection | done |
| T1.6.4.5.c | SOUND help rows (`SERIES`, F1 / F2) | UI | UI-CORE | inspection | done |
| T1.6.4.5.d | Add `sound-series` to the manual screenshots (`gen_shots.py`, `copy.sh`) and regenerate all | DOCS | MANUAL | inspection | done |

###### S1.6.4.6 · Listen to the match

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | usability | Should | M | listening test | in progress |

**Story.** As the owner, I want A/B files of the reference against ours, so that I can judge the match by ear.

**Requirements.**

- **REQ-QA-010** (usability, Should, listening test): The build shall render A/B listening files (reference excerpt, 0.5 s of silence, ours; dry, mono, loudness-matched) for the open, tail and dark excerpts, a 40 s sweep of A04 and A04 as played; the owner shall judge them.

**Acceptance criteria.**

```gherkin
Given build/listen/
When the owner plays motm-ab-open.wav, motm-ab-tail.wav and motm-ab-dark.wav
Then the owner accepts the match, or names what differs (brighter, darker, slower, faster)
  And motm-sweep.wav (A04 with ENV -> LPG moved 8 - 70 - 8 over 40 s) and motm-a04.wav (default effects, stereo, 24 s) are there to hear the instrument
```

**Evidence (17 Dec 2026).** The files exist (`notes/acid-tuning.md` 8; 48 kHz, 16 bit). Awaiting owner. The dark-range pass (F1.6.6) has landed: check that `motm-ab-dark.wav` was rendered after it (`motm.py listen`). Open issue OI-30.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.4.6.a | Render the three A/B files, the sweep and the A04 file | QA | INTEGRATOR | demo | done |
| T1.6.4.6.b | Listen and answer: brighter, darker, slower, faster, wetter, drier (SRS OI-01) | QA | OWNER | listening test | ready |

##### F1.6.5 · LANTERN, the factory demo song

**Removed 17 Dec 2026 (status `deferred`).** LANTERN was removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song (ADR 0024, T1.6.7.3.e). Its sounds, patterns B01 - B07 and song rows are gone from the firmware; git history has them. The stories, tasks and requirements below are kept as the record.

A long factory song for the instrument, written to follow the general feel of a style reference supplied by the owner: slow, no beat, one low root that changes every few seconds, tones that swell and open over minutes. It is original: no sample, no transcription. Added 17 Dec 2026. Source: `notes/demo-song.md`. Sounds are numbered from 1 here, as in the manual; the notes count from 0.

###### S1.6.5.1 · Play a long demo song from the factory project

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Should | M | unit test | deferred |

**Removed 17 Dec 2026.** Status `deferred`: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song.

**Story.** As a player, I want a long demo song in the factory project, so that I hear what the instrument does over minutes and not over two bars.

**Requirements.**

- **REQ-OSC-018** (removed 17 Dec 2026; functional, Should, unit test): The factory pool shall be appended (never reordered) with sounds 24 ROOT, 25 PEDAL, 26 BLOOM, 27 GLASS, 28 HOLLOW, 29 AIR and 30 FULL SAW, and patterns B01 to B07 (EMBER, KINDLE, GLOW, BLAZE, BLAZE II, SMOULDER, ASH); song rows 1 to 7 shall play B01 to B07 once each with no mutes and an END on row 7; LOOP and song mode shall be off; sounds 1 to 23 and patterns A01 to A04 shall be bit-identical to before.

**Acceptance criteria.**

```gherkin
Given a fresh project
When I open SEQ - SONG
Then rows 1 to 7 list B01 to B07, each x1, with END on row 7
  And song mode and LOOP are off, so PLAY still loops A01
Given the old content
When it is hashed (FNV, taken before the change) and rendered with the old and the new renderer
Then the data of sounds 1 - 23 and A01 - A04 is identical, and the renders of A01 - A04, of sounds 1, 8, 14 and 23, and of plain PLAY are identical
Given every B pattern
Then the steps, conditions and lanes are valid, locks sit only on trig and lock steps, a lock trig carries every lane in use
  And ROOT and FULL SAW play only the roots A F C G D, and every other track plays only A C D E G
  And every note of B07 ends at least a beat before the song does
```

**Evidence (17 Dec 2026).** `tests/native/test_factory.c` section 5a (`test_factory` PASS, 16331 checks when the song landed). `notes/demo-song.md` 2 and 4.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.5.1.a | Append sounds 24 - 30 to the pool; each patches ENV -> LPG at 50 or more | DSP-OSC | VOICE | unit test | deferred |
| T1.6.5.1.b | Write the eight tracks and seven patterns (`lantern()`, `rp_factory.c`) | DSP-OSC | VOICE | unit test | deferred |
| T1.6.5.1.c | Write the song rows 1 - 7 and the END on row 7 (`song()`) | DSP-OSC | VOICE | unit test | deferred |
| T1.6.5.1.d | Hash the old content and check bit-identity (`test_factory` 5a) | DSP-OSC | VOICE | unit test | deferred |

###### S1.6.5.2 · LANTERN keeps its length, level and silence

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | performance | Should | M | scripted wasmtest | deferred |

**Removed 17 Dec 2026.** Status `deferred`: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song.

**Story.** As a player, I want the song to run to its end, stay inside the output range and leave no stuck notes, so that I can play it for others without watching it.

**Requirements.**

- **REQ-OSC-019** (removed 17 Dec 2026; performance, Should, scripted wasmtest): LANTERN, played from row 1, shall stop exactly at its END after 2.5 to 4 minutes (test tolerance 0.5 s), peak below -1 dBFS before the soft clip, with its loudest rows at -18 to -16 dBFS RMS, no gap longer than 250 ms under -40 dBFS before the last row, and silence below -70 dBFS 3 s after the END.

**Acceptance criteria.** Rendered with the native renderer (the real modules) and with the real wasm; the two agree to 0.1 - 0.2 dB per section.

```gherkin
Given a fresh project, F1 SONG lit, row 1, PLAY
When the song plays to its end
Then it lasts 228.9 s (3:48.9) and stops at its END
  And the true peak before the soft clip is -4.0 dBFS (wasm output peak -4.2)
  And the RMS per row is -21.7, -20.0, -19.2, -17.4, -17.2, -19.4 and -24.6 dBFS (rows 4 and 5, the peak, within -18 to -16)
  And the whole song is -19.2 dBFS RMS
  And the leveller's mean gain reduction is 1.6 dB (rows 4 and 5: 3.0 and 3.3 dB, maximum 4.5 dB)
  And there is no clipping, no NaN, DC below 2e-9, and no gap in the song; the longest stretch under -50 dBFS is 1.2 s, in the ending
  And 3 s after the END the output is below -70 dBFS
  And the CPU of the real wasm is a mean 3.1 - 3.2 % and a 99.9th percentile 7.0 - 7.7 % of a 128-frame block
```

**Evidence (17 Dec 2026).** `test_factory` section 5b (all seven rows, stops at its END, no 250 ms window under -40 dBFS, peak below -1 dBFS, whole RMS -23 to -16, BLAZE rows -19 to -15.5, the arc, silence after the END); `tools/render/song-play.json` (the real firmware plays the song; SONG PLAYS, NOW ROW 4); `tools/render/songstyle.py` (style metrics against the reference). `sh tools/test.sh` ALL PASSED (27 checks), `sh tools/build.sh check` PASSED, `tests/a11y/flash-check.sh` PASSED. The song is level-matched by measurement; it differs from the reference on purpose in level shape (an arch, not a plateau), in stereo (narrow, not mono) and in the ending (no noise coda).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.5.2.a | Render the song with the native renderer and the real wasm; compare per row | QA | VOICE | scripted wasmtest | deferred |
| T1.6.5.2.b | `test_factory` 5b: length, gaps, peak, RMS, arc, silence after the END | QA | VOICE | unit test | deferred |
| T1.6.5.2.c | Style metrics against the supplied reference (`songstyle.py`), kept in `notes/demo-song.md` 4 | QA | VOICE | inspection | deferred |

###### S1.6.5.3 · Listen to LANTERN

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | usability | Should | M | listening test | deferred |

**Removed 17 Dec 2026.** Status `deferred`: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song.

**Story.** As the owner, I want to hear LANTERN and answer a short checklist, so that the song is judged by ears and not only by numbers.

**Requirements.**

- **REQ-QA-011** (removed 17 Dec 2026; usability, Should, listening test): The build shall provide listening files of LANTERN as the instrument plays it and as the voices alone, and a 12-point checklist for the owner; the owner shall judge them.

**Acceptance criteria.**

```gherkin
Given build/listen/
When the owner plays demo-song.wav (wasm, as the instrument plays it; PLAY at 0.5 s, 232 s long) and demo-song-dry.wav (native, voices only)
Then the owner answers the 12 points of notes/demo-song.md 5 (does the opening emerge, is the PEDAL beat a shimmer, is GLASS a lead, is AIR a breath or a crackle, does FULL SAW glue or buzz, is the bass boomy, is the ending clean ...)
  And each "no" has a named constant to change
```

**Evidence (17 Dec 2026).** The files exist (`demo-song.wav`, `demo-song.m4a`, `demo-song-dry.wav`, `demo-song-dry.m4a`). Awaiting owner (OI-30). Nobody has listened.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.5.3.a | Render the listening files and write the 12-point checklist | QA | VOICE | demo | deferred |
| T1.6.5.3.b | Listen and answer the 12 points (SRS OI-30) | QA | OWNER | listening test | deferred |

##### F1.6.6 · Dark-range gate pass

The follow-up that closes the open item of F1.6.4: the dark, gated range of the low pass gate. It was done by measurement against the owner's reference recording of a resonant low pass gate. Added 17 Dec 2026. Source: `notes/acid-tuning.md` section 9.

###### S1.6.6.1 · Close the dark range without losing the rest

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Should | H | unit test | done |

**Story.** As the owner, I want the dark, gated part of the reference to sound as deep and as slow to open as the recording, so that a low sweep setting gives the same gating.

**Requirements.**

- **REQ-LPG-012** (see S1.6.4.3): met by this story.
- **REQ-LPG-013** (functional, Must, unit test): The reference-matched cell of the gate shall act only in LOWPASS between RESO 0.6 and 0.9 (weight 1 up to 0.72, faded out by 0.9); below RESO 0.6, and in COMBO and GATE, the output shall be bit-identical to before the pass.

**Also verifies.** NFR-RT-003.

**Acceptance criteria.** Measured on the dark excerpt with the harness's 11 ms RMS on the 16-step grid. "Ref" is the reference.

```gherkin
Given MOTM ACID (DECAY 0.66, ENV ATK 0.2, GATE LEVEL 0.024, E.DECAY 0) in the dark excerpt
When the rests and the ON steps are measured
Then the rests are 23.2 dB deep (ref 21.9; target 20 or more)
  And the time to -20 dB after a rest is 68.5 ms (ref 54)
  And the dark ON swell is 10.9 dB (ref 9.5) with t90 112 ms (ref 85)
  And the dark crest is 10.7 dB (ref 11.9)
  And the open attack at 20 ms is -0.78 oct (ref -0.94) and the tail's -0.73 oct (ref -0.84)
  And the open release is -23.9 oct/s (ref -24.4) and the tail release -18.9 oct/s (ref -23.0)
  And Q 4.76, the roll-off -16.6 dB/oct and the open H1 per octave 0.00 are unchanged
Given A04 through the whole voice at sweep 7
Then rests are 20 - 35 dB deep (32.7), reach -20 dB in 45 - 75 ms (68) and swell 7 - 12 dB (11.4)
Given the regression harness (motm.py cmpgolden against the pre-pass snapshot)
Then sounds 1 - 19, ACID COMBO, A01 and A02 are bit-identical
  And ACID 292 and ACID SLOW move at most 0.09 dB peak and 0.05 dB RMS, and A03 +0.60 dB peak and at most 0.1 dB RMS
```

**Changed 17 Dec 2026.** The dark long-term spectrum criterion is measured with the reference's floor added (1.9 dB; 40 Hz to 1 kHz: 2.3 dB), not full band (23.7 dB, up from 6.9): the reference's dark passage above about 1.5 kHz is stationary recording hiss at -13 to -16 dB, which a clean render cannot match, and the old 6.9 dB came from strike flashes.

**Evidence (17 Dec 2026).** `notes/acid-tuning.md` section 9. `test_lpg` `test_motm` (the release from 2 kHz now has its own window: -1.41 oct in 20 ms, then -25.5 oct/s) and `test_motm_edge` (the bare gate's edge has no more HF energy than the struck onset it replaced: -35.5 against -34.2 dB); `test_factory` `test_motm_dark`; the MOTM ACID settings checks. `sh tools/test.sh` ALL PASSED, `sh tools/build.sh check` PASSED. **Open (not a defect of the pass):** the dark character lives in a narrow knob range, ENV -> LPG about 5 - 8 (at 10 the swell is 3.5 dB); the tail releases more slowly than the reference; dark H1 per octave is 3.1 against 5.45. Nobody has listened (OI-01, OI-30).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.6.1.a | `rp_lpg.c` reference-matched cell: fast pool (22 %, 10 ms), dim-light creep, linear term fade, AC-coupled feedback below 70 Hz, DECAY 0.66 | DSP-LPG | LPG | unit test | done |
| T1.6.6.1.b | `rp_voice.c`: a bare gate (SUSTAINED, E.DECAY below 0.1) fades the strike out; only MOTM ACID has E.DECAY 0 | DSP-LPG | VOICE | unit test | done |
| T1.6.6.1.c | MOTM ACID: DECAY 0.66, ENV ATK 0.2 (4.6 ms), GATE LEVEL 0.024; recalibrate the knob curves in `motm_knobs.py` | DSP-LPG | VOICE | unit test | done |
| T1.6.6.1.d | `test_motm`, `test_motm_edge`, `test_motm_dark`; update the MOTM ACID settings checks | DSP-LPG | LPG | unit test | done |
| T1.6.6.1.e | Regression against the pre-pass snapshot (`motm.py cmpgolden`) | DSP-LPG | LPG | scripted wasmtest | done |

##### F1.6.7 · MOTM FULL and the velocity-automated sweep

The whole synth segment of the owner's reference recording (63.4 - 247.6 s), as 19 patterns on song rows 1 to 19 (rows 8 to 26, after LANTERN, until LANTERN was removed on 17 Dec 2026; ADR 0024). The hand sweep is written into the velocities of the bass. Added 17 Dec 2026. Source: `notes/motm-full.md`. A04 is unchanged: it stays the plain one-bar loop for sweeping by hand.

###### S1.6.7.1 · Measure the whole segment

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Should | M | inspection | done |

**Story.** As the owner, I want the whole segment measured bar by bar, so that the song follows the recording and not an impression of it.

**Requirements.**

- **REQ-LPG-014** (functional, Should, inspection): The segment shall be analysed on the reference's own grid (156.45 ms per step, 95.88 bpm, 74 bars of 16 steps) for the bass's way of playing (held, gated, pings), the cutoff of every step and bar, and the drums per bar, and the results shall be kept in `notes/motm-full.md`.

**Acceptance criteria.**

```gherkin
Given the reference (63.4 - 247.6 s) and the scorer's own frame fits (2-pole cutoff, 5 ms hop, 90th percentile per step)
When the 74 bars are analysed
Then notes/motm-full.md has a per-bar table of the cutoff (136 Hz to 8.4 kHz), the bass regime and the drums
  And the drums run from 123.55 s (bar 24, step 8) to about 221.2 s (bar 63): kick 0 4 8 11 12, closed hat 2 6 10 14, snare 4 12, open-hat tick 13 15, cymbal 3 5 11 13, no swing
  And the lost steps (voice-overs, the edit before bar 0, drum hits more than 1.5 octaves above their neighbours) are interpolated in log frequency and listed
```

**Evidence (17 Dec 2026).** `notes/motm-full.md` 1 and 2 (the per-bar table; the drum table with the confidence for each voice; the finding that the reference's kick is an 808-style pitch drop and not a 606 kick). The reference recording and `score.py` live outside the tree (`$MOTM_REF`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.7.1.a | Fit the cutoff per step and per bar over 74 bars | DSP-LPG | VOICE | inspection | done |
| T1.6.7.1.b | Transcribe the drums per bar and measure each voice's spectrum and decay | DSP-LPG | VOICE | inspection | done |

###### S1.6.7.2 · Play the sweep without a player

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | functional | Should | H | unit test | done |

**Story.** As a player, I want the song to sweep the bass by itself, so that I hear the reference's sweep without turning a knob.

**Requirements.**

- **REQ-LPG-015** (functional, Should, unit test): Because a matrix amount cannot be locked, the bass of every chain pattern shall be MOTM ACID with LPG VEL 1.0, ENV -> LPG 72 and LEVEL 0.757, so that a trig's velocity v sets the sweep amount to v x 72 / 127; the velocities shall be fitted in a closed loop against the reference's cutoff per step.

**Acceptance criteria.**

```gherkin
Given the chain rendered from row 8 and measured with the same 90th-percentile fit as the reference
When the cutoff of each bar is compared (three rounds of 0.8 x log-error correction)
Then the per-bar error is 0.036 oct rms and 0.25 oct at most (bar 34), and 0 of 74 bars are over 0.3 oct (superseded 18 Dec 2026: see "Changed 18 Dec 2026" below)
  And the velocities run from 11 to 123 (amounts 6 to 70) (now 7 to 118, amounts 4 to 67)
  And the dark bars 65 - 67 carry velocities 11 - 24 (amounts 6 - 14)
  And the gate is a bare gate (E.DECAY 0), so velocity changes nothing but the sweep
Given the three regimes
Then gated bars have trigs only on the ON steps (lengths 1, 2 or 3 steps) with a TUNE lock on every step, the off steps being trigless lock trigs
  And ping bars have a trig on every step (3/4 step, TUNE 0), and legato bars a trig on every step 1 step long
```

**Known miss.** Bar 34 does not open past about 6.5 kHz (median) against 7.7 kHz, with single steps up to 9.5 kHz: the ping regime saturates there. **Resolved 18 Dec 2026:** the 7.7 kHz was the reference's hats read as bass; on the refit's drum-masked reading bar 34 is 7.6 kHz against 7.6 kHz.

**Changed 18 Dec 2026 (velocity refit, at the owner's request; T1.6.7.2.d).** After the engine fix of 18 Dec (4x oversampled gate, half-octave SERIES tables), the old figure no longer held: on the same tool, 0.092 oct rms and 0.56 oct per bar. Per step it was 0.260 oct rms and 1.91 oct at most. Two faults:
- The bright steps had been fitted while SERIES stopped at 11.6 kHz under their peaks.
- In the drum bars the estimator read the reference's hats (~11 kHz for the first ~55 ms of a step) as the bass.

The refit uses the estimator in `tools/render/m606.py` (`step_fc2`), the same on both sides:
- 1/24-octave grid with parabolic refinement;
- frames that overlap a drum hit's ring dropped;
- a step counted only where the reference can be read: 526 of 667 trig steps. The others are voice-overs, drum-masked, under the kick band, above 13.5 kHz, or the dark passage. The dark passage is checked by a band-energy ratio instead.

It changes only the `vel` of the bass's existing trigs (`python3 tools/render/m606.py refit`).

```gherkin
Given the chain rendered with the current engine and the reference, both measured per trig step with step_fc2
When the closed loop moves each readable step by -0.8 x error / the measured slope (at most 16 per round) until the rms stops improving
Then the 526 readable steps are 0.027 oct rms and 0.11 oct at most from the reference, none over 0.15 oct (before: 0.260 rms, 1.91 max, 51 over 0.15)
  And C03 steps 14, 17 and 19 are +0.02, -0.00 and +0.00 oct (before +0.50, +0.49, +0.49); C02 steps 49 and 51 are +0.03 and -0.01
  And the 92 steps with a borrowed target (readable neighbours, or readable steps of the same brightness) are 0.024 oct rms, 0.09 oct at most from it
  And the quantisation floor (half a velocity step) is 0.018 oct at 6 - 13 kHz and 0.043 oct at 0.2 - 1 kHz, under both targets (rms 0.05, max 0.2)
  And 245 of 667 velocities changed, in data/factory/patterns/C01 - D03 only, and nothing else in those files
  And sounds 0 - 28 and A01 render bit-identically (234 of 236 golden renders; only the song's two differ)
  And the song keeps its level (whole -19.7 dBFS, true peak before the clipper -1.43 dBFS, leveller 0.7 dB), its drum balance (-2.3 / -2.2 / -1.9 / -4.6 dB), its drums (370 / 370) and its length (185.2 s, stops at its END)
  And over the reference's open range the chain's p95 cutoff is 9133 Hz against 9133 (before 11507)
```

The two tests that pin the data were re-baselined openly: `test_factory` `MF_HASH` 0xfcdf4a8b -> 0xe4270c8a and `test_content` `PIN_RP` 0xa584d14601558c61 -> 0x2e34e0f352fb5fb4. The library pin and the kit and sound hashes are unchanged. Not accepted until the owner has listened (`build/listen/sweep-refit-c03.wav`, `motm-full.m4a`; S1.6.7.4).

**Evidence (17 Dec 2026).** `tools/render/m606.py gen iter` rewrites the `MF-DATA` block in `rp_factory.c`; `test_factory` section 8 (the dark bars carry low velocities; every chain pattern's header, sounds, steps and locks). `notes/motm-full.md` 3.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.7.2.a | Calibrate velocity to the sweep amount (closed loop, not the acid-tuning 4 curve) | DSP-LPG | VOICE | unit test | done |
| T1.6.7.2.b | Write the three bass regimes and the per-step velocities (`MF-DATA`, `motm_full()`) | DSP-LPG | VOICE | unit test | done |
| T1.6.7.2.c | Check the dark bars and every chain pattern in `test_factory` section 8 | DSP-LPG | VOICE | unit test | done |
| T1.6.7.2.d | Refit the bass velocities against the reference with the current engine, at the owner's request (18 Dec 2026): readable steps 0.027 oct rms, 0.11 oct at most (target 0.05 / 0.2); C03 steps 14 / 17 / 19 within 0.02 oct; velocities only; MF_HASH and PIN_RP re-baselined; `notes/accent.md` "Velocity refit" | DSP-LPG | VOICE | unit test | done |

###### S1.6.7.3 · Chain the segment into the factory song

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Should | M | unit test | done |

**Story.** As a player, I want the whole segment as the factory song, so that I can play the reference's piece without building it.

**Requirements.**

- **REQ-OSC-020** (functional, Should, unit test; changed 17 Dec 2026, ADR 0024): The factory project shall hold patterns C01 to C16 and D01 to D03 (named MF 01 to MF 19; 74 bars at 95.9 bpm stored), song rows 1 to 19 playing them once each with no mutes, one END, on row 19, and the drums on their own tracks, unmuted and unconditional (T2 606 KICK, T3 606 SNARE, T4 606 HAT, T5 606 OPENHAT, T6 606 CYMBAL).
- **REQ-OSC-021** (performance, Should, scripted wasmtest; changed 17 Dec 2026, ADR 0024): MOTM FULL, started from a fresh project with song mode on and PLAY (row 1; BPM/PAT is on in the factory project), shall stop exactly at its END after 185.2 s (test tolerance 0.5 s), peak below -1 dBFS before the soft clip, RMS -23 to -16 dBFS, no NaN, no gap over 2 s under -40 dBFS, and silence 3 s after the END.

**Acceptance criteria.**

```gherkin
Given a fresh project, BPM/PAT on, the SONG tab on row 08, F6 GO, then PLAY
When the chain plays to its end
Then all 19 patterns are heard and none of LANTERN
  And it lasts 185.2 s (74 x 16 steps at 95.9 bpm; the reference is 185.25 s) and stops at its END
  And each drum track rendered alone matches the transcription in 370 of 370 track-bars, with onsets -0.2 ms from the grid (at most 0.5 ms)
  And the drums over the bass alone are -2.2 dB (kick and hat), -2.2 (+ snare), -1.9 (full kit) and -4.3 (four on the floor); the reference is about -2.1
  And the section RMS after the effects is -20.4 (legato), -20.1 (gated), -20.0 (pings), -19.2 (kick and hat), -19.2 (+ snare), -19.1 (full kit), -19.4 (four on the floor) and -20.5 (after) dBFS; the whole is -19.7
  And the true peak before the clipper is -1.44 dBFS (4x oversampled; sample peak -1.53)
  And there is no NaN, no clipping at the output, and -89 dBFS 3 s after the END
  And the leveller's mean gain reduction is 0.6 dB
Given sh tools/build.sh check
Then it PASSES with the CPU of its own random-play scenario at a mean 4.8 %, a 99.9th percentile 10.7 % and a peak 14 % of a 128-frame block
```

**Evidence (17 Dec 2026).** `test_factory` section 8 (the drum transcription bar by bar; the whole render from row 8: length, all 19 patterns, none of LANTERN, no NaN, peak, RMS, drums over bass 0.3 - 4 dB, no gap, silence after the END) and the two-END song table in section 5; `build/render/m606 chain` (the song from a row, solos per track mask). Native render cost: 186.7 s in 3.3 s CPU (1.8 % of real time). Sounds 1 - 30, B01 - B07 and rows 1 - 7 are bit-identical to the LANTERN-only version (hashes in `test_factory` section 8). `sh tools/test.sh` ALL PASSED, `sh tools/build.sh check` PASSED, `tests/a11y/flash-check.sh` PASSED.

**Changed 17 Dec 2026.** With the rebuilt kit (F1.6.12) the drums sit 1.9 - 2.3 dB under the bass in the drum sections, the loudest section is -19.2 dBFS RMS, the true peak before the clipper is -1.8 dBFS and the drum onsets are within 2.2 ms of the grid (S1.6.12.2). The section RMS and peak figures in the criteria above are the first kit's.

**Changed 17 Dec 2026 (ADR 0024).** LANTERN was removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song. MOTM FULL moved to rows 1 - 19 with its END on row 19, and the factory project turns BPM/PAT on. So SONG and PLAY on a fresh project play it from row 1 at 95.9 bpm and stop at its END; a second STOP rewinds to its start. The criteria above that say "row 08", "BPM/PAT on" or "none of LANTERN" now read "row 1", "the factory's BPM/PAT" and "no other pattern". The render is bit-identical to the old render from row 8 with BPM/PAT on (one FNV hash of all 185.2 s; `notes/motm-full.md` 7). `test_factory` sections 5 and 8 check it: the 19-row table, one END, bank B empty, C01 - D03 and the kit hash-identical to before, the render from a fresh SONG + PLAY (185.2 s, tails ring out, -89 dBFS 3 s later), and STOP twice back on row 1.

**Known limits** (see OI-31, OI-36). The loudest section, the full kit, was -19.1 dBFS RMS (now -19.2): 2 dB under the -17 dBFS target, because raising it would put the coincident kick, snare and cymbal peaks into the soft clipper. The voice-overs of the reference (74.5 - 79 s, 100 - 104 s) are not reproduced.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.7.3.a | Write C01 - D03 (`motm_full()`, `mf_drums()`) and the song rows 8 - 26 with the END on row 26 | DSP-OSC | VOICE | unit test | done |
| T1.6.7.3.b | `tools/render/m606.c` `chain` and `info`, `m606_build.sh`, `m606.py` | QA | VOICE | demo | done |
| T1.6.7.3.c | `test_factory` section 8 and the section 5 song table | QA | VOICE | unit test | done |
| T1.6.7.3.d | Run the gate: `sh tools/test.sh`, `sh tools/build.sh check`, flash check | QA | VOICE | vibe-check | done |
| T1.6.7.3.e | Remove LANTERN (song rows 1 - 7, B01 - B07, sounds 24 - 30) at the owner's request; MOTM FULL on rows 1 - 19 with the END on row 19; BPM/PAT on in the factory project; prove A01 - A04, sounds 1 - 23, the kit and C01 - D03 unchanged (ADR 0024) | DSP-OSC | VOICE | unit test | done |

###### S1.6.7.4 · Listen to MOTM FULL

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | usability | Should | M | listening test | in progress |

**Story.** As the owner, I want to hear the chain next to the reference's drums, so that I can judge the sweep, the drums and the level by ear.

**Requirements.**

- **REQ-QA-012** (usability, Should, listening test): The build shall provide `motm-full.wav` (dry, mono), `motm-full-fx.wav` (default effects, stereo) and `motm-ab-drums.wav` (the reference's bars 46 - 50, 0.5 s of silence, ours) and an 11-question checklist; the owner shall judge them.

**Acceptance criteria.**

```gherkin
Given build/listen/
When the owner plays motm-full.wav, motm-full-fx.wav and motm-ab-drums.wav
Then the owner answers the 11 questions of notes/motm-full.md 9 (does the sweep follow the hand, is the kick heavy, is the snare a snare, are the hats short enough, are the drums about 2 dB under the bass, is the dark passage dark and quiet, is it loud enough next to LANTERN, does it start and stop cleanly from row 8)
  And each "no" names the constant to change
```

**Evidence (17 Dec 2026).** The files exist (`.wav` and `.m4a`). Awaiting owner (OI-30). Nobody has listened.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.7.4.a | Render the listening files and write the checklist | QA | VOICE | demo | done |
| T1.6.7.4.b | Listen and answer (SRS OI-30) | QA | OWNER | listening test | ready |

##### F1.6.8 · Additive 606-style kit

Six drum sounds made only from the instrument's own modules: the harmonic oscillator with SERIES and TILT, the folder, WOOD, the mod oscillator's FM and AM, and the vactrol in GATE mode. There was no noise source and there are no samples. **Superseded 17 Dec 2026 for sounds 31, 32, 33, 35 and 36: they were rebuilt with the noise and the function generator (F1.6.12); 606 OPENHAT is as described here.** They were found by a random and local search against the reference's measured drums. Added 17 Dec 2026. Source: `notes/motm-full.md` 4.

###### S1.6.8.1 · Play a drum kit built by additive synthesis

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | functional | Should | H | unit test | done |

**Story.** As a player, I want a drum kit in the factory pool that is made from the same modules as everything else, so that I can program drums on the instrument without samples.

**Requirements.**

- **REQ-OSC-022** (functional, Should, unit test): The factory pool shall be appended (never reordered) with sounds 31 606 KICK, 32 606 SNARE, 33 606 HAT, 34 606 OPENHAT, 35 606 CYMBAL and 36 606 TOM, each made only from the harmonic oscillator (sliders, SERIES, TILT), the folder, WOOD, the mod oscillator (FM, AM) and the vactrol in GATE mode with LPG VEL 1, using no noise source and no sample. **Changed 17 Dec 2026:** the rebuilt kit may also use NOISE and the function generator (REQ-OSC-024); no sample.

**Acceptance criteria.** Each voice rendered alone at its chain note, at velocity 1.

```gherkin
Given the six sounds
Then the peaks are -4.7 (kick), -8.1 (snare), -9.0 (hat), -7.3 (open hat), -4.9 (cymbal) and -8.1 (tom) dBFS
  And the -20 dB times (5 ms RMS envelope) are 118, 165, 38, 130, 112 and 82 ms
  And the centroids are snare 3.7 kHz, hat 5.7 kHz, open hat 5.3 kHz, cymbal 5.75 kHz
  And the kick pitch falls from 151 Hz (4 - 16 ms) to 50 Hz (100 - 180 ms) and the tom's from 183 to 93 Hz
  And every sound is in GATE mode with LPG VEL 1, patches ENV -> LPG and has at least two routes (the factory rule in test_voice)
```

**Changed 17 Dec 2026.** The numbers of this story's criteria (peaks, -20 dB times, the kick's 151 to 50 Hz) belong to the first kit; the rebuilt kit's numbers are in S1.6.12.1.

**Evidence (17 Dec 2026).** `test_factory` section 8 (the kit's names and ids, GATE mode and LPG VEL 1, per-voice level, decay, centroid and pitch fall). Names have at most 11 characters, so "606 OPENHAT". The PRESS -> FM routes do nothing in the sequencer; they are there for the two-route rule and dirty the metal when played with pressure.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.8.1.a | Search the recipes against the reference (`m606.py search`), then round them | DSP-OSC | VOICE | inspection | done |
| T1.6.8.1.b | Append sounds 31 - 36 to the pool | DSP-OSC | VOICE | unit test | done |
| T1.6.8.1.c | Check the kit's level, decay, centroid and pitch fall in `test_factory` section 8 | DSP-OSC | VOICE | unit test | done |

###### S1.6.8.2 · Know where each drum misses

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | usability | Should | M | inspection | done |

**Story.** As the owner and as a player, I want every voice scored against the reference with its biggest miss written down, so that nobody expects the kit to be the reference.

**Requirements.**

- **REQ-OSC-023** (usability, Should, inspection): Each kit voice shall be scored against the reference with the reference's own measures (pitch fall, decay times, centroid, 1/3-octave shape, line contrast), and its biggest miss shall be written in `notes/motm-full.md` and in the manual.

**Acceptance criteria.**

```gherkin
Given each voice rendered alone at its chain note
When scored with `python3 tools/render/m606.py kit`
Then notes/motm-full.md and manual section 10.6 give for each voice the measured value, the reference value and the biggest miss
  And the kick starts at 165 Hz (ref 226) with an HF click -20 dB at 26 ms (ref 10 ms)
  And the snare centroid is 3687 Hz (ref 3782) with 1.1 - 1.8 kHz 4 - 5 dB too strong
  And the hat centroid is 5724 Hz (ref 5832) with 5.7 - 7.2 kHz 5 - 7 dB low, 11.4 kHz 5 dB low and a tail to -30 dB 12 ms too long
  And the open hat centroid is 5264 Hz (ref about 5.8 kHz) with skirts 4 - 5 dB too strong at 4.5 and 7.2 kHz
  And the cymbal centroid is 5745 Hz (ref 5767) with 2.8 - 4.5 kHz 4 - 8 dB too strong and its lines not at the reference's frequencies
  And the tom (196 to 93 Hz) is not scored: the reference has no tom
  And the shape error (rms) is 2.1 dB (snare), 1.4 (hat), 1.9 (open hat) and 4.1 (cymbal)
```

**Changed 17 Dec 2026.** The measured values above are the first kit's. The kit was rebuilt (F1.6.12; S1.6.12.1 has the new values and the remaining misses). The manual's table 10.6 shows before and after.

**Evidence (17 Dec 2026).** `notes/motm-full.md` 4 and 6; manual 10.6. The causes were engine limits: one envelope per voice (the kick's click), no noise source (the snare and hats were sidebands), no high-pass (OI-32). The first two were removed by the noise and the function generator; the third remains.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.8.2.a | Score each voice (`m606.py kit`) and name its biggest miss | QA | VOICE | inspection | done |
| T1.6.8.2.b | Put the misses in the manual (10.6) as an honest table | DOCS | MANUAL | inspection | done |

###### S1.6.8.3 · Listen to the kit

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | usability | Should | M | listening test | in progress |

**Story.** As the owner, I want to hear each drum alone and in the pattern, so that I can decide whether the kit is good enough or needs the modules in FUTURE-MODULES.

**Requirements.**

- **REQ-QA-013** (usability, Should, listening test): The build shall provide `606-kit.wav` (each voice alone four times, then the kit's pattern alone for bars 46 - 49); the owner shall judge it.

**Acceptance criteria.**

```gherkin
Given build/listen/606-kit.wav and motm-ab-drums.wav
When the owner listens
Then the owner says whether the snare is a snare or a ringing plate, the hats short and bright enough, the cymbal metallic and not a second snare, and the kick heavy enough
  And any "no" names the sound parameter to change (notes/motm-full.md 9)
```

**Evidence (17 Dec 2026).** `606-kit.wav` exists. Awaiting owner (OI-30). Nobody has listened.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.8.3.a | Render `606-kit.wav` | QA | VOICE | demo | done |
| T1.6.8.3.b | Listen and answer (SRS OI-30) | QA | OWNER | listening test | ready |

##### F1.6.9 · Noise source after the Buchla 266

Each track gets an audio-rate noise source modelled on the noise outputs of the Buchla 266 Source of Uncertainty (flat, -3 dB per octave, +3 dB per octave), mixed into the low pass gate's input beside the oscillator. Added 17 Dec 2026 on the owner's decision "integrate the Buchla source of uncertainty for noise" (brief line B19). Sources: `notes/noise-fg.md` 1 to 4, ADR 0023. The 266's random voltages are not built: RANDOM covers the stored and the smoothed one (FUTURE-MODULES FM-03).

###### S1.6.9.1 · Add noise of three colours to a sound

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Should | M | unit test | done |

**Story.** As a sound designer, I want a noise level and a three-way colour switch on every track, so that I can make snares, hats, breath and wind from the instrument's own voice.

**Requirements.**

- **REQ-MOD-010** (functional, Should, unit test): Each track shall have an audio noise source with the parameters NOISE (id 49, default 0 = off, square law on the gain, step name "OFF" or dB) and N.COLOR (id 50, 3 steps LOW, FLAT, HIGH, default FLAT), mixed after the oscillator and the wood body into the low pass gate's input. Its generator shall be a per-track xorshift32 with a fixed seed per track, separate from RANDOM's, so renders repeat and no existing random sequence moves.
- **REQ-MOD-011** (performance, Should, unit test): The three colours shall have slopes of -3, 0 and +3 dB per octave within 0.5 dB in third-octave bands from 50 Hz to 15 kHz, at 44.1, 48 and 96 kHz, and the same RMS (0.25 at NOISE 1, within 0.001); the cross-correlation of two tracks over lags of plus or minus 64 samples shall be at most 0.01; NOISE shall follow a 12 dB square law.

**Also verifies.** NFR-RT-001, NFR-RT-003.

**Acceptance criteria.**

```gherkin
Given a track with NOISE 1 and the gate open, at 44.1, 48 and 96 kHz
When the three colours are analysed in third-octave bands from 50 Hz to 15 kHz
Then the slopes are -3, 0 and +3 dB per octave within 0.46 - 0.50 dB (the filter itself is within 0.2 dB)
  And the RMS is 0.250 +- 0.001 for all three, and NOISE 0.5 is 12 dB lower than 1
  And two renders of the same track are identical
  And the cross-correlation between tracks 1 and 2 is at most 0.008 (LOW), 0.005 (FLAT) and 0.006 (HIGH)
  And all 8 tracks differ
Given NOISE 0
Then the noise branch does not run and the output is bit-identical to the output before the noise existed
```

**Evidence (17 Dec 2026).** `test_mod` section 'the noise' (`noise_colours`, `noise_tracks`) and `test_voice` `noise_fg`; `notes/noise-fg.md` 1, 2 and 4. The filters are 5 first-order pole / zero sections at 20, 79.9, 289, 1144 and 5681 Hz (poles) and 43, 150.5, 566, 2434 and 16884 Hz (zeros), matched-z, computed at init; HIGH is the exact inverse of LOW. The noise enters at the gate's input; feeding it into the wood body as well was measured on the snare and rejected (cost 1.04 against 1.05, with a boxy shell). Nobody has listened.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.9.1.a | Write `vd_noise_next`, the colour filters and the level normalisation in `rp_mod.c` | MOD | VOICE | unit test | done |
| T1.6.9.1.b | Mix the noise at the gate's input in `rp_voice.c`; skip the branch at NOISE 0 | MOD | VOICE | unit test | done |
| T1.6.9.1.c | Measure slopes, level, repeatability and independence at 3 sample rates (`test_mod`) | MOD | VOICE | unit test | done |

##### F1.6.10 · Function generator after the Buchla 281e

Each track gets a second envelope, one channel of a Buchla 281e-style function generator, with its own three depths instead of a ninth matrix source (ADR 0023). Added 17 Dec 2026 on the owner's decision "model 281e for the fast envelope" (brief line B19). Source: `notes/noise-fg.md` 1 to 4. The 281e's quadrature mode is not built (FUTURE-MODULES FM-23).

###### S1.6.10.1 · Shape a fast second envelope

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Should | M | unit test | done |

**Story.** As a sound designer, I want a second envelope with times from 1 ms to 10 s and three modes, so that a click, a sweep and a slow cycle can run beside the Easel envelope.

**Requirements.**

- **REQ-MOD-012** (functional, Should, unit test): Each track shall have a function generator with F.ATK (id 51, 1 ms to 10 s, exponential, default 1 ms), F.DEC (id 52, 1 ms to 10 s, default 100 ms) and F.MODE (id 53, TRANSIENT, SUSTAINED or CYCLE), a linear attack from the current level, a decay that reaches 0 exactly at the set time, started by the same events as RP_ENV_TRIG, and a level ST.fg[track] (0 to 1) at the end of each control tick.

**Also verifies.** NFR-RT-001.

**Acceptance criteria.**

```gherkin
Given the function generator at its extreme times
Then the 1 ms and the 10 s ends are within 10 % of the setting
  And the attack is linear (50 % at half the time) and the decay passes 50 % at 12 - 20 % of its time
Given F.MODE SUSTAINED, TRANSIENT and CYCLE
Then SUSTAINED holds while the gate is high, TRANSIENT ignores the gate length
  And CYCLE with F.ATK 50 ms and F.DEC 50 ms runs 10 cycles a second and stops when the gate falls
Given a retrigger while the level is above 0
Then the slope stays bounded (no click)
```

**Evidence (17 Dec 2026).** `test_mod` `fg_times`, `fg_modes`; `rp_map_fg_s` checked in `test_voice`. ENV's own cycling does not fire it. `notes/noise-fg.md` 1 and 4.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.10.1.a | Write the function generator in `rp_mod.c` (attack, decay, the three modes, the trigger events) | MOD | VOICE | unit test | done |
| T1.6.10.1.b | Measure times, modes and the retrigger slope (`test_mod`) | MOD | VOICE | unit test | done |

###### S1.6.10.2 · Aim the function generator with its own depths

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Should | M | unit test | done |

**Story.** As a sound designer, I want three depths of my own on the function generator, that I can lock on a step, so that a kick's sweep or a snare's burst can change from step to step, which a matrix route amount cannot.

**Requirements.**

- **REQ-MOD-013** (functional, Should, unit test): The function generator shall act through three ordinary, lockable parameters: F>PITCH (id 54, bipolar, plus or minus 48 st at the ends, 48 x b x |b|, 0 at the centre), F>GATE (id 55, bipolar, plus or minus 100, added to the gate's control as the matrix's LPG destination is) and F>NOISE (id 56, 0 to 100 %, a VCA on the noise only: gain = NOISE x (1 - F>NOISE x (1 - fg))); the matrix shall stay 8 x 8 with eight sources.

**Also verifies.** REQ-SEQ-007.

**Acceptance criteria.**

```gherkin
Given F>PITCH +27.5 st (the value at the depth's top for the test)
Then the pitch sweeps from 223.9 Hz down to 46.25 Hz, each of 299 chunks within 0.002 st of the curve
  And the oscillator glides its increment linearly inside a chunk (segments of 0.67 ms or less)
Given F>NOISE 1
Then the noise is a burst in the first 10 ms, then silence; at 0.5 half the noise stays
Given F>GATE +50 and -50
Then the gate opens to 0.5 and closes by 0.5 x ST.fg
Given F>PITCH at its centre, F>GATE at its centre and F>NOISE 0
Then the output is bit-identical to the output before the function generator existed
```

**Evidence (17 Dec 2026).** `test_voice` `noise_fg` (the pitch sweep, the F>NOISE burst, F>GATE both ways, the CYCLE voice staying alive); the depths are lockable because they are ordinary parameters (REQ-SEQ-007). A dedicated FM depth was not added: the kick's click came out right with ENV -> FM (-12.2 dB against the reference's -12). `notes/noise-fg.md` 1, 2 and 4.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.10.2.a | Apply F>PITCH per chunk (glide inside the chunk), F>GATE and F>NOISE in `rp_voice.c` | MOD | VOICE | unit test | done |
| T1.6.10.2.b | Skip each path at its neutral value | MOD | VOICE | unit test | done |
| T1.6.10.2.c | Test the sweep, the burst, the gate depths and CYCLE (`test_voice`) | MOD | VOICE | unit test | done |

###### S1.6.10.3 · Old sounds, patterns and projects are unchanged

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | compliance | Must | M | unit test | done |

**Story.** As a player with saved work, I want every sound, pattern and project that existed before the noise and the function generator to sound and load exactly as before, so that nothing I made changes.

**Requirements.**

- **REQ-PLATFORM-023** (compliance, Must, unit test): The eight parameters (ids 49 to 56, RP_P_COUNT 57) shall be appended at the end of the table; a project file written with 49 parameters (and the earlier layouts) shall load with the new ones at their defaults; the DAW map shall list 18 parameters per track and still fit VIBE_MAX_PARAMS (256).
- **REQ-QA-014** (compliance, Must, unit test): Sounds 1 to 30, patterns A01 to A04 and the LANTERN song (B01 to B07) rendered with the build before and after shall be bit-identical (105 renders).

**Also verifies.** REQ-OSC-016.

**Acceptance criteria.**

```gherkin
Given a project file saved with 49 parameters per sound
When it is loaded
Then the new eight parameters are at their defaults and a round trip is exact
Given sounds 0 - 29, A01 - A04 and B01 - B07 rendered with the old and the new build
Then the 105 renders are bit-identical
Given vibe-check
Then the Editor (10 cards) passes and the DAW map has 18 parameters per track (187 in all)
```

**Evidence (17 Dec 2026).** `test_store` (the 49-parameter layout and the earlier ones, plus a round trip), `test_factory` section 8 (hashes of sounds 24 - 30, B01 - B07 and song rows 1 - 7; those hashes went with LANTERN on 17 Dec 2026, ADR 0024), the 105-render comparison in `notes/noise-fg.md` 2, `tools/build.sh check`. SERIES became a DAW automation parameter at the same time, which closes OI-35. `rp_store.c` needed no change.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.10.3.a | Append ids 49 - 56 after RP_SERIES; set the `daw` flags (series, noise, fg_dec, fg_pitch, fg_lpg, fg_noise) | PLATFORM | PLATFORM | unit test | done |
| T1.6.10.3.b | Test the 49-parameter file and the earlier layouts (`test_store`) | PLATFORM | PLATFORM | unit test | done |
| T1.6.10.3.c | Render 105 old renders with both builds and compare | QA | QA | unit test | done |

##### F1.6.11 · Controls for the noise and the function generator

Where a player finds the eight new parameters, in the pattern of the existing pages (the tab table of `rp_ui_pages.c`, F-key sets as SERIES has them). Added 17 Dec 2026. Source: `notes/noise-fg.md` 6; the pictures are `docs/img/manual/sound-noise.png`, `gate-function.png`, `gate-function-depths.png`, `home-sound-noise.png` and `home-gate-function.png` (made by `docs/manual-shots/gen_shots.py`).

###### S1.6.11.1 · Set the noise from the SOUND page

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Should | L | scripted wasmtest | done |

**Story.** As a player on the VIBE Box (no pads, no keys), I want NOISE and N.COLOR beside the oscillator controls, so that I can add and colour the noise without leaving the SOUND page.

**Requirements.**

- **REQ-UI-031** (accessibility, Should, scripted wasmtest): SOUND shall have a sixth tab, NOISE, reachable by touch, FOCUS or the tab keys only, with NOISE (encoder 1), N.COLOR (encoder 2, one step a detent, step name from `rp_param_format`) and F>NOISE (encoder 3); the panel shall state the state in words ("NOISE IS ON" / "NOISE IS OFF", the colour name, "more bass" / "even hiss" / "more top", the slope in dB per octave) and draw the colour on a 20 Hz to 20 kHz chart that does not move; the SOUND HOME shall list the tab and its controls.

**Also verifies.** REQ-UI-014, REQ-UI-021, NFR-A11Y-001.

**Acceptance criteria.**

```gherkin
Given the SOUND page on a VIBE Box
When I tap the NOISE tab and turn encoder 1 from the left end
Then NOISE reads OFF, then dB, and the panel says NOISE IS OFF or NOISE IS ON
  And encoder 2 steps LOW, FLAT, HIGH and the panel names the colour in words as well as drawing it
  And no element changes faster than the encoder is turned (no animation)
  And HOME lists NOISE, N.COLOR and F>NOISE
  And the six tabs fit the tab row and no text is cut
```

**Evidence (17 Dec 2026).** Edits in `rp_ui_pages.c` only (`body_noise`, the tab tables, `SOUND_HELP`). The screenshot `sound-noise.png` was looked at: the labels fit and nothing overlaps; the right-hand panel was reworded after a first picture showed the colour sentence cut. `sh tools/test.sh` ALL PASSED (27 checks), `sh tools/build.sh check` PASSED, `tests/a11y/flash-check.sh` PASSED. The first build with the tab table short of one entry crashed the 60 s random-event fuzz (a null body function); vibe-check caught it, the entry was added.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.11.1.a | SOUND tab 6 NOISE: encoders NOISE, N.COLOR, F>NOISE; `body_noise` (chart and words) | UI | UI | scripted wasmtest | done |
| T1.6.11.1.b | SOUND help rows: tabs, SERIES and NOISE; keep the overview in one column of 11 rows | UI | UI | inspection | done |
| T1.6.11.1.c | Screenshots `sound-noise`, `home-sound-noise` in `gen_shots.py` and `copy.sh` | UI | UI | scripted wasmtest | done |

###### S1.6.11.2 · Set the function generator beside the envelope

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Should | L | scripted wasmtest | done |

**Story.** As a player on the VIBE Box, I want the function generator on the GATE page beside the Easel envelope, with its times and its three depths on two F-key sets, so that I find the two envelopes together.

**Requirements.**

- **REQ-UI-032** (accessibility, Should, scripted wasmtest): GATE shall have a third tab, FUNCTION: F1 TIMES shows F.ATK, F.DEC, F.MODE, F2 DEPTHS shows F>PITCH, F>GATE, F>NOISE and F.DEC; the bipolar depths shall draw from the centre; step parameters shall show their step name; the panel shall write the three depths in words with their signs and draw the shape (a repeat for CYCLE, a hold for SUSTAINED); the lamp from ST.fg shall go through `rpui_lamp` (no more than about two bright-dark cycles a second, steady in MOTION CALM) and be paired with a true meter; the GATE HOME shall list the tab and its controls.
- **REQ-UI-033** (accessibility, Should, scripted wasmtest): The overview texts of the SOUND and GATE pages shall stay readable: at most 11 rows (one column) and no row cut by the overview's width.

**Also verifies.** REQ-UI-014, NFR-A11Y-003, NFR-A11Y-010.

**Acceptance criteria.**

```gherkin
Given the GATE page on a VIBE Box
When I tap the FUNCTION tab and press F2
Then the encoders show F>PITCH, F>GATE, F>NOISE and F.DEC, and the lit key says DEPTHS
  And F>PITCH and F>GATE draw from the centre and read +17.3 st or 0 with their sign
  And F.MODE reads TRANSIENT, SUSTAINED or CYCLE
  And the lamp does not flash faster than 2 Hz and the flash check passes, in MOTION FULL and CALM
  And HOME lists FUNCTION, F.ATK F.DEC F.MODE and F>PITCH F>GATE F>NOISE
```

**Evidence (17 Dec 2026).** Edits in `rp_ui_pages.c` only (`body_func`, the tab tables, `GATE_HELP`). `gate-function.png`, `gate-function-depths.png` and `home-gate-function.png` were looked at: the labels fit and nothing overlaps. The lamp follows the ENVELOPE tab's pattern (`rpui_lamp`, 0.7). `tests/a11y/flash-check.sh` PASSED. A first GATE overview of 12 rows switched the SDK's overview to two narrow columns that cut the text; it was cut back to 11 rows.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.11.2.a | GATE tab 3 FUNCTION with F1 TIMES / F2 DEPTHS; `body_func` (shape, depths in words, NOW lamp and meter) | UI | UI | scripted wasmtest | done |
| T1.6.11.2.b | GATE help rows (TABS, F1 / F2, FUNCTION) | UI | UI | inspection | done |
| T1.6.11.2.c | Screenshots `gate-function`, `gate-function-depths`, `home-gate-function` | UI | UI | scripted wasmtest | done |
| T1.6.11.2.d | Run the gate (`tools/test.sh`, `build.sh check`, `flash-check.sh`) | UI | UI | unit test | done |

###### S1.6.11.3 · Know both modules from the documents

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | usability | Should | L | inspection | done |

**Story.** As a player, I want the manual to say what the noise and the function generator are, where their controls are and how to use them, so that I can make a kick, a snare and a slow LFO without guessing.

**Requirements.**

- **REQ-DOCS-014** (usability, Should, inspection): The manual shall have sections 6.9 (noise after the 266) and 6.10 (function generator after the 281e), each with what it is, where its controls are, each control's range and sound, three recipes (kick, snare, CYCLE on the gate), what was left out and why the function generator has its own depths; the parameter reference, signal flow, glossary, DAW list, limitations and counts shall agree (57 parameters, 187 DAW parameters); QUICKSTART shall have a "make a kick" recipe; ADR 0023 shall record the decision.
- **REQ-DOCS-015** (compliance, Should, inspection): FUTURE-MODULES, SUBMISSION and the README shall mark the noise source and the second envelope as done, keep the remaining candidates and claim nothing unverified.

**Also verifies.** REQ-DOCS-013.

**Acceptance criteria.**

```gherkin
Given docs/ after the change
Then OPERATOR-MANUAL 6.9 and 6.10, 5.2, 5.3, 5.8, 10.6, 11, 12.1 and 13 give the same 57 parameters
  And every relative link and image path in docs/ resolves
  And no document says the instrument has no noise source
```

**Evidence (17 Dec 2026).** `docs/OPERATOR-MANUAL.md`, `docs/QUICKSTART.md`, `docs/FUTURE-MODULES.md`, `docs/SUBMISSION.md`, `README.md`, `docs/adr/0023-*.md`; the links and counts were checked by script on 17 Dec 2026.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.11.3.a | Write manual 6.9 and 6.10 and update 5.2, 5.3, 5.8, 10.6, 11, 12.1, 13 | DOCS | DOCS | inspection | done |
| T1.6.11.3.b | QUICKSTART recipe, FUTURE-MODULES, SUBMISSION, README | DOCS | DOCS | inspection | done |
| T1.6.11.3.c | ADR 0023 | DOCS | DOCS | inspection | done |
| T1.6.11.3.d | Check links, image paths and counts by script | DOCS | DOCS | inspection | done |

##### F1.6.12 · The 606-style kit rebuilt with the noise and the function generator

Sounds 31 to 35 (606 KICK, SNARE, HAT, CYMBAL, TOM) were rebuilt with NOISE and the function generator, following the owner's earlier request to keep an additive identity for the metal. 606 OPENHAT is unchanged. Added 17 Dec 2026. Source: `notes/noise-fg.md` 5. It supersedes the "no noise source" wording of REQ-OSC-022 and the kit numbers of S1.6.8.1 and S1.6.8.2, which stay below as the history of the first kit.

###### S1.6.12.1 · Move the kit closer to the reference

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-OSC | performance | Should | M | unit test | done |

**Story.** As a player, I want the kit's kick, snare, hat and cymbal rebuilt on the noise and the function generator, so that their measured misses shrink.

**Requirements.**

- **REQ-OSC-024** (functional, Should, unit test): The kit's sounds shall be rebuilt as follows and the pool's order kept: 606 KICK a sine (H1 alone) with F>PITCH about +30.4 st and F.DEC about 196 ms, ENV -> FM 25 and ENV -> LPG 50 in GATE mode; 606 SNARE a tone plus FLAT noise opened by F>NOISE 53 %, COMBO gate; 606 HAT the additive metal body (SERIES) plus HIGH noise; 606 CYMBAL the series at TUNE +12 st with less fold plus HIGH noise lifted by the function generator; 606 TOM the kick's recipe with F>PITCH +14 st over about 100 ms. 606 OPENHAT shall be unchanged. Nothing shall be a sample.
- **REQ-OSC-025** (performance, Should, unit test): Each rebuilt voice shall be scored with the same measures as before (1/3-octave shape, centroid, decay times, line contrast, peak) and its cost shall not rise except as written down: kick start pitch 228 Hz (reference 226) with the click's high part gone in 4 - 8 ms (reference 5 - 10); snare 1 - 2 kHz band -9.4 / -9.7 / -9.6 dB (reference -8.5 / -9.5 / -8.3); hat cost 0.767 (from 0.951); cymbal cost 0.943 (from 1.518).

**Also verifies.** REQ-OSC-023.

**Acceptance criteria.**

```gherkin
Given each voice rendered alone at its chain note, at velocity 1
When scored with `M606_OLD=<old binary> python3 tools/render/m606.py score`
Then the kick's pitch runs 228 223 198 171 119 76 56 48 Hz (reference 226 217 202 150 100 85 56 47), the click is -12.2 dB (reference -12) and decays 18 / 30 / 64 ms (reference 17 / 20 / 84)
  And the snare is -9.4 / -9.7 / -9.6 dB at 1131 / 1425 / 1795 Hz, shape 1.61, centroid 3761 Hz, cost 0.937 (before 0.907; the main miss is fixed, the cost is level)
  And the hat band is -16.1 -9.0 -6.2 -4.3 -2.1 -2.1 -5.0 dB, centroid 5881 Hz, -20 dB at 38 ms, cost 0.767
  And the cymbal is -17.4 / -15.7 / -7.9 dB at 2.85 / 3.59 / 4.53 kHz, shape 1.36, centroid 5702 Hz, cost 0.943
  And the tom runs 188 to 93 Hz with -20 dB at 56 ms
  And the open hat's cost is 0.972 as before
Given `tests/native/test_factory.c` section 8
Then each voice's peak, decay, centroid and pitch fall are inside their windows and the metal voices carry SERIES and HIGH noise
```

**Evidence (17 Dec 2026).** `test_factory` section 8; `notes/noise-fg.md` 5. Not met: the open hat. A search with noise found cost 0.877 but at a peak of -17 dBFS, 10 dB quieter and too quiet at LEVEL 1, so the old recipe was kept. Remaining misses: the hat's three lowest bands are 2 - 3 dB hot; the cymbal is 1 - 4 dB under the reference at 2.8 - 4.5 kHz; the snare's decay is a little longer at -6 dB; the gate is still a low pass only (OI-32).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.12.1.a | Search and round the recipes with noise and the function generator (`m606.py`) | DSP-OSC | VOICE | inspection | done |
| T1.6.12.1.b | Write sounds 31 - 36 in `rp_factory.c` | DSP-OSC | VOICE | unit test | done |
| T1.6.12.1.c | Update the kit checks in `test_factory` section 8 | DSP-OSC | VOICE | unit test | done |

###### S1.6.12.2 · MOTM FULL's drums keep their balance

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-LPG | performance | Should | M | unit test | done |

**Story.** As a player, I want MOTM FULL to keep its drum balance with the rebuilt kit, so that the song still matches the reference's mix.

**Requirements.**

- **REQ-QA-015** (performance, Should, unit test): With the rebuilt kit the drum track levels shall be snare 0.93, hat 0.92, cymbal 0.92, open hat 0.5, kick 1.0, the drums shall sit 1.9 - 2.3 dB under the bass in the drum sections (target 2 dB), 370 of 370 drum bars shall match the transcription with onsets within 2.2 ms of the grid, and the bass, its sweep and the drum pattern shall be unchanged.

**Also verifies.** REQ-OSC-021.

**Acceptance criteria.**

```gherkin
Given MOTM FULL rendered from row 8
Then the drums are 1.9 - 2.3 dB under the bass in the drum sections
  And 370 of 370 drum track-bars match, onsets within 2.2 ms of the grid
  And the loudest section is -19.2 dBFS RMS and the true peak before the clipper is -1.8 dBFS (sample peak -1.8)
  And sounds 1 - 30 and the bass are bit-identical to before
```

**Evidence (17 Dec 2026).** `test_factory` section 8; `notes/noise-fg.md` 5. Changed 17 Dec 2026: the drum balance, the loudest-section RMS and the peak of S1.6.7.3 (-19.1, -1.44) are replaced by these numbers. Not met: the loudest section is still 2 dB under the -17 dBFS target (OI-36). The kick is at LEVEL 1 and the bass sets the balance, so the rest is MASTER's job: MASTER +2 dB would put about 0.2 dB of the coincident peaks into the clipper.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.12.2.a | Set the drum track levels and re-check the transcription and balance (`m606.py level`, `drums`) | DSP-LPG | VOICE | unit test | done |
| T1.6.12.2.b | Re-run `test_factory` section 8 with the new kit | DSP-LPG | VOICE | unit test | done |

###### S1.6.12.3 · Listen to the new kit

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | usability | Should | M | listening test | in progress |

**Story.** As the owner, I want to hear the noise, the function generator and the rebuilt kit, before and after, so that I can say whether the kit is closer to a 606.

**Requirements.**

- **REQ-QA-016** (usability, Should, listening test): The build shall provide `noise-fg-demo.wav`, `606-kit.wav`, `606-kit-before-after.wav`, `motm-ab-drums.wav`, `motm-full.wav` and `motm-full-fx.wav`, and the owner's checklist (`notes/noise-fg.md` 7); the owner shall judge them.

**Also verifies.** REQ-QA-013.

**Acceptance criteria.**

```gherkin
Given build/listen/ after `m606.py listen`
When the owner listens
Then the owner says whether LOW rumbles without hum and HIGH hisses without whistling, whether the FG sweep is smooth, whether the CYCLE LFO is even
  And whether the kick is a punchy ~230 Hz "dmm", the snare's boxy band is gone, the hat is wider and still metallic, the cymbal less harsh
  And whether the new kit is closer to a 606 everywhere
```

**Evidence (17 Dec 2026).** The files are listed in `notes/noise-fg.md` 7. Awaiting owner (OI-30). Nobody has listened to the noise, the function generator or the rebuilt kit.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.12.3.a | Render the listening files | QA | QA | demo | done |
| T1.6.12.3.b | Listen and answer (SRS OI-30) | QA | OWNER | listening test | ready |

##### F1.6.13 · MOTM FULL is the demo

The owner pressed PLAY on a fresh project, heard the old demo groove A01, and said: "Strip all that shit out I don't like the song as a demo motm is the new demo" (17 Dec 2026). ADR 0025.

###### S1.6.13.1 · Press PLAY and hear the demo

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | usability | Must | M | scripted wasmtest | in progress |

**Story.** As a new player, I want PLAY alone to play the demo MOTM FULL, so that the first thing I hear is the piece the owner chose.

**Requirements.**

- **REQ-PLATFORM-008** (changed 17 Dec 2026, ADR 0025): see Appendix A.
- **REQ-QA-017** (compliance, Must, unit test): Tests that need busy multi-track patterns shall load them from fixture files under `tests/fixtures/`, not from the factory content; coverage of the removed demo patterns shall not shrink.

**Acceptance criteria.**

```gherkin
Given a fresh project with no saved project
Then the open pattern is A01 "MOTM", T1 is MOTM ACID, the header shows 96 BPM, and song mode is on at row 1
  And every track of A01 has a named sound that sounds within 0.5 s
  And A02 to A16 and bank B are empty, and an empty pattern chosen from A01 takes A01's sounds
When I press PLAY
Then MOTM FULL plays from row 1 (C01) and stops by itself after row 19, at about 186 s
  And the next PLAY starts it again from row 1, and STOP twice goes back to row 1
When I turn song mode off (SEQ, SONG, F1) and press PLAY
Then A01 loops at 95.9 BPM
Given the last commit before this change
Then all 29 sounds, C01 - D03 and the song render bit-identical, and the new A01 is byte for byte and sample for sample the old A04
```

**Evidence (17 Dec 2026).** `test_factory` `test_fresh_project`, `test_song_data`, `test_mf_mix` (song mode on, PLAY from row 1, PLAY after END back to row 1, STOP twice, host position and past-END silence), `test_motm` (A01 against the old A04 fixture, sample for sample); `test_voice`; the four fixtures and their round trip; `tools/test.sh` ALL PASSED, `build.sh check` and `flash-check.sh` PASSED; the mobile test ALL PASSED; the scripted host's fresh project, one PLAY: it stops by itself, the last sound above -60 dBFS at 186.0 s (`build/listen/motm-full.m4a`). Renders of all 29 sounds, the song and A01 compared with the last commit's: bit-identical. Awaiting owner (OI-39).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T1.6.13.1.a | Remove A01 "POSSUM STRUT", A02 "BACKBONE" and A03 "ACID" from `rp_factory.c`; move the MOTM loop from A04 to A01 (one slot number); song mode on | VOICE | VOICE | unit test | done |
| T1.6.13.1.b | Write the removed patterns and the old A04 to fixture files under `tests/fixtures/` with a reader and a round-trip test; move every test that used them to the fixtures | QA | INTEGRATOR | unit test | done |
| T1.6.13.1.c | Test the fresh project: PLAY, STOP, END and PLAY again, song mode off, the kit of A01, empty patterns, the host | QA | INTEGRATOR | unit test | done |
| T1.6.13.1.d | Manual, QUICKSTART, README, SUBMISSION, ADR 0025, the screenshots; the phone player's help line | DOCS | MANUAL | inspection | done |
| T1.6.13.1.e | The owner presses PLAY on a fresh project, listens to MOTM FULL and accepts it as the default (CLAUDE.md rule 3) | QA | OWNER | listening test | ready |
| T1.6.13.1.f | Move the factory content (sounds, kit, A01, MOTM FULL, the song, the defaults) out of C code into data files loaded by the project loader (CLAUDE.md rule 1; OI-40). Done 17 Dec 2026: F5.1.4, ADR 0026 | VOICE | INTEGRATOR | unit test | done |

### M2 · The Player

| | |
|---|---|
| **Goal** | Everything a keyboard player touches: the matrix router, the Easel-style keyboard, the screen, the mascot. |
| **Exit criteria** | Routes toggle from the pads; the keyboard mode works; every page draws in the house layout; FOCUS reaches every control. |
| **Status (16 Dec 2026)** | in progress. 22 of 25 stories done, 3 in progress, 0 ready, 0 deferred. 89 of 92 tasks done (recounted 18 Dec 2026 by script, after S2.4.2.5). |

#### E2.1 · Matrix router

##### F2.1.1 · Routing engine

###### S2.1.1.1 · Route any source to any destination

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want 8 sources and 8 destinations per track with an on / off switch and an amount per route, so that I can patch without cables.

**Requirements.**

- **REQ-MOD-006** (functional, Must, unit test): Each track shall have a matrix of 8 sources (ENV, MOD, RANDOM, PULSER, PRESS, KEY, SVS, PRESET) by 8 destinations (PITCH, SCAN, WIDTH, FOLD, FM, LPG, M.RATE, PAN).
- **REQ-MOD-007** (functional, Must, unit test): Each route shall be ON or OFF and have a bipolar amount of -100..+100; an OFF route contributes nothing.

**Acceptance criteria.**

```gherkin
Given route ENV -> FOLD is ON with amount +100 and FOLD is 0
When the envelope is at 1.0
Then FOLD in force is 1.0
  And when the route is OFF its contribution is exactly 0, whatever its amount
  And a route to PITCH at +100 moves the pitch by 24 semitones at full source level
  And a route to M.RATE at +100 moves the modulation rate by 4 octaves
```

**Evidence (16 Dec 2026).** `test_voice` `matrix` and `route`; `mtx_on` holds one bit per destination.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.1.1.1.a | Apply the matrix per chunk: for each ON route, dst += src x amount x depth | MOD | VOICE | unit test | done |
| T2.1.1.1.b | Clamp each destination to its legal range after modulation | MOD | VOICE | unit test | done |
| T2.1.1.1.c | Test: every source to every destination; OFF is zero; depths for PITCH and M.RATE | MOD | VOICE | unit test | done |

###### S2.1.1.2 · The envelope opens the gate only if routed

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Must | M | unit test | done |

**Story.** As a sound designer, I want the envelope to reach the gate through the matrix like every other source, so that the gate can be driven by anything, the West Coast way.

**Requirements.**

- **REQ-MOD-008** (functional, Must, unit test): The envelope shall reach the low pass gate only through the matrix route ENV -> LPG (no hard-wired path).

**Acceptance criteria.**

```gherkin
Given LPG LEVEL at 0 and the route ENV -> LPG is OFF
When a note is held with a slow envelope
Then the gate gets only the strike of the note, not the envelope
  And when ENV -> LPG is ON the gate follows the envelope
  And every factory sound that needs it has ENV -> LPG switched ON
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built as specified. Two additions by VOICE: velocity also scales the ENV -> LPG route, and when that route is ON with an attack longer than 5 ms the strike is scaled down by 5 ms / attack, so slow sounds do not start with a ping (`notes/voice.md`).

**Evidence (16 Dec 2026).** `test_voice` `route`; `test_factory`: ENV to LPG is routed on every sound.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.1.1.2.a | Build `rp_lpg_in.cv` from LPG LEVEL plus the matrix destination LPG only | MOD | VOICE | unit test | done |
| T2.1.1.2.b | Test: ENV -> LPG OFF and ON | MOD | VOICE | unit test | done |

##### F2.1.2 · MATRIX page with pads

###### S2.1.2.1 · Toggle routes with the pads

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | functional | Must | M | scripted wasmtest | done |

**Story.** As a player, I want to press a pad to switch a route on or off, so that patching is as fast as plugging a cable.

**Requirements.**

- **REQ-UI-002** (functional, Must, scripted wasmtest): On the MATRIX page the 16 pads shall toggle routes on and off; they show a movable 4 x 4 window of the 8 x 8 matrix.
- **REQ-UI-003** (functional, Must, scripted wasmtest): The MATRIX page shall show all 64 routes, their state and the pad window on the display.
- **REQ-UI-004** (functional, Must, scripted wasmtest): The amount of the selected route shall be editable with an encoder, shown as a signed number.

**Also verifies.** NFR-A11Y-001

**Acceptance criteria.**

```gherkin
Given the MATRIX page (K3) on the router tab
When I press a pad
Then the route under that pad toggles ON / OFF and its pad light and its on-screen jack change at once
  And the 16 pads show a 4 x 4 window of the 8 x 8 matrix, and the window can be moved to reach all 64 routes
  And the screen always shows the whole 8 x 8 matrix with the window marked
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built: tabs ROUTER, SOURCES, SVS. A pad tap toggles a route (a new route starts at +50); holding a pad and turning encoder 3 sets its amount. Encoder 4 and F1 - F4 move the window. An ON jack is solid with a pin, an OFF jack a ring; a bar shows sign and size of the amount. 324 native checks of the page logic pass (`notes/ui-seq.md`).

**Evidence (16 Dec 2026).** `uiseq-tour.json` and `test_uiseq` (537 checks): pad toggles, lamps and the 4x4 window.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.1.2.1.a | Draw the 8 x 8 grid with `rpw_jack`, row and column names, and the window frame | UI | UI-SEQ | scripted wasmtest | done |
| T2.1.2.1.b | Pad handler: toggle `mtx_on` bit, mark dirty; pad lights for the window | UI | UI-SEQ | scripted wasmtest | done |
| T2.1.2.1.c | Move the window (soft keys or A / B) and show its position | UI | UI-SEQ | scripted wasmtest | done |
| T2.1.2.1.d | Edit the selected route's amount on an encoder with `vibe_led_ring` | UI | UI-SEQ | scripted wasmtest | done |
| T2.1.2.1.e | Sources tab: the four values for envelope, pulser, random and SVS parameters | UI | UI-SEQ | scripted wasmtest | done |

##### F2.1.3 · Matrix without pads

###### S2.1.3.1 · Patch on the VIBE Box

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | M | scripted wasmtest | done |

**Story.** As a Box player (no pads, no keys), I want to select and toggle any route with encoders and buttons, so that I can patch on hardware that has no pads.

**Requirements.**

- **REQ-UI-005** (accessibility, Must, scripted wasmtest): Every route shall be selectable and toggleable without pads: with encoders and buttons, with FOCUS, and by touch.

**Also verifies.** NFR-A11Y-004, NFR-A11Y-005

**Acceptance criteria.**

```gherkin
Given the MATRIX page and no pad events at all
When I move a cursor over the grid with two encoders and press a button
Then the route under the cursor toggles
  And every route is also reachable with FOCUS (DATA to walk, DATA push to toggle)
  And on the touch screen a first tap on a jack moves the cursor and a second tap on the same jack toggles it
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built: encoder 1 or A = source, encoder 2 or B = destination, encoder 3 = amount (leaving 0 plugs the route, returning to 0 unplugs it), DATA push = toggle, tap a jack = toggle. The cursor always stays inside the pad window (`notes/ui-seq.md`).

**Changed 16 Dec 2026.** ENTER is gone (the VIBE Box has none). The two-tap jack stops a slip from changing the patch (review finding R15).

**Evidence (16 Dec 2026).** `nopads.json`, `box-locks.json` and `test_uiseq`: the cursor and DATA push toggle a route; a jack toggles with two taps by touch.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.1.3.1.a | Cursor: source on one encoder, destination on another, toggle on DATA push | UI | UI-SEQ | scripted wasmtest | done |
| T2.1.3.1.b | Register the grid with `vf_*` so FOCUS can reach it (window by window if over 64 controls) | UI | UI-SEQ | scripted wasmtest | done |
| T2.1.3.1.c | Touch: `VIBE_TOUCH_DOWN` on a jack toggles it | UI | UI-SEQ | scripted wasmtest | done |

#### E2.2 · Easel keyboard mode

##### F2.2.1 · Arpeggiator

###### S2.2.1.1 · Arpeggiate held notes

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| KEYS | functional | Must | M | unit test | done |

**Story.** As a keyboard player, I want an arpeggiator with modes, rate, octaves and gate length, so that held chords become patterns, as on the Easel keyboard.

**Requirements.**

- **REQ-KEYS-001** (functional, Must, unit test): The keyboard shall have an arpeggiator with 5 modes, 8 rates (1/4 - 1/64 including triplets), 1 - 4 octaves and a gate length of 5 - 100 %.

**Also verifies.** NFR-RT-004

**Acceptance criteria.**

```gherkin
Given ARP is on, mode UP, rate 1/16, 1 octave, at 120 BPM
When I hold C, E and G
Then the track plays C, E, G, C ... one note every 125 ms, within one sample of the ideal time
  And the modes UP, DOWN, UP-DOWN, RANDOM and AS PLAYED give their orders
  And octaves 1 - 4 extend the order upwards
  And ARP GATE sets the note length from 5 % to 100 % of the step
```

**Evidence (16 Dec 2026).** `test_keys` `arp_orders`, `arp_timing`, `arp_tempo`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.2.1.1.a | Keep the held-note list and build the order for each mode | KEYS | VOICE | unit test | done |
| T2.2.1.1.b | Clock the arpeggiator sample-accurately from `rp_keys_run` | KEYS | VOICE | unit test | done |
| T2.2.1.1.c | Test: order per mode; timing at 120 BPM; octaves; gate length | KEYS | VOICE | unit test | done |

##### F2.2.2 · Hold, octave, transpose, portamento

###### S2.2.2.1 · Play it like an Easel keyboard

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| KEYS | functional | Must | M | unit test | done |

**Story.** As a keyboard player, I want hold, octave, transpose, portamento and legato, so that the 25 keys cover the range and feel of the Easel keyboard.

**Requirements.**

- **REQ-KEYS-002** (functional, Must, unit test): The keyboard shall have hold (latch), octave (-4..+4), transpose (-12..+12), portamento (0 - 2 s) and legato.

**Acceptance criteria.**

```gherkin
Given HOLD is on
When I release all keys
Then the last notes keep sounding (or keep arpeggiating) until I play new ones or switch HOLD off
  And OCT - / + moves the keys by octaves within -4..+4 and TRANSPOSE by semitones within -12..+12
  And PORTA glides the pitch in 0 - 2 s
  And with LEGATO on, overlapping notes glide without a new strike
```

**Evidence (16 Dec 2026).** `test_keys` `hold`, `mono`; `test_voice` `porta`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.2.2.1.a | Implement hold / latch for plain notes and for the arpeggiator | KEYS | VOICE | unit test | done |
| T2.2.2.1.b | Implement octave and transpose; ALL-OFF on change so no note hangs | KEYS | VOICE | unit test | done |
| T2.2.2.1.c | Implement portamento and legato in the voice | KEYS | VOICE | unit test | done |
| T2.2.2.1.d | Test: no hanging notes after any combination of hold, octave change and all-off | KEYS | VOICE | unit test | done |

##### F2.2.3 · Preset voltages

###### S2.2.3.1 · Jump between four preset voltages

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| KEYS | functional | Must | L | unit test | done |

**Story.** As a keyboard player, I want four preset voltages I can select while playing, so that I can switch a routed parameter between four settings, as with the Easel's preset pads.

**Requirements.**

- **REQ-KEYS-003** (functional, Must, unit test): The keyboard shall offer four preset voltages per track, selectable while playing, as matrix source PRESET.

**Also verifies.** NFR-A11Y-001

**Acceptance criteria.**

```gherkin
Given PRESET -> FOLD is ON and the four preset voltages are 0, 85, 170 and 255
When I select preset 3
Then the PRESET source is 170 / 255 and FOLD moves by that amount
  And the selected preset is shown on the KEYS page by number and position, not by colour alone
```

**Evidence (16 Dec 2026).** `test_keys` `switches` (preset voltages).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.2.3.1.a | Implement `rp_voice_preset` and the PRESET source | KEYS | VOICE | unit test | done |
| T2.2.3.1.b | KEYS page: select and edit the four voltages | KEYS | UI-CORE | scripted wasmtest | done |

##### F2.2.4 · Pressure

###### S2.2.4.1 · Lean into a note

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| KEYS | functional | Should | L | unit test | done |

**Story.** As a keyboard player, I want pressure as a modulation source, so that I can open the gate or the folder by pressing harder, as on the Easel's touch plates.

**Requirements.**

- **REQ-KEYS-004** (functional, Should, unit test): Pressure (aftertouch, mod wheel or expression) shall be matrix source PRESSURE, smoothed.
- **REQ-KEYS-005** (functional, Should, unit test): The key's pitch shall be matrix source KEY (0 = middle C, 1 = +4 octaves).

**Acceptance criteria.**

```gherkin
Given PRESS -> LPG is ON
When aftertouch, the mod wheel or an expression controller rises from 0 to 1
Then the PRESSURE source rises from 0 to 1 smoothly (no zipper noise)
  And the gate opens further
```

**Evidence (16 Dec 2026).** `test_keys` and `test_voice`: pressure reaches the voice; pressure and bend are coalesced in the ring (ADR 0017).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.2.4.1.a | Map `VIBE_EV_MIDI` aftertouch / CC1 / CC11 to `RP_CMD_PRESSURE` in `main.c` | KEYS | PLATFORM | scripted wasmtest | done |
| T2.2.4.1.b | Smooth pressure in the voice; expose KEY and PRESSURE as sources | KEYS | VOICE | unit test | done |

##### F2.2.5 · KEYS page

###### S2.2.5.1 · Set up the keyboard on one page

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Must | L | scripted wasmtest | done |

**Story.** As a keyboard player, I want one page for arpeggiator, hold, octave, transpose, portamento and presets, so that I do not hunt through menus while playing.

**Requirements.**

- **REQ-UI-006** (functional, Must, scripted wasmtest): A KEYS page (K4) shall give access to every keyboard setting.

**Also verifies.** NFR-A11Y-004, NFR-A11Y-006

**Acceptance criteria.**

```gherkin
Given the KEYS page (K4)
When it opens
Then the four values and the six soft keys show the keyboard settings with captions
  And every setting is reachable with FOCUS
  And HOME shows what each control does on this page
```

**Evidence (16 Dec 2026).** `ui-tour.json` shows the KEYS page; `RP.keys.midi_mode` and `motion` are stored (`test_store`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.2.5.1.a | Draw the KEYS page with tabs ARP, KEYBOARD and PRESETS | UI | UI-CORE | scripted wasmtest | done |
| T2.2.5.1.b | Send `RP_CMD_KEYS_RESET` when a change needs the arpeggiator restarted | UI | UI-CORE | scripted wasmtest | done |

#### E2.3 · UI core and look

##### F2.3.1 · House layout and pages

###### S2.3.1.1 · Find my way on every page

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Must | M | scripted wasmtest | done |

**Story.** As a player, I want every page to share one layout: header, tabs, body, four values, six soft keys, so that I learn the instrument once.

**Requirements.**

- **REQ-UI-007** (functional, Must, scripted wasmtest): The UI shall have seven pages in the house layout: PLAY (start page, RETURN), SOUND (K1), GATE (K2), MATRIX (K3), KEYS (K4), FX (K5), SEQ (K6).
- **REQ-UI-008** (usability, Must, scripted wasmtest): Encoder A shall choose the track, B the sound, DATA the pattern, on every page.
- **REQ-UI-009** (usability, Must, scripted wasmtest): The PLAY page shall show the sound's name in large type and the four values of encoders 1 - 4.

**Also verifies.** NFR-A11Y-006

**Acceptance criteria.**

```gherkin
Given any of the 7 pages (PLAY, SOUND, GATE, MATRIX, KEYS, FX, SEQ)
When it is drawn
Then the header is at y 0 - 39, the tabs at y 41 - 67, the legend strip at y 200 - 215, the four values at y 217 - 278 in four 115 px columns and the soft keys at y 282 - 319
  And encoders 1 - 4 edit the four values left to right
  And F1 - F6 always have a caption of at most 7 characters, or a dash when the key does nothing
  And RETURN opens PLAY, K1 - K6 open SOUND, GATE, MATRIX, KEYS, FX, SEQ
```

**Changed 16 Dec 2026.** The legend strip (S2.3.4.3) took y 200 - 215 and pushed the value cells down (`RPL_LEG_Y`, `RPL_VAL_Y` 217, `RPL_VAL_H` 62).

**Evidence (16 Dec 2026).** `ui-tour.json`: 30 screenshots of every page. Layout constants in `rp_ui.h` after the legend strip was added (S2.3.4.3).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.1.1.a | Write the UI core: page table, global keys (K1 - K6, RETURN, SHIFT, A, B, DATA), header, tab row | UI | UI-CORE | scripted wasmtest | done |
| T2.3.1.1.b | Write `rpw_value`, `rpw_param`, `rpw_fx`, `rpw_softkeys`, `rpui_param_turn` | UI | UI-CORE | scripted wasmtest | done |
| T2.3.1.1.c | Write the PLAY page: sound name, track strip, harmonics, glow, mascot | UI | UI-CORE | scripted wasmtest | done |
| T2.3.1.1.d | Write the SOUND page (tabs for oscillator, scan, timbre, modulation oscillator) | UI | UI-CORE | scripted wasmtest | done |
| T2.3.1.1.e | Write the GATE page (low pass gate and envelope) | UI | UI-CORE | scripted wasmtest | done |

##### F2.3.2 · Buchla-style look

###### S2.3.2.1 · It looks like a red panel

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Must | L | demo | done |

**Story.** As a owner, I want the screen to look like a silk-screened Buchla-style panel in Buchla colours, so that the instrument has the visual identity I asked for.

**Requirements.**

- **REQ-UI-010** (usability, Must, demo): The screen shall be styled as a Buchla-inspired panel: red panel, cream silk-screen lettering, colour-coded slider caps and banana jacks.

**Also verifies.** NFR-A11Y-001, NFR-A11Y-002

**Acceptance criteria.**

```gherkin
Given any page
When it is drawn
Then it uses the deep-red panel, cream lettering and thin cream rules of the `RPC_*` palette, flat, with no gradients
  And slider caps and jacks use the blue / red / orange / yellow / green / violet / white coding
  And each track has its own cap colour and also its number
  And the owner approves the look from screenshots (OI-03)
```

**Evidence (16 Dec 2026).** Screenshots in `build/out/fix1` and `build/out/fix2` and the `ui-tour.json` set. Owner approval of the look is pending (OI-03).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.2.1.a | Write `rpw_panel`, `rpw_slider`, `rpw_led`, `rpw_jack`, `rpw_meter` | UI | UI-CORE | scripted wasmtest | done |
| T2.3.2.1.b | Define `RPC_TRACK[]` and use number plus colour for tracks | UI | UI-CORE | inspection | done |
| T2.3.2.1.c | Take one screenshot per page for the owner's approval | UI | INTEGRATOR | scripted wasmtest | done |

##### F2.3.3 · FOCUS, HOME and touch

###### S2.3.3.1 · Reach everything with one knob and one button

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | H | scripted wasmtest | done |

**Story.** As a player with limited dexterity, or with a small controller, I want every control on the display reachable with DATA and one button, so that I can use the whole instrument without chords of keys or fast gestures.

**Requirements.**

- **REQ-UI-011** (accessibility, Must, scripted wasmtest): Every control shown on the display shall be registered with FOCUS (`vf_*`) on every page; FOCUS also reaches the header and the tabs.

**Also verifies.** NFR-A11Y-004, NFR-A11Y-005

**Acceptance criteria.**

```gherkin
Given any page
When I enter FOCUS and turn DATA
Then a frame walks over every control drawn on the page, in reading order
  And DATA push acts on the framed control (FOCUS starts when DATA is held for 0.6 s; the VIBE Box has no ENTER)
  And FOCUS also reaches the header, the tabs and every item of the page
  And nothing on the page is reachable only by pad, key, touch or a SHIFT combination
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** On UI-CORE's private build `vibe-check` PASSED with HOME, touch (tab row answers) and encoder rings (4) reported; soft key F4 STRIKE plays the selected track so a device without pads or keys can always make a sound (`notes/ui-core.md`).

**Changed 16 Dec 2026.** FOCUS reaches the header and the tabs too (review finding R03), and entry is by DATA held, not ENTER.

**Evidence (16 Dec 2026).** `ui-tour.json` walks FOCUS over every page; `nopads.json` reaches edits without pads; review findings R01 - R24 are fixed (`notes/ui-fixes.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.3.1.a | Call `vf_begin` / `vf_end` in the core; widgets marked (F) register themselves | UI | UI-CORE | scripted wasmtest | done |
| T2.3.3.1.b | Choose `VF_ON_HOLD` (DATA selects the pattern) and document the gesture on the HOME overview | UI | UI-CORE | scripted wasmtest | done |
| T2.3.3.1.c | Confirm FOCUS can be entered on the VIBE Box, which has no ENTER: the SDK source accepts DATA held for 0.6 s | UI | DOCS | inspection | done |
| T2.3.3.1.d | Script: walk FOCUS over every page and screenshot the frame | UI | INTEGRATOR | scripted wasmtest | done |

###### S2.3.3.2 · Ask the instrument what the controls do

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Must | L | vibe-check | in progress |

**Story.** As a new player, I want HOME to show what every key, knob and pad does on this page, so that I do not need the manual open to play.

**Requirements.**

- **REQ-UI-012** (compliance, Must, vibe-check): HOME tapped shall show the controls of the open page (`vg_controls`); HOME again or RETURN closes it.

**Also verifies.** NFR-A11Y-008

**Acceptance criteria.**

```gherkin
Given any page
When I tap HOME
Then an overview lists each control and its job on this page
  And HOME again or RETURN closes it
  And the firmware never opens the host's library itself
```

**Evidence (16 Dec 2026).** Every page has help rows (HOME screenshots in `ui-tour.json`). The manual agent compared them with the captions and found mismatches, for example HOME on MATRIX SOURCES says PULSE RATE where the screen says `P.RATE` (`notes/manual.md` item 6). Fixing them is T2.3.3.2.b.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.3.2.a | Give every page its `help` rows; draw them with `vg_controls` | UI | UI-CORE | scripted wasmtest | done |
| T2.3.3.2.b | Review the help rows for plain words and the same terms as the manual | UI | MANUAL | inspection | in progress |

###### S2.3.3.3 · Tap and drag on the screen

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Should | L | vibe-check | done |

**Story.** As a Box or plugin player, I want tabs, tracks, steps and values to answer touch, so that the touch screen does what I expect.

**Requirements.**

- **REQ-UI-013** (usability, Should, vibe-check): Tabs, track selectors, steps and matrix jacks shall answer a tap; value columns a drag; encoder positions are reported with `vibe_led_ring`.

**Acceptance criteria.**

```gherkin
Given the firmware runs in a host with touch
When I tap a tab in the tab row
Then that tab opens
  And a drag in a value column turns that value
  And `vibe_led_ring` reports each shown value every frame
  And everything touch does can also be done with the controls
```

**Evidence (16 Dec 2026).** `ui-tour.json` and `test_uiseq`: tap and drag on sliders, jacks, tabs and soft keys.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.3.3.a | Tab-row hit test (`rpw_tabs_hit_test`) on `VIBE_TOUCH_DOWN` | UI | UI-CORE | scripted wasmtest | done |
| T2.3.3.3.b | `vf_clicks(1)` and `vibe_led_ring` for the four values | UI | UI-CORE | vibe-check | done |

###### S2.3.3.4 · Play notes on the touch screen

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Should | L | scripted wasmtest | done |

**Story.** As a Box player with no keys, I want to play pitches on the screen, so that I can use the instrument without a keyboard.

**Requirements.**

- **REQ-UI-028** (accessibility, Should, scripted wasmtest): The KEYS page shall show a touch keyboard whose plates play notes and whose preset plates and chips respond to touch.

**Also verifies.** NFR-A11Y-005

**Acceptance criteria.**

```gherkin
Given the KEYS page on a device with no keys
When I tap a plate
Then the note plays and stops on release
  And the preset plates and the three chips respond to a tap
```

**Evidence (16 Dec 2026).** `notes/ui-fixes.md` finding R10 FIXED; `tests/scripts/nopads.json` covers the touch keyboard.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.3.4.a | Add the `VIBE_EV_TOUCH` branch to the KEYS page | UI-CORE | UI-CORE | scripted wasmtest | done |
| T2.3.3.4.b | Cover it in `nopads.json` | UI-CORE | UI-CORE | scripted wasmtest | done |

##### F2.3.4 · Readable, calm screen

###### S2.3.4.1 · Read the screen without strain

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | M | inspection | done |

**Story.** As a neurodivergent player, I want a calm, high-contrast screen that never relies on colour or flashing, so that I can use the instrument without sensory overload or guesswork.

**Requirements.**

- **REQ-UI-014** (accessibility, Must, inspection): State shall never be shown by colour alone; a second cue (shape, text, position or brightness) is always present.
- **REQ-UI-015** (accessibility, Must, inspection): Lettering shall keep a contrast ratio of at least 4.5 : 1; `RPC_DIM` shall not be used for lettering on the red panel colours.
- **REQ-UI-016** (accessibility, Must, inspection): No element shall blink faster than 2 Hz; blinking is limited to small cells.

**Also verifies.** NFR-A11Y-001, NFR-A11Y-002, NFR-A11Y-003, NFR-A11Y-009

**Acceptance criteria.**

```gherkin
Given any page in any state
When I look at it in greyscale
Then every state (on / off, selected, muted, locked, playing) can still be told apart by shape, text, position or brightness
  And all lettering has a contrast ratio of at least 4.5 : 1 against its ground
  And nothing blinks faster than 2 Hz and no blinking area is larger than one cell
  And a toast is never the only place a piece of information appears
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** UI-CORE reports: colour always paired with a shape or text; lettering only cream on red / black or black on cream; the only blink is the cued pattern at 1.25 Hz in a 40 px field; nothing moves in silence (`notes/ui-core.md`). Not yet audited on the SEQ and MATRIX pages.

**Evidence (16 Dec 2026).** One blink helper at 1.25 Hz; `tests/a11y/flash-check.sh` PASSED; contrast table in `notes/ui-fixes.md` (section 8.2); `RPC_BLACK` is 0x000000.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.4.1.a | Derive every blink from one shared helper (`rpui_blink`, 1.25 Hz, from audio time) | UI | UI-CORE | inspection | done |
| T2.3.4.1.b | Audit every page in greyscale screenshots against the accessibility checklist | UI | INTEGRATOR | inspection | done |
| T2.3.4.1.c | Check lettering / ground pairs against the contrast table in `notes/docs.md` | UI | INTEGRATOR | inspection | done |

###### S2.3.4.2 · Choose full or calm motion

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | M | scripted wasmtest | done |

**Story.** As a player who finds motion tiring, I want to switch the animation to a calm still pose, so that the screen does not move without my wish.

**Requirements.**

- **REQ-UI-025** (accessibility, Must, scripted wasmtest): The PLAY page shall have a MOTION switch (F3): FULL or CALM. A shared time-based smoother (attack 180 ms, release 350 ms, reversal at most every 300 ms) drives the mascot and the lamp; CALM shows a still pose; the choice is stored (`RP.keys.motion`).

**Also verifies.** NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the PLAY page
When I press F3
Then MOTION toggles between FULL and CALM and a CALM tag shows on the page
  And in CALM the mascot and the lamp hold a still pose
  And in FULL they follow the sound through the smoother and flash at most twice in one second
  And after a restart the choice is as I left it
```

**Evidence (16 Dec 2026).** `tests/a11y/flash-check.sh` PASSED (FULL within limits, CALM 0). `rp_store.c` writes `motion` as the 12th keys byte, but `test_store.c` has no check for it (T2.3.4.2.c). Closes OI-07. ADR 0018.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.4.2.a | `rpui_calm`, `rpui_lamp`, `rpui_glow` in `rp_ui.c`; `RP.keys.motion` | UI-CORE | UI-CORE | inspection | done |
| T2.3.4.2.b | F3 MOTION on PLAY; run the flash check in both modes | UI-CORE | INTEGRATOR | scripted wasmtest | done |
| T2.3.4.2.c | Test: `test_store` round trip of `motion` | PLATFORM | PLATFORM | unit test | done |

###### S2.3.4.3 · A legend strip tells me what I touch

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Should | L | scripted wasmtest | done |

**Story.** As a player, I want one line that names the control I touch and shows its value, so that I do not have to guess what an encoder does.

**Requirements.**

- **REQ-UI-026** (usability, Should, scripted wasmtest): A legend strip (y 200 - 215) shall show the key legend, the name and value of the control in use, toasts for 2.2 s and chips for lasting state (OCT, FILL, LOCKS FULL, FOLLOW, MIDI mode). A toast is never the only place a fact appears.

**Also verifies.** NFR-A11Y-009

**Acceptance criteria.**

```gherkin
Given any page
When I turn an encoder
Then the legend strip shows the name and the value
  And a toast stays 2.2 s and covers the strip only, never the header
  And a soft key with no function shows a dash
```

**Evidence (16 Dec 2026).** `ui-tour.json` screenshots; `notes/ui-fixes.md` findings R06 and R09 FIXED; layout constants `RPL_LEG_Y`, `RPL_VAL_Y` 217, `RPL_VAL_H` 62 in `rp_ui.h`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.4.3.a | Add the legend strip, chips and the new value-cell layout (values y 217 - 278) | UI-CORE | UI-CORE | scripted wasmtest | done |
| T2.3.4.3.b | Draw the lasting state of every toast as a chip | UI-SEQ | UI-SEQ | scripted wasmtest | done |

###### S2.3.4.4 · Latch SHIFT

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | L | scripted wasmtest | done |

**Story.** As a player who cannot hold two buttons, I want SHIFT to latch, so that I can use every SHIFT function one control at a time.

**Requirements.**

- **REQ-UI-027** (accessibility, Must, scripted wasmtest): SHIFT shall latch until it is used or pressed again; a chip shows that it is on.

**Also verifies.** NFR-A11Y-011

**Acceptance criteria.**

```gherkin
Given any page
When I press SHIFT once and then another control
Then the SHIFT function runs and the latch releases
  And a chip shows SHIFT while it is latched
```

**Evidence (16 Dec 2026).** `tests/scripts/nopads.json` covers the SHIFT latch; `notes/ui-fixes.md` finding R04 FIXED.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.3.4.4.a | Latch and chip in the core | UI-CORE | UI-CORE | scripted wasmtest | done |
| T2.3.4.4.b | Cover it in `nopads.json` | UI-CORE | UI-CORE | scripted wasmtest | done |

#### E2.4 · Mascot

##### F2.4.1 · The opossum

###### S2.4.1.1 · Meet the opossum

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | usability | Must | M | demo | in progress |

**Story.** As a owner, I want a mascot in the spirit of the Buchla mascot, as an opossum with its mouth wide open, so that the instrument has a face and a sense of humour.

**Requirements.**

- **REQ-ART-001** (functional, Must, demo): The mascot shall be an original opossum with its mouth wide open, drawn on the PLAY page and driven by the sound level.
- **REQ-ART-002** (accessibility, Should, inspection): The mascot's animation shall be calm (no flashing) and shall be switchable to a still pose (MOTION CALM, REQ-UI-025).

**Also verifies.** NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the PLAY page
When the instrument is silent
Then the opossum is drawn in its idle pose
  And when the sound level rises its mouth opens wider (mood 0..1)
  And its motion is smooth and slow: it does not flash, and it changes no faster than 2 Hz in its large shapes
  And MOTION CALM (PLAY, F3) holds a still pose (S2.3.4.2)
  And it is original artwork, not a copy of any product's artwork
  And the owner approves the likeness (OI-03)
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Drawn: an original front-on opossum, flat fills, 39 - 60 drawing calls, about 0.2 ms at 130 px. Mood is clamped 0..1 and continuous; nothing pops. Stateless: no blink or idle animation. Native test passes (`notes/art.md`).

**Changed 16 Dec 2026.** The still pose now exists: MOTION CALM. This closes OI-07 and the contract gap.

**Changed 18 Dec 2026.** The front-on cartoon of T2.4.1.1.a is replaced, at the owner's request, by a true-to-life, gritty opossum drawn as data (F2.4.2, ADR 0027). The requirements and criteria of this story still hold for it.

**Evidence (16 Dec 2026).** `test_art`, `art-sheet.json`, `art-bench.json` (1.3 % cpu, 1.49 ms draw); MOTION CALM gives a still pose (flash-check CALM: 0). Owner approval of the likeness is pending (OI-03).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.4.1.1.a | Draw the opossum with `vg_*` primitives in `rp_mascot.c` (idle to shrieking, heights 24 - 130 px). Replaced 18 Dec 2026 by F2.4.2 | ART | ART | scripted wasmtest | done |
| T2.4.1.1.b | Drive `mood` from the output peak with slow smoothing | ART | UI-CORE | scripted wasmtest | done |
| T2.4.1.1.c | Add a still-mascot option: MOTION CALM on PLAY F3 (`RP.keys.motion`) | ART | INTEGRATOR | inspection | done |
| T2.4.1.1.d | Owner approval of the mascot from a screenshot | ART | OWNER | demo | ready |

##### F2.4.2 · The opossum, true to life

The owner, 18 Dec 2026: "The mascot should look more true to life and gritty." With it came a photograph of a hissing
Virginia opossum as a reference for anatomy, pose and mood only: its owner is unknown, so nothing is taken from it
(ADR 0027).

###### S2.4.2.1 · A real opossum, hissing, in rough ink

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | usability | Must | M | demo | done |

**Story.** As the owner, I want the mascot to read as a real Virginia opossum, drawn rough and gritty, so that the instrument's face has the bite of the animal and not the softness of a cartoon.

**Requirements.**

- **REQ-ART-004** (usability, Must, demo): The mascot shall be a true-to-life drawing of a Virginia opossum in three-quarter view with its mouth open in a hiss: long pointed snout, pink nose, white face with wiry grey guard hairs, small dark eyes, black leathery ears with pale tips, rows of small sharp teeth with longer canines. It shall look gritty (ink, hatching, grain; a limited palette; no smooth gradients) and be authored separately at the two sizes the UI uses (32 and 88 px) and drawn large in the icon.
- **REQ-ART-006** (accessibility, Must, scripted wasmtest): At no mood shall the mascot cover text beside it: on the PLAY panel the LPG mode label (`art.py check`: a keep-out zone); its silhouette shall read on RPC_PANEL and on RPC_BG.

**Also verifies.** REQ-ART-001, REQ-ART-002, REQ-ART-003, NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the PLAY page and the header, at mood 0, 0.5 and 1, on the red panel and the dark ground
When the owner looks at art/preview/mascot-sweep.png, mascot-in-ui.png, icon-240.png and before-after.png
Then the mascot reads as a real opossum, hissing, gritty, at 32 px, at 88 px and in the icon
  And mood 0 is a low hiss with the mouth nearly closed and mood 1 the full gape, through 10 (32 px) and 16 (88 px) frames
  And the flash check passes in MOTION FULL and CALM
  And no frame draws over the LPG mode label
  And the owner accepts it (OI-43)
```

**Evidence (18 Dec 2026).** `art/preview/` (sweep, in the UI, icon, before and after); `art.py check` (the mouth opens monotonically; the keep-out holds in every frame); `sh tests/a11y/flash-check.sh` PASSED; 41 manual screenshots and the phone shots regenerated. Accepted by the owner on 18 Dec 2026 (OI-43 closed), who then asked for the changes of S2.4.2.3.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.4.2.1.a | Draw the 88 px opossum as data (`data/art/possum/possum-88.txt`): three-quarter view, jaw on a hinge, wiry fur, hard light | ART | ART | demo | done |
| T2.4.2.1.b | Draw the 32 px opossum as its own drawing (`possum-32.txt`) | ART | ART | demo | done |
| T2.4.2.1.c | Redraw `icon.png` from the same drawing (`icon.txt`: the setting and the lettering as data) | ART | ART | inspection | done |
| T2.4.2.1.d | Keep the LPG mode label clear (keep-out in `art.txt`, the jaw shortened); move the flash check's mouth boxes onto the new gape | ART | ART | scripted wasmtest | done |
| T2.4.2.1.e | Regenerate the manual's screenshots and the phone player's shots and copy of the firmware | ART | ART | scripted wasmtest | done |
| T2.4.2.1.f | The owner looks at `art/preview/` and accepts the new mascot, or names changes (accepted 18 Dec 2026, OI-43) | ART | OWNER | demo | done |

###### S2.4.2.2 · The mascot is data

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | maintainability | Must | M | unit test | done |

**Story.** As the owner, I want the mascot's drawing to live in data, not in C, so that the rule "no hardcoded content" holds for the art too (`CLAUDE.md` rule 1).

**Requirements.**

- **REQ-ART-005** (maintainability, Must, unit test): The mascot shall be authored in text files under `data/art/`, rasterised at build time by a standard-library Python tool into a generated table (`build/gen/rp_art_data.c`, never committed), and drawn by a blitter that holds no shape, colour or size of any picture; a guard in the test gate shall fail when art comes back into C.

**Also verifies.** NFR-MAINT-001, NFR-MAINT-003, REQ-PLATFORM-024

**Acceptance criteria.**

```gherkin
Given a clean checkout with Zig and Python 3 only
When tools/build.sh runs
Then build/gen/rp_art_data.c is made from data/art/possum and built in
  And rp_mascot.c draws no shape and holds no colour or coordinate (tools/art/guard.sh)
  And the native test of the blitter uses tests/fixtures/art, and only test_art_shipped reads the shipped pictures
  And icon.png holds exactly the pixels the data gives (art.py check)
```

**Evidence (18 Dec 2026).** `sh tools/test.sh`: `test_art`, `test_art_shipped`, the art guard; a build from an empty `build/gen`; ADR 0027.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.4.2.2.a | `tools/art/art.py`: the drawing language, a supersampled scanline rasteriser, the 4-bit run packer, the icon, `check`, `preview` | ART | ART | unit test | done |
| T2.4.2.2.b | `rp_art.h` (the packed format) and `rp_mascot.c` as a generic blitter into the framebuffer `vibe_on_draw` receives | ART | ART | unit test | done |
| T2.4.2.2.c | The art guard (`tools/art/guard.sh`) in `tools/test.sh`; CI builds the pictures | ART | ART | unit test | done |
| T2.4.2.2.d | Tests: the blitter on `tests/fixtures/art`; the shipped pictures in their box; the art bench at 32 and 88 px | ART | ART | unit test | done |
| T2.4.2.2.e | ADR 0027, `notes/art.md`, `docs/CONTENT.md` | ART | ART | inspection | done |

###### S2.4.2.3 · Seen from above, the mouth in pale flesh

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | usability | Must | M | demo | done |

**Story.** As the owner, I want the opossum seen from a raised, isometric point of view and its open mouth drawn as the pale flesh it is, without the dark red patch, so that the mascot looks like the animal and has depth.

The owner, 18 Dec 2026, after accepting the first drawing: "Can we remove the dark red patch behind the mascots mouth and switch to isometric point of view." Our reading (ADR 0027, addendum): the patch is the dark maw-red that filled the open mouth (and, in the icon, showed as an edge on the cheek); the point of view is a raised three-quarter camera as in isometric game art, about 30 degrees above the horizon and turned about 45 degrees, still drawn as a real animal in rough ink and not as a tiled sprite.

**Requirements.**

- **REQ-ART-007** (usability, Must, demo): The mascot shall be seen from a raised three-quarter camera (isometric: about 30 degrees above the horizon, turned about 45 degrees): the top of the skull and the snout seen from above, the snout to the lower left, both ears and both eyes visible, the lower jaw dropping toward the lower left with the tongue and the lower teeth seen in it. The open mouth shall be pale flesh pink (palate and gums light, the tongue a little deeper, shading in a mid pink and ink), with no dark mass, and shall still read as open at 32 px on RPC_PANEL and RPC_BG.

**Also verifies.** REQ-ART-001, REQ-ART-002, REQ-ART-004, REQ-ART-006, NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the PLAY page and the header, at mood 0, 0.5 and 1, on the red panel and the dark ground
When the owner looks at art/preview/mascot-sweep.png, mascot-in-ui.png, icon-240.png and before-after.png
Then the opossum is seen from above, its snout to the lower left, both ears and both eyes visible
  And the open mouth is pale pink with rows of teeth, and no dark red patch, at 32 px, at 88 px and in the icon
  And the jaw opens smoothly and monotonically through 10 (32 px) and 16 (88 px) frames
  And the flash check passes in MOTION FULL and CALM, and no frame draws over the LPG mode label
  And the owner accepts it (OI-44)
```

**Evidence (18 Dec 2026).** `art/preview/` (made by `art/build-preview.sh` and `art/previews.py`); `art.py check` (the mouth opens monotonically; the keep-out holds in every frame); `sh tests/a11y/flash-check.sh` PASSED with the mouth boxes moved onto the new gape; 41 manual screenshots and the phone shots regenerated. The owner looked at it on 18 Dec 2026 and named changes, which S2.4.2.4 carries; this story is done as a step, and acceptance of the drawing moves to S2.4.2.4 (OI-44).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.4.2.3.a | Redraw the 88 px opossum from above (`possum-88.txt`): the lit top of the skull, the near side in shade, both eyes and ears, the jaw dropping down-left, the mouth in pale flesh | ART | ART | demo | done |
| T2.4.2.3.b | Redraw the 32 px opossum the same way (`possum-32.txt`) | ART | ART | demo | done |
| T2.4.2.3.c | Redraw the icon from the new drawing; even stroke weight for the lettering (`icon.txt`) | ART | ART | inspection | done |
| T2.4.2.3.d | The palette loses the dark maw-red and gains three flesh pinks (`art.txt`); `art.py` gains a `teeth` instruction (a row of teeth along a gum line) | ART | ART | unit test | done |
| T2.4.2.3.e | Move the flash check's mouth boxes onto the new gape; keep the LPG label clear | ART | ART | scripted wasmtest | done |
| T2.4.2.3.f | Regenerate the manual's screenshots, the phone player's shots and copy of the firmware; commit the preview script (`art/previews.py`) | ART | ART | scripted wasmtest | done |
| T2.4.2.3.g | The owner looks at `art/preview/` and accepts the second drawing, or names changes. Done 18 Dec 2026: changes named (S2.4.2.4) | ART | OWNER | demo | done |

###### S2.4.2.4 · Clearly from above, nothing behind the open mouth

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | usability | Must | M | demo | done |

**Story.** As the owner, I want the camera unmistakably above the opossum and the open mouth see-through, so that I look into the mouth, onto the tongue and the teeth, and the panel shows between the jaws instead of a coloured patch.

The owner, 18 Dec 2026, after seeing the second drawing: "Push it further and make it so there's no background where the mouth opens I want to see inside the mouth if you can't do no background then match the red". Our reading (ADR 0027, second addendum): *push it further* is the view: the camera about 40 degrees above the horizon and turned 45 degrees, the top of the skull the largest shape; *no background where the mouth opens* is that the space between the jaws is not filled at all (transparent pixels, so the red panel or the dark ground shows), and the inside of the mouth is drawn on the jaws themselves; the fallback, the panel's red as a fill, was not needed.

**Requirements.**

- **REQ-ART-008** (usability, Must, demo): When the mouth is open, the space between the upper and lower jaw shall be see-through (nothing drawn; the ground shows), growing monotonically with the mood; the inside of the mouth shall be drawn on the jaws: on the lower jaw the tongue in its trough and the lower teeth with their canines, on the upper jaw the gum and the upper teeth, with at most a thin strip of cheek at the hinge. The lower jaw shall be a separate shape with an ink outline that reads on RPC_PANEL and RPC_BG at 32 px and at 88 px.

**Also verifies.** REQ-ART-001, REQ-ART-002, REQ-ART-004, REQ-ART-006, REQ-ART-007, NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the PLAY page and the header, at mood 0, 0.5 and 1, on the red panel and the dark ground
When the owner looks at art/preview/mascot-sweep.png, mascot-in-ui.png, icon-240.png, before-after.png and mouth-proof.png
Then the opossum is seen from above within a second: the top of the skull, both eyes, both ears, the snout to the lower left
  And between the open jaws the ground shows (bright green in mouth-proof.png), at 32 px, at 88 px and in the icon
  And the tongue and the lower teeth sit on the lower jaw, the upper teeth hang from the upper lip
  And the see-through gap grows monotonically with the mood (art.py check)
  And the flash check passes in MOTION FULL and CALM, and no frame draws over the LPG mode label
  And the owner accepts it (OI-44)
```

**Evidence (18 Dec 2026).** `art/preview/` including `mouth-proof.png` (made by `art/build-preview.sh` and `art/previews.py`); `art.py check` (the mouth colours and the see-through gap grow monotonically at both sizes; the keep-out holds in every frame); `sh tests/a11y/flash-check.sh` PASSED with the mouth boxes moved onto the new gape; the manual screenshots and the phone shots regenerated. The owner looked at it on 18 Dec 2026 and chose to go back to the first drawing's side view, keeping the see-through mouth (S2.4.2.5); this story is done as a step, its view is not used (it stays in git, branch `mascot-isometric`), and acceptance moves to S2.4.2.5 (OI-44).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.4.2.4.a | Redraw the 88 px opossum from a camera about 40 degrees up and 45 degrees turned (`possum-88.txt`): the skull's top plane laid out on the two iso axes, both full eyes, both ears as cups, the dark crown wedge, the jaw as a separate band | ART | ART | demo | done |
| T2.4.2.4.b | Redraw the 32 px opossum in the same view (`possum-32.txt`) | ART | ART | demo | done |
| T2.4.2.4.c | The open mouth see-through: no fill between the jaws; tongue and teeth on the lower jaw, gum and teeth on the upper; regenerate the icon from the new drawing | ART | ART | inspection | done |
| T2.4.2.4.d | `art.py check` gains a per-size `gap=` box: the see-through pixels between the jaws must grow monotonically | ART | ART | unit test | done |
| T2.4.2.4.e | Move the flash check's mouth boxes onto the new gape; keep the LPG label clear | ART | ART | scripted wasmtest | done |
| T2.4.2.4.f | `art/previews.py`: the before-and-after sheet shows all three drawings; a new `mouth-proof.png` on bright green | ART | ART | inspection | done |
| T2.4.2.4.g | Regenerate the manual's screenshots, the phone player's shots and its copy of the firmware; ADR 0027 second addendum, `notes/art.md`, `docs/CONTENT.md`, the manual | ART | ART | scripted wasmtest | done |
| T2.4.2.4.h | The owner looks at `art/preview/` and accepts the third drawing, or names changes. Done 18 Dec 2026: the owner chose the first drawing's view with the see-through mouth (S2.4.2.5) | ART | OWNER | demo | done |

###### S2.4.2.5 · The first drawing again, with the see-through mouth

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | usability | Must | M | demo | in progress |

**Story.** As the owner, I want the side-view opossum I accepted first, with its open mouth see-through and no dark red in it, so that the mascot keeps the face I liked and I can see into the mouth.

The owner, 18 Dec 2026, offered "Go back to the first drawing, optionally with the see-through mouth", chose it. Their earlier wishes still stand: "remove the dark red patch behind the mascots mouth"; "make it so there's no background where the mouth opens I want to see inside the mouth if you can't do no background then match the red". Our reading (ADR 0027, third addendum): the first drawing's view, face, ears, eye and fur unchanged; only the mouth changes; the views from above (S2.4.2.3, S2.4.2.4) are not used.

**Requirements.**

- **REQ-ART-009** (usability, Must, demo): The mascot shall be the first accepted drawing (three-quarter view facing left, git `5966cfd`) at 32 px, at 88 px and in the icon, with only the mouth changed: no dark red; the space between the jaws see-through (REQ-ART-008); a row of small teeth with a longer canine on each jaw, a pink gum on each, the tongue on the lower jaw; a thin cheek strip at the hinge and nothing else in the gap.

**Also verifies.** REQ-ART-001, REQ-ART-002, REQ-ART-004, REQ-ART-006, REQ-ART-008, NFR-A11Y-003, NFR-A11Y-010

**Acceptance criteria.**

```gherkin
Given the PLAY page and the header, at mood 0, 0.5 and 1, on the red panel and the dark ground
When the owner looks at art/preview/mascot-sweep.png, mascot-in-ui.png, icon-240.png, before-after.png and mouth-proof.png
Then the opossum is the first drawing, side view facing left, with the same face, ears, eye and fur
  And between the open jaws the ground shows (bright green in mouth-proof.png), at 32 px, at 88 px and in the icon, with no dark red
  And small teeth sit on both jaws, a pink gum on each, the tongue on the lower jaw
  And the see-through gap grows monotonically with the mood (art.py check)
  And the flash check passes in MOTION FULL and CALM, and no frame draws over the LPG mode label
  And the owner accepts it (OI-44)
```

**Evidence (18 Dec 2026).** `art/preview/` (`before-after.png`: the first drawing beside this one; `mouth-proof.png`); `art.py check` (the mouth's colours and the see-through gap grow monotonically at both sizes; the keep-out holds); `sh tests/a11y/flash-check.sh` PASSED with the mouth boxes moved back onto the side view's jaw; the manual screenshots and the phone shots regenerated. Owner acceptance pending (OI-44).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T2.4.2.5.a | Restore the first drawing (`possum-88.txt`, `possum-32.txt`, `icon.txt` from git `5966cfd`; the icon keeps the even lettering) | ART | ART | inspection | done |
| T2.4.2.5.b | Redraw the 88 px mouth: the gap cut see-through; tongue, gum and small teeth with a canine on the lower jaw; gum and small teeth on the upper; a cheek strip at the hinge | ART | ART | demo | done |
| T2.4.2.5.c | Redraw the 32 px mouth the same way: a jaw sliver with a white tooth edge and a pink tongue line, the ground between the jaws | ART | ART | demo | done |
| T2.4.2.5.d | `art.py`: the colour word `none` (a see-through cut) in `fill` and `line`; the palette loses `mouthred` and `mouthpale`, gains `nostril`; the `gap=` boxes moved onto this wedge | ART | ART | unit test | done |
| T2.4.2.5.e | Regenerate the icon; move the flash check's mouth boxes onto the side view's jaw; keep the LPG label clear | ART | ART | scripted wasmtest | done |
| T2.4.2.5.f | `art/previews.py`: the before-and-after sheet shows the first drawing beside this one | ART | ART | inspection | done |
| T2.4.2.5.g | Regenerate the manual's screenshots, the phone player's shots and its copy of the firmware; ADR 0027 third addendum, `notes/art.md`, `docs/CONTENT.md`, the manual, `docs/SUBMISSION.md` | ART | ART | scripted wasmtest | done |
| T2.4.2.5.h | The owner looks at `art/preview/` and accepts the fourth drawing, or names changes | ART | OWNER | demo | done |

### M3 · The Sequencer

| | |
|---|---|
| **Goal** | A sequencer whose controls are as close to a Digitakt as the hardware allows, including song mode. |
| **Exit criteria** | Trigs, locks, conditions, micro timing, retrigs, patterns, mutes, FILL and song mode all work, with sample-accurate timing, with and without pads. |
| **Status (16 Dec 2026)** | done. 20 of 20 stories done, 0 in progress, 0 ready, 0 deferred. 58 of 59 tasks done. |

#### E3.1 · Sequencer engine

##### F3.1.1 · Clock and timing

###### S3.1.1.1 · Keep perfect time

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | performance | Must | H | unit test | done |

**Story.** As a sequencer programmer, I want every trig to land on its exact sample, so that the groove is tight at any tempo, sample rate and block size.

**Requirements.**

- **REQ-SEQ-002** (performance, Must, unit test): Sequencer events shall fire within +/-1 sample of their ideal time, without drift, at any supported sample rate and block size.
- **REQ-SEQ-003** (functional, Must, unit test): The sequencer resolution shall be 24 ticks per step.

**Also verifies.** NFR-RT-004, NFR-PERF-003

**Acceptance criteria.**

```gherkin
Given a pattern with a trig on every step at 120 BPM and scale 1x
When it plays for 64 steps at 44.1 kHz, 48 kHz or 96 kHz with host blocks of 1 to 256 frames
Then every trig fires within 1 sample of its ideal time
  And the timing error does not grow over 10 minutes (no drift)
  And `ST.tick` counts 24 ticks per step
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** One clock in base ticks (144 per 1/16). At 120 BPM and 48 kHz the downbeats of 10 minutes land exactly on `bar * 96000`. The event list is identical for blocks of 1, 32, 256 and random sizes. `ST` may run up to 31 frames ahead of the sound (display only) (`notes/seq.md`).

**Evidence (16 Dec 2026).** `test_seq` `t_timing`, `t_drift`, `t_blocks`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.1.1.a | Implement the tick clock with a fractional sample accumulator | SEQ | SEQ | unit test | done |
| T3.1.1.1.b | `rp_seq_run` returns the frames until its next event so the chunk is split exactly there | SEQ | SEQ | unit test | done |
| T3.1.1.1.c | Test: trig times against ideal at three sample rates and random block sizes | SEQ | SEQ | unit test | done |
| T3.1.1.1.d | Test: no drift over 10 minutes of simulated time | SEQ | SEQ | unit test | done |

###### S3.1.1.2 · Follow the host

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | scripted wasmtest | done |

**Story.** As a DAW user, I want the sequencer to follow the host's play, stop, tempo and position, so that it stays in sync with my project, MIDI clock or Link.

**Requirements.**

- **REQ-SEQ-004** (functional, Must, scripted wasmtest): The sequencer shall follow the host transport (play, stop, tempo, position) when there is one, and its own tempo (30 - 300 BPM) when there is none.
- **REQ-SEQ-005** (functional, Should, unit test): Tempo shall be global or per pattern (`RP.tempo_per_pattern`).

**Acceptance criteria.**

```gherkin
Given `vibe_transport()` reports a host clock
When the host starts at beat 6
Then the pattern plays from the matching step, in phase with the host's beat
  And when the host stops, the sequencer stops and the voices release
  And with no host clock the sequencer runs on its own tempo of 30 - 300 BPM
```

**Evidence (16 Dec 2026).** `test_seq` `t_host`, `t_transport`: start mid-bar, stop, tempo change. Loop wrap is S3.1.1.3. A `daw.json` wasmtest was not written (T3.1.1.2.c deferred).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.1.2.a | `rp_seq_block`: read `vibe_transport()` once per audio call and lock to `beat` | SEQ | SEQ | unit test | done |
| T3.1.1.2.b | Test with a stubbed transport: start mid-bar, stop, tempo change | SEQ | SEQ | unit test | done |
| T3.1.1.2.c | Script `daw.json`: wasmtest with a `daw` section starting at beat 6 (deferred to after the hub deadline: `test_seq` `t_host_loop` and the stubbed-transport tests cover host following; a `daw.json` wasmtest is polish) | SEQ | INTEGRATOR | scripted wasmtest | deferred |

###### S3.1.1.3 · Follow the host loop

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | M | unit test | done |

**Story.** As a DAW user, I want the sequencer to wrap exactly where the host loops, so that a looped region stays in time.

**Requirements.**

- **REQ-SEQ-022** (functional, Should, unit test): When the host loops, the sequencer shall wrap on the exact frame of the loop point for any block size and run no tick at or past the loop end.

**Also verifies.** NFR-PERF-003

**Acceptance criteria.**

```gherkin
Given the host transport loops over a region
When the audio block contains the loop point
Then no tick at or past the loop end runs
  And the next tick starts on the exact frame of the loop start
```

**Evidence (16 Dec 2026).** `test_seq` `t_host_loop`, `t_host`, `t_transport` pass (`notes/seq.md`). ADR 0021.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.1.3.a | `loop_wrap` in `rp_seq_block` | SEQ | SEQ | inspection | done |
| T3.1.1.3.b | Test: loop wrap at several block sizes | SEQ | SEQ | unit test | done |

##### F3.1.2 · Trigs and parameter locks

###### S3.1.2.1 · Place trigs on 64 steps

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | done |

**Story.** As a sequencer programmer, I want note trigs with note, velocity and length on up to 64 steps per track, so that I can program every track like a Digitakt track.

**Requirements.**

- **REQ-SEQ-006** (functional, Must, unit test): Each track shall have up to 64 steps; a note trig has note, velocity, length (0.25 - 63.5 steps or INF), slide and accent.

**Acceptance criteria.**

```gherkin
Given an empty track
When I switch on step 5 with note 60, velocity 100 and length 2 steps
Then at step 5 the voice gets note-on 60 at that velocity
  And the note ends 2 steps later
  And length INF holds the note until the next trig
  And a SLIDE trig glides into its note without a new strike
```

**Evidence (16 Dec 2026).** `test_seq` `t_timing`, `t_polymeter`; `test_edit` `t_toggle`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.2.1.a | Fire note trigs and schedule their note-offs | SEQ | SEQ | unit test | done |
| T3.1.2.1.b | Implement INF length, slide and accent | SEQ | SEQ | unit test | done |
| T3.1.2.1.c | Test: note on / off times for lengths 1, 8, 254 and INF | SEQ | SEQ | unit test | done |

###### S3.1.2.2 · Lock any parameter per step

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | H | unit test | done |

**Story.** As a sequencer programmer, I want to hold a step and turn a knob to lock that parameter on that step, so that each step can have its own sound, the heart of the Digitakt workflow.

**Requirements.**

- **REQ-SEQ-007** (functional, Must, unit test): Any of the 57 track parameters shall be lockable per step, on up to 8 lock lanes per track per pattern.
- **REQ-SEQ-008** (functional, Must, unit test): A lock on a step without a note trig shall form a trigless trig that applies locks without striking.

**Acceptance criteria.**

```gherkin
Given a trig on step 3 and FOLD at 0.2 in the sound
When I lock FOLD to 0.9 on step 3
Then step 3 plays with FOLD 0.9 and every other step with 0.2
  And up to 8 different parameters can be locked per track per pattern
  And locking a ninth parameter is refused with a visible message and changes nothing
  And a lock on a step with no trig makes a trigless (lock) trig: the parameters change, no new strike
```

**Evidence (16 Dec 2026).** `test_seq` `t_locks`; `test_voice` `locks`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.2.2.a | `rp_edit_lock_set` / `_clear` / `_get`: lane allocation and release | SEQ | SEQ | unit test | done |
| T3.1.2.2.b | Build the locks array per trig and pass it to `rp_voice_note_on` / `_set_locks` | SEQ | SEQ | unit test | done |
| T3.1.2.2.c | Test: 8 lanes fill, the 9th is refused, a freed lane is reused, value round-trip within 1/254 | SEQ | SEQ | unit test | done |

##### F3.1.3 · Conditions, micro timing and retrigs

###### S3.1.3.1 · Make trigs conditional

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | done |

**Story.** As a sequencer programmer, I want trig conditions: FILL, PRE, NEI, 1ST, probability and A:B, with their inverses, so that patterns vary by themselves and never get boring.

**Requirements.**

- **REQ-SEQ-009** (functional, Must, unit test): Trigs shall support the conditions FILL, PRE, NEI, 1ST (each with its inverse), 21 probability values from 1 % to 99 %, and the 35 A:B ratios with B = 2..8.

**Acceptance criteria.**

```gherkin
Given a trig with condition 1:4
When the pattern loops 8 times
Then the trig plays on loops 1 and 5 only
  And a 50 % trig plays in 45 - 55 % of 2000 loops
  And FILL trigs play only while FILL is held, !FILL only while it is not
  And PRE follows the result of the last evaluated condition on the same track, NEI that of the track before
  And 1ST plays only in the first loop
  And `rp_cond_name` names all conditions
```

**Evidence (16 Dec 2026).** `test_seq` `t_conditions` (35 conditions; the `rp.h` comment was corrected).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.3.1.a | Implement the condition evaluator with per-track loop counters and PRE / NEI state | SEQ | SEQ | unit test | done |
| T3.1.3.1.b | Implement `rp_cond_name` for every condition | SEQ | SEQ | unit test | done |
| T3.1.3.1.c | Test: every A:B; probability statistics; FILL; PRE; NEI; 1ST | SEQ | SEQ | unit test | done |

###### S3.1.3.2 · Nudge and retrig

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | M | unit test | done |

**Story.** As a sequencer programmer, I want micro timing and retrigs on a step, so that I can swing single hits and program rolls.

**Requirements.**

- **REQ-SEQ-010** (functional, Should, unit test): Each trig shall have micro timing of -23..+23 in 1/24 steps.
- **REQ-SEQ-011** (functional, Should, unit test): Each trig shall have a retrig setting (off or one of 8 rates) that repeats the strike across the step's length.

**Acceptance criteria.**

```gherkin
Given a trig with micro timing +6
When it plays
Then it fires 6/24 of a step late, within 1 sample
  And micro timing covers -23..+23
  And a retrig setting repeats the strike evenly across the step's length at the chosen rate
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Retrig rates 1 - 8: 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64, 1/64T. No velocity ramp. Micro timing plus swing is clamped to under one step (`notes/seq.md`).

**Evidence (16 Dec 2026).** `test_seq` `t_swing_micro`, `t_retrig`, `t_early_step1`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.3.2.a | Implement micro timing, including negative offsets across the pattern start | SEQ | SEQ | unit test | done |
| T3.1.3.2.b | Implement retrigs and document the rate table (`RETRIG_DIV`) in `notes/seq.md` | SEQ | SEQ | unit test | done |
| T3.1.3.2.c | Test: offsets at both ends; retrig counts and spacing | SEQ | SEQ | unit test | done |

###### S3.1.3.3 · Nudge the first step early

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | L | unit test | done |

**Story.** As a programmer, I want a trig on step 1 to be nudged early, so that I can place a hit just before the bar.

**Requirements.**

- **REQ-SEQ-024** (functional, Should, unit test): A negative micro-timing on step 1 shall play at the end of the previous round and shall not be lost or doubled.

**Acceptance criteria.**

```gherkin
Given a trig on step 1 with a negative micro timing
When the pattern loops
Then the trig sounds just before the bar, once
```

**Evidence (16 Dec 2026).** `test_seq` `t_early_step1` (`notes/seq.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.3.3.a | Place the early trig at the end of the previous round | SEQ | SEQ | inspection | done |
| T3.1.3.3.b | Test: `t_early_step1` | SEQ | SEQ | unit test | done |

##### F3.1.4 · Length, scale and swing

###### S3.1.4.1 · Run tracks at different lengths and speeds

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | done |

**Story.** As a sequencer programmer, I want a length and a speed per track, or one for the whole pattern, so that I can build polymeters and half-time parts.

**Requirements.**

- **REQ-SEQ-012** (functional, Must, unit test): Pattern length shall be 1 - 64 steps with 7 speeds (1/8x - 2x), either for the whole pattern or per track, with a master length.
- **REQ-SEQ-013** (functional, Should, unit test): Each pattern shall have swing of 50 - 80 %.

**Acceptance criteria.**

```gherkin
Given per-track mode with track 1 length 16 and track 2 length 12, both at 1x
When the pattern plays 48 steps
Then track 1 has looped 3 times and track 2 has looped 4 times
  And the speeds 1/8x, 1/4x, 1/2x, 3/4x, 1x, 3/2x and 2x give step lengths in those ratios
  And the master length decides when the pattern restarts or a cued pattern takes over
  And swing of 50 - 80 % delays every second 1/16 step by that share
```

**Evidence (16 Dec 2026).** `test_seq` `t_lengths`, `t_polymeter`, `t_swing_micro`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.1.4.1.a | Implement per-track length and scale and the master length | SEQ | SEQ | unit test | done |
| T3.1.4.1.b | Implement swing | SEQ | SEQ | unit test | done |
| T3.1.4.1.c | Test: polymeter loop counts; each speed; swing offsets | SEQ | SEQ | unit test | done |

#### E3.2 · Patterns and performance

##### F3.2.1 · Patterns and kits

###### S3.2.1.1 · Chain and switch patterns

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | done |

**Story.** As a performer, I want 64 patterns in 4 banks that I can cue or switch at once, so that I can perform a set from the pads or the DATA wheel.

**Requirements.**

- **REQ-SEQ-014** (functional, Must, unit test): There shall be 64 patterns in 4 banks (A - D) of 16; a pattern can be cued for the end of the current one or switched at once.
- **REQ-SEQ-015** (functional, Must, unit test): Each pattern shall hold its own kit of 8 sounds; a never-used pattern inherits the kit of the pattern left.

**Acceptance criteria.**

```gherkin
Given pattern A01 plays
When I choose A02 without 'now'
Then `ST.cued` shows A02 and it takes over exactly at the end of A01's master length
  And with 'now' it takes over at once
  And choosing a never-used pattern copies the kit of the pattern I came from, so it is never silent
  And each pattern holds its own 8 sounds (the kit) as well as its steps
```

**Evidence (16 Dec 2026).** `test_seq` `t_pattern_change`, `t_same_tick`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.2.1.1.a | Implement cue and immediate switch in the engine (`RP_CMD_PATTERN`) | SEQ | SEQ | unit test | done |
| T3.2.1.1.b | `rp_edit_select_pattern`: kit inherit when unused, mark used on edit | SEQ | SEQ | unit test | done |
| T3.2.1.1.c | Test: the cue lands on the master length; immediate switch; kit inherit | SEQ | SEQ | unit test | done |

##### F3.2.2 · Mutes, solo and FILL

###### S3.2.2.1 · Mute, solo and fill live

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | L | unit test | done |

**Story.** As a performer, I want to mute and solo tracks and hold FILL while playing, so that I can arrange on the fly.

**Requirements.**

- **REQ-SEQ-016** (functional, Must, unit test): Tracks shall have mute and solo; mute stops the sequencer's trigs but not live playing.
- **REQ-SEQ-017** (functional, Must, unit test): A FILL control shall enable FILL-conditioned trigs while held.

**Also verifies.** NFR-A11Y-001

**Acceptance criteria.**

```gherkin
Given a playing pattern
When I mute track 3
Then the sequencer stops trigging track 3 from the next trig on, and live keys on track 3 still play
  And when any track is soloed all others count as muted
  And while FILL is held, `ST.fill` is 1 and FILL-conditioned trigs play
  And a muted track is shown by a text or shape cue, not by colour alone
```

**Evidence (16 Dec 2026).** `test_seq` `t_mutes`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.2.2.1.a | Engine: honour `rp_track_muted()` and `RP_CMD_FILL` | SEQ | SEQ | unit test | done |
| T3.2.2.1.b | UI: mutes on the pads (default pad view) and on a soft key with the track selected | SEQ | UI-CORE | scripted wasmtest | done |
| T3.2.2.1.c | Test: mute, solo and FILL behaviour | SEQ | SEQ | unit test | done |

##### F3.2.3 · Live recording

###### S3.2.3.1 · Record what I play

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | M | unit test | done |

**Story.** As a keyboard player, I want to record notes into the running pattern, so that I can capture an idea without step programming.

**Requirements.**

- **REQ-SEQ-018** (functional, Should, unit test): Live recording shall write played notes to the playing step, keeping micro timing.

**Acceptance criteria.**

```gherkin
Given PLAY is running and REC is armed
When I play a note 30 % after step 4 starts
Then a trig is written on step 4 with that note and velocity and micro timing +7 (of 24)
  And the note still sounds as I play it
  And the pattern is marked used and dirty
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Recorded trigs are one step long (no length recording). Known defect: a freshly recorded step just ahead of the playhead is also played once by the sequencer (double strike) (`notes/seq.md`).

**Evidence (16 Dec 2026).** `test_edit` `t_rec`; `test_main` `t_metronome`; `test_seq` `t_beat_phase`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.2.3.1.a | `rp_edit_rec_note`: step and micro timing from `ST.step` / `ST.tick` | SEQ | SEQ | unit test | done |
| T3.2.3.1.b | REC / STOP / PLAY handling in `main.c` and the REC light | SEQ | PLATFORM | scripted wasmtest | done |
| T3.2.3.1.c | Test: recorded step and micro value for early and late notes | SEQ | SEQ | unit test | done |

##### F3.2.4 · Metronome

###### S3.2.4.1 · Hear the beat

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | L | unit test | done |

**Story.** As a player recording live, I want a click on the beat at every pattern speed, so that I can play in time.

**Requirements.**

- **REQ-SEQ-023** (functional, Should, unit test): The metronome shall click on the quarter notes of the sequencer clock at every pattern scale, using `rp_seq_beat_phase`.

**Acceptance criteria.**

```gherkin
Given the metronome is on and the pattern scale is any of the 7 scales
When the sequencer runs
Then the click falls on the quarter notes
  And it is silent while stopped
```

**Evidence (16 Dec 2026).** `test_main` `t_metronome`; `test_seq` `t_beat_phase` (7 scales, 5 positions each, random blocks). Fixes the OI-17 item "right only at 1x" (`notes/integration.md`).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.2.4.1.a | `rp_seq_beat_phase` and the click in `main.c` | SEQ | PLATFORM | inspection | done |
| T3.2.4.1.b | Tests: `t_metronome`, `t_beat_phase` | SEQ | SEQ | unit test | done |

#### E3.3 · Song mode

##### F3.3.1 · Song engine

###### S3.3.1.1 · Play a whole song

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | done |

**Story.** As a performer, I want a song made of rows: pattern, repeats and mutes, so that the instrument plays an arrangement from start to end by itself.

**Requirements.**

- **REQ-SEQ-019** (functional, Must, unit test): Song mode shall play up to 64 rows; each row has a pattern, 1 - 64 repeats, per-row track mutes and an END flag; the song can loop.
- **REQ-SEQ-020** (functional, Should, unit test): The player shall be able to jump the song to a row; the jump lands at the end of the pattern, or at once when stopped.

**Acceptance criteria.**

```gherkin
Given song mode is on and the song is: row 1 = A01 x 2, row 2 = A02 x 1 with track 8 muted, row 3 = END
When I press PLAY
Then A01 plays twice, then A02 once with track 8 muted, then the sequencer stops
  And with song loop on, it starts again at row 1 instead of stopping
  And `ST.song_row` and `ST.song_rep` report the position
  And with song mode off, PLAY loops the current pattern and `ST.song_row` is -1
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built and tested. Details the manual must state: a second STOP rewinds; choosing a pattern by hand while the song plays leaves the song until the next PLAY; switching song mode on takes effect at the next PLAY (`notes/seq.md`).

**Evidence (16 Dec 2026).** `test_seq` `t_song`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.1.1.a | Implement row advance, repeats, row mutes, END and loop | SEQ | SEQ | unit test | done |
| T3.3.1.1.b | Implement `RP_CMD_SONG_ROW` (jump) | SEQ | SEQ | unit test | done |
| T3.3.1.1.c | Test: the example song above; loop; jump while playing and while stopped | SEQ | SEQ | unit test | done |

##### F3.3.2 · Song editor

###### S3.3.2.1 · Edit the song on the screen

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | functional | Must | M | scripted wasmtest | done |

**Story.** As a performer, I want a list of rows I can edit with encoders, so that I can build an arrangement without pads.

**Requirements.**

- **REQ-UI-017** (functional, Must, scripted wasmtest): A SONG tab shall list the rows and allow insert, delete and edit of pattern, repeats, mutes and END, plus the song mode and loop switches.

**Also verifies.** NFR-A11Y-001, NFR-A11Y-005

**Acceptance criteria.**

```gherkin
Given the SEQ page (K6), SONG tab
When I turn DATA
Then the cursor moves through the rows
  And the four values edit the row's pattern, repeats, mutes and END flag
  And soft keys insert and delete rows and switch song mode and loop
  And the playing row is marked with a pointer shape, not by colour alone
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built: DATA = row cursor; encoders = PATTERN, REPEATS, MUTES; F1 SONG, F2 LOOP, F3 INSERT, F4 DELETE, F5 END, F6 GO. The playing row has a pointer and shows its repeat count, for example 2/4 (`notes/ui-seq.md`).

**Evidence (16 Dec 2026).** `test_edit` `t_song`; `test_seq` `t_song_edit`; `test_uiseq` (delete asks SURE?).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.2.1.a | `rp_edit_song_insert` / `_delete` | UI | SEQ | unit test | done |
| T3.3.2.1.b | Draw the SONG list with the cursor and the playing-row marker | UI | UI-SEQ | scripted wasmtest | done |
| T3.3.2.1.c | Edit a row on the four values; soft keys INSERT, DELETE, SONG, LOOP | UI | UI-SEQ | scripted wasmtest | done |

##### F3.3.3 · Song slots: new, save, save as, load, clear (the PROJECT tab)

Added 19 Dec 2026 at the owner's request (B22, ADR 0028). The owner says "song" for the whole project: all patterns, their kits, the song rows and the settings.

###### S3.3.3.1 · Save my song to a slot and load it back

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | in progress |

**Story.** As a player, I want to save the song I am working on into a named slot and load it back later, as on a Digitakt, so that I can keep versions and go back to them.

**Requirements.**

- **REQ-SEQ-025** (functional, Must, unit test; changed 19 Dec 2026, ADR 0028 addendum: a section, not a SEQ tab, REQ-UI-038): A PROJECT section shall offer SAVE (into the project's own slot), SAVE AS (a slot 1 to `RP_SLOTS` and a name of up to 12 characters, typed with encoders, DATA, pads or by touch), LOAD (a slot, or the factory demo) and UNDO.
- **REQ-SEQ-026** (functional, Must, unit test): The number of slots shall be a named constant derived from the tightest store the instrument runs on (`RP_SLOTS` = 7, the phone player's localStorage; derivation in `rp.h` and ADR 0028).
- **REQ-PLATFORM-028** (reliability, Must, unit test): A slot shall hold the same files as the working project (head + used patterns, the same versioned frames and loader). A save shall write the slot's other side and delete the old copy only when the new one is complete, so a full store, a failed write, a damaged or a newer slot never changes the working project or the slot's previous copy, and says so in words.
- **REQ-PLATFORM-029** (usability, Must, unit test): The working project shall keep its slot, its name and whether it changed since that slot (a META block appended to the head; a head from before it loads as a project in no slot); the legend strip shall show a lasting UNSAVED chip (a word and a mark, never only a colour) while it has changes its slot does not hold. Moving the view (track, FOLLOW) is not a change.

**Also verifies.** NFR-A11Y-001, NFR-A11Y-004, NFR-A11Y-005, NFR-A11Y-009, NFR-A11Y-012

**Acceptance criteria.**

```gherkin
Given a project with three patterns in use
When I SAVE AS slot 3 under "my song", change it, and LOAD slot 3
Then the project comes back bit for bit (the view and MOTION stay the player's)
  And the header's legend strip shows UNSAVED after the change and not after the load
Given a store with room for two pattern files only
When I SAVE AS over slot 3
Then the save fails with STORE FULL, slot 3 still loads its old project and the working project is untouched
Given a slot with one flipped byte, a missing file, a damaged head or a newer version
When I LOAD it
Then nothing changes and the message says why
Given the phone player
When I SAVE AS slot 1, make a NEW project, reload the page and LOAD slot 1
Then slot 1's patterns are the working project's, byte for byte
```

**Evidence (19 Dec 2026).** `test_slots` (82 checks: round trip, overwrite, full store, damaged / missing / newer slot, an interrupted save, restart keeps slot and UNSAVED, an old-format head); `test_store` (the META block, a cut-off META block); `test_project` (SAVE with no slot opens SAVE AS, the replace warning); `tests/scripts/project-tour.json`; `mobile/test/run.cjs` (SAVE AS + LOAD after a reload, bit for bit). Not yet tried by the owner (OI-45).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.3.1.a | Slots in `rp_store.c`: two sides per slot, the META block, check every file before a load, `RP_SLOTS` from the measured budget | PLATFORM | PLATFORM | unit test | done |
| T3.3.3.1.b | `rp_proj.c`: LOAD / LOAD FACTORY / SAVE / SAVE AS; the project handed over in one bulk edit | SEQ | SEQ | unit test | done |
| T3.3.3.1.c | The PROJECT list (first a SEQ tab, now a section, S3.3.3.6), SAVE AS with the name editor (encoders, DATA, pads, touch), LOAD with names and EMPTY / DAMAGED | UI | UI-SEQ | scripted wasmtest | done |
| T3.3.3.1.d | The UNSAVED chip (legend strip, tap or FOCUS opens PROJECT) | UI | UI-CORE | unit test | done |
| T3.3.3.1.e | The phone player: a refused localStorage write reaches the firmware as a failed write; the help text | PLATFORM | PLATFORM | scripted wasmtest | done |
| T3.3.3.1.f | The owner tries SAVE, SAVE AS and LOAD and accepts them (`CLAUDE.md` rule 3) | SEQ | OWNER | demo | ready |

###### S3.3.3.2 · Start a blank song

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | L | unit test | in progress |

**Story.** As a player, I want to start a new, blank song in a few presses, so that I do not have to clear the demo by hand.

**Requirements.**

- **REQ-SEQ-027** (functional, Must, unit test; changed 19 Dec 2026 at the owner's answer "1 reset", ADR 0028 addendum): NEW shall load the blank project from data (`data/factory/new-project.txt`, built by the firmware's own writer into `rp/new/head.bin`, read by the normal loader): every pattern the empty pattern of `blank.txt` (INIT on all 8 tracks, no trigs, no locks), no song, the effects, keyboard, mutes, metronome and tempo of the file. It shall keep only MOTION and the MIDI mode (the player's set-up; the reviewer's exception, open to the owner) and the saved slots. No C code sets the blank values. It asks first (REQ-UI-034) and UNDO brings the old project back.

**Also verifies.** NFR-A11Y-012, NFR-MAINT-001

**Acceptance criteria.**

```gherkin
Given a busy project in MOTION CALM
When I choose NEW and hold to confirm
Then all 64 patterns equal the blank data's empty pattern, the song is empty and the tempo is the blank data's
  And the effects, the keyboard and MOTION CALM are as before
  And UNDO brings the project back bit for bit
```

**Evidence (19 Dec 2026).** `test_slots` `test_new_and_clears`; `test_project`; the phone player's test (NEW gives no pattern in use, no song). Not yet tried by the owner (OI-45).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.3.2.a | `rp_edit_project_blank` from the blank data; what NEW keeps, decided and written in ADR 0028 (replaced by T3.3.3.2.d) | SEQ | SEQ | unit test | done |
| T3.3.3.2.d | The blank project as data: `new-project.txt` -> `rp/new/head.bin` (factory.py, the normal writer), `rp_factory_new`; the C path removed; NEW = that data byte for byte but MOTION / MIDI mode (`test_slots`) | SEQ | SEQ | unit test | done |
| T3.3.3.2.b | NEW in the PROJECT tab through the warning | UI | UI-SEQ | scripted wasmtest | done |
| T3.3.3.2.c | The owner tries NEW and accepts what it keeps | SEQ | OWNER | demo | ready |

###### S3.3.3.3 · Clear all patterns or all tracks at once

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | M | unit test | in progress |

**Story.** As a player, I want to clear every pattern's notes, or every track's sound, in the whole song at once, with a warning that says exactly what goes, so that I can start over on one half and keep the other.

**Requirements.**

- **REQ-SEQ-028** (functional, Should, unit test): CLEAR ALL PATTERNS shall erase every trig, every lock and every lock lane in all 64 patterns, and the song's rows (a song of empty patterns would play silence); it shall keep every kit, every length, speed, swing, pattern tempo and name, the effects, the mutes and the slots.
- **REQ-SEQ-029** (functional, Should, unit test): CLEAR ALL TRACKS shall set every track's sound in all 64 patterns to the blank data's kit (INIT on every track since 19 Dec 2026) (the kit lives in the pattern, ADR 0004); it shall keep every trig and lock, the song, the tempos, the effects and the slots. The smaller clears (track, pattern) stay as they are (ADR 0019).

**Also verifies.** NFR-A11Y-012

**Acceptance criteria.**

```gherkin
Given a busy project
When I CLEAR ALL PATTERNS and hold to confirm
Then no pattern has a trig, a lock or a claimed lane, the song has no rows, and every sound, length and tempo is as before
When I UNDO and CLEAR ALL TRACKS
Then every pattern's eight sounds are the blank kit, and every note, lock and song row is as before
```

**Evidence (19 Dec 2026).** `test_slots` `test_new_and_clears` (both clears, what they keep, UNDO bit for bit); the warnings in `project-tour.json`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.3.3.a | `rp_edit_project_clear_notes` / `_clear_kits` on a copy, handed over in one bulk edit | SEQ | SEQ | unit test | done |
| T3.3.3.3.b | The two warnings: what is erased, what is kept, UNDO | UI | UI-SEQ | scripted wasmtest | done |
| T3.3.3.3.c | The owner tries both clears and accepts their scope | SEQ | OWNER | demo | ready |

###### S3.3.3.4 · Confirm what erases by holding, with any control

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | H | unit test | in progress |

**Story.** As a player who needs calm and time, I want every action that erases a song to show a plain warning and to need a steady hold, with nothing blinking and nothing fast, so that I never lose work by a slip and never feel rushed.

**Requirements.**

- **REQ-UI-034** (accessibility, Must, unit test): NEW, LOAD over unsaved changes, SAVE AS over another project's slot and both CLEAR ALL actions shall open one warning panel: the action's name in capitals, at most three plain lines (what is erased, what is kept, UNDO or "this cannot be undone"), CANCEL first (F1, pad 1, its button, RETURN, ENTER or DATA pressed on an empty bar), a state line in words, and the confirm control held for `RPUI_HOLD_MS` (1.5 s) of audio time while a bar fills: the wide key F2 - F6 on the soft-key row, or pad 16. Letting go early does nothing; the action runs exactly once; any other control, a page change or `RPUI_HOLD_IDLE_MS` (60 s) alone closes it with nothing done.
- **REQ-UI-035** (accessibility, Must, unit test): The same confirm shall work without a hold (NFR-A11Y-011, FOCUS): DATA turned right `RPUI_HOLD_TURNS` (12) detents at any speed fills the bar, then one press of DATA, ENTER or the wide key confirms. In MOTION CALM the bar moves in three still steps and the countdown in half seconds; nothing blinks.
- **REQ-UI-036** (reliability, Must, unit test): Random input shall not complete a confirm: the vibe-check mix of random events, from an open warning, shall never complete one (measured over 1000 tries of 3 s each), and the action shall stop the sequencer through the command ring and let the notes ring out (no click).

**Also verifies.** NFR-A11Y-001, NFR-A11Y-003, NFR-A11Y-004, NFR-A11Y-005, NFR-A11Y-010, NFR-A11Y-011, NFR-A11Y-012

**Acceptance criteria.**

```gherkin
Given the NEW warning
When I hold F6 for 1.0 s and let go
Then nothing happens and the state line says "LET GO TOO SOON: NOTHING DONE. HOLD AGAIN"
When I hold it for 1.5 s of audio time
Then NEW runs exactly once, however many frames were drawn, and the result stays with OK and UNDO
Given the warning
When I press F1, RETURN, pad 1, another pad, an encoder or a page key, or leave it alone for a minute
Then it closes and the project is untouched
Given FOCUS or no hold at all
When I turn DATA right 12 detents and press DATA
Then the action runs
Given 1000 tries of the vibe-check random mix from an open warning
Then no confirm completes
```

**Evidence (19 Dec 2026).** `test_project` (65 checks: early release, exactly once at 1500 ms, time not frames, every cancel path, pad 16, touch on the key row, F2 - F6, DATA, ENTER, UNDO from the result, the fuzz: 1000 tries, warnings closed after 8 ms on average, the longest hold 32 ms, 0 confirms); `project-tour.json` (27 pictures, `build/preview/project/`); the audio of the tour: no step larger than while playing when an action stops the sequencer; `tests/a11y/flash-check.sh` unchanged and passing. Not yet tried by the owner (OI-45).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.3.4.a | `rp_ui_hold.c`: the state machine (time-based, exactly once), the panel, the wide key, pads, DATA | UI | UI-CORE | unit test | done |
| T3.3.3.4.b | The core: the warning takes events first, covers the body, closes on a page change; FOCUS off while it is open | UI | UI-CORE | unit test | done |
| T3.3.3.4.c | Fuzz safety measured on the vibe-check mix | QA | UI-CORE | unit test | done |
| T3.3.3.4.d | The phone player's DELETE EVERYTHING follows the same rule (CANCEL first, hold 1.5 s, or tick + DELETE) | UI | PLATFORM | scripted wasmtest | done |
| T3.3.3.4.e | The owner tries the hold on a device and accepts the 1.5 s and the texts | UI | OWNER | demo | ready |

###### S3.3.3.5 · An init sound

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Must | M | unit test | in progress |

**Story.** As a player, I want one plain sound to start from, like a synth's init patch, on every track of a new project and one key away for one track, so that "blank" really is blank.

**Requirements.**

- **REQ-SEQ-030** (functional, Must, unit test): The library shall hold INIT, defined in data (`sounds.txt`, its last sound): the fundamental alone; fold, wood, series, noise, FM, AM, resonance, gate level, porta, send, scan mix 0; no route; every other parameter its descriptor's default. The empty pattern's kit (`blank.txt`) shall be INIT on every track. A note on INIT shall be audible, below full scale and without DC.
- **REQ-UI-037** (functional, Should, unit test): SOUND F6 INIT shall put the empty pattern's sound for the selected track (INIT) on it, with SURE? and UNDO on the same key (ADR 0019); B browses to INIT at the end of the list.

**Also verifies.** NFR-A11Y-012, NFR-MAINT-001

**Acceptance criteria.**

```gherkin
Given the factory data
Then INIT is the last sound, every value is neutral (none listed), the empty pattern's kit is INIT x 8
When a note plays on INIT
Then its peak is above -24 dBFS, no sample is at full scale, and its DC is below -40 dB
Given the SOUND page
When I press F6 twice
Then the track's sound is INIT; a third press brings the old sound back
```

**Evidence (19 Dec 2026).** `test_factory` `test_init` (peak −9.2 dBFS, DC −72 dB, no clip, no non-neutral value); `test_content` (re-pinned; the 29 other sounds checked against the old pin); `test_project` `test_init_sound`; tour pictures p15, p26, p27. Not yet heard by the owner (OI-45).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.3.5.a | INIT in `sounds.txt` (last), `blank.txt`'s kit INIT x 8, the TEST data's INIT | SEQ | VOICE | unit test | done |
| T3.3.3.5.b | `test_init`: neutral values listed, audible, no clip, no DC | QA | VOICE | unit test | done |
| T3.3.3.5.c | SOUND F6 INIT with SURE? / UNDO (`rpui_sound_init`) | UI | UI-CORE | unit test | done |
| T3.3.3.5.d | The owner listens to INIT and accepts it as the blank sound | SEQ | OWNER | listening test | ready |

###### S3.3.3.6 · A PROJECT section I can find from anywhere

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | usability | Must | M | unit test | in progress |

**Story.** As a player, I want the project functions in one obvious place that every page shows me, like the Digitakt's project menu, so that I never have to remember where they live ("a bit unclear where that function lives").

**Requirements.**

- **REQ-UI-038** (usability, Must, unit test): PROJECT shall be a full-screen section of its own (not a SEQ tab; SEQ keeps four tabs), opened from every page the same way: a PROJECT chip always in the same place of the legend strip (tap or FOCUS; a star and a pencil tip when unsaved), SHIFT + REC (shown on the chip while SHIFT is held; in HOME), and MENU. It shall show the project's name, slot and state at the top and one plainly described line per action (SAVE, SAVE AS, LOAD, FACTORY DEMO, NEW (BLANK), CLEAR ALL PATTERNS, CLEAR ALL TRACKS, UNDO / REDO), opened by DATA + press, F keys, pads 1-8, touch and FOCUS, and a BACK to the page the player came from.

**Also verifies.** NFR-A11Y-001, NFR-A11Y-004, NFR-A11Y-005, NFR-A11Y-008, NFR-A11Y-009

**Acceptance criteria.**

```gherkin
Given any page, and every SEQ tab
Then the PROJECT chip is drawn in the same place, and reads REC: PROJECT while SHIFT is held
When I press SHIFT + REC, MENU, or tap the chip
Then PROJECT opens without arming REC, and F1 BACK or RETURN returns to that page
Given the PROJECT list
When I choose a line by DATA, encoder 1, F2 / F3, a pad, a tap or FOCUS, and open it
Then it opens that action
```

**Evidence (19 Dec 2026).** `test_project` `test_entry` (7 pages, the four SEQ tabs: chip, SHIFT + REC, F1 BACK, the chip twice, MENU, RETURN), `test_list_paths`; `project-tour.json` (p01 - p04, p25); `mobile/test/run.cjs` (the chip by touch, MENU). Not yet tried by the owner (OI-45).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.3.3.6.a | `RP_PG_PROJECT`: the list with descriptions, the top line, BACK to the page it came from; the SEQ tab removed (four tabs, `nopads.json` and the manual's shots restored) | UI | UI-SEQ | unit test | done |
| T3.3.3.6.b | The chip in the legend strip, SHIFT + REC, MENU, the HOME rows | UI | UI-CORE | unit test | done |
| T3.3.3.6.c | The CPU tail measured: `tools/perf/fuzz-cpu.mjs` (per-block minimum over runs); no work on the audio path | QA | INTEGRATOR | unit test | done |
| T3.3.3.6.d | The owner finds PROJECT and accepts the section | UI | OWNER | demo | ready |

#### E3.4 · Sequencer UI

##### F3.4.1 · GRID

###### S3.4.1.1 · See and toggle steps

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | functional | Must | M | scripted wasmtest | done |

**Story.** As a sequencer programmer, I want the 16 pads and the screen to show the steps of the selected track, so that I can program by pressing pads, as on a Digitakt.

**Requirements.**

- **REQ-UI-018** (functional, Must, scripted wasmtest): A GRID tab shall show the selected track's steps in pages of 16 on the pads and the display; a pad toggles its step.

**Also verifies.** NFR-A11Y-001, NFR-A11Y-003

**Acceptance criteria.**

```gherkin
Given the SEQ page, GRID tab
When I press pad 5
Then step 5 of the shown 16 toggles and its pad light and screen cell change
  And the screen shows which of the 4 step pages (1 - 16, 17 - 32, 33 - 48, 49 - 64) is shown and which is playing
  And note trigs, lock trigs, conditional trigs and the playing step have different shapes or marks
  And the running-step marker moves once per step and never flashes
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built with a distinct shape per step state: note trig = solid block; accent = taller block with a cap; lock trig = hollow frame; locks = corner flag; condition = hole in the block; slide = tail; beyond the length = dimmed. The playhead is a pointer that moves and never blinks. A pad toggles on release, so holding a trig to lock it does not delete it (`notes/ui-seq.md`).

**Evidence (16 Dec 2026).** `test_uiseq` and `uiseq-tour.json`: GRID shows and toggles steps.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.4.1.1.a | `rp_edit_step_toggle` (note = the track's last / default) | UI | SEQ | unit test | done |
| T3.4.1.1.b | Draw the 16-cell grid, the page indicator and the trig shapes | UI | UI-SEQ | scripted wasmtest | done |
| T3.4.1.1.c | Pad lights for the steps; follow or hold the step page | UI | UI-SEQ | scripted wasmtest | done |

##### F3.4.2 · STEP editing

###### S3.4.2.1 · Hold a step and turn

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | functional | Must | M | scripted wasmtest | done |

**Story.** As a sequencer programmer, I want to hold a step and turn any knob to lock it, so that parameter locks are one gesture, as on a Digitakt.

**Requirements.**

- **REQ-UI-019** (functional, Must, scripted wasmtest): While a step is held or chosen, the four values shall edit that step's parameter locks; a STEP tab edits note, velocity, length, micro timing, condition and retrig.
- **REQ-UI-020** (accessibility, Must, inspection): A locked value shall be marked by a lock mark as well as by the lock colour.

**Also verifies.** NFR-A11Y-001

**Acceptance criteria.**

```gherkin
Given the GRID tab
When I hold pad 3 and turn the FOLD encoder on any sound page or on the four values
Then a lock for FOLD is written on step 3 and its value is drawn in the lock colour with a lock mark
  And the STEP tab shows the held step's note, velocity, length, micro timing, condition and retrig on the four values
  And `RP_CMD_PREVIEW` plays the step with its locks when I change its note
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built. On GRID the four values are fixed to FOLD, CENTER, FM and DECAY; every other parameter is locked from its own page with the step held or latched. STEP has two rows: NOTE / VEL / LEN / MICRO and COND / RETRIG / SLIDE / ACCENT (`notes/ui-seq.md`).

**Evidence (16 Dec 2026).** `test_uiseq`: STEP page; hold a step and turn, or latch it.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.4.2.1.a | `UI.held_step` handling; `rpui_param_turn` writes locks while a step is held | UI | UI-CORE | scripted wasmtest | done |
| T3.4.2.1.b | STEP tab: the step's own values on the four encoders (two soft-key pages) | UI | UI-SEQ | scripted wasmtest | done |
| T3.4.2.1.c | Preview the step on a note change | UI | UI-SEQ | scripted wasmtest | done |

##### F3.4.3 · Sequencing without pads

###### S3.4.3.1 · Program the sequencer on the VIBE Box

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Must | H | scripted wasmtest | done |

**Story.** As a Box player (no pads, no keys), I want to choose, toggle and edit steps with encoders and buttons, so that the sequencer is fully usable on hardware without pads.

**Requirements.**

- **REQ-UI-021** (accessibility, Must, scripted wasmtest): The sequencer shall be fully usable without pads and keys: A chooses the step, B its note, DATA push toggles it, encoders 1 - 4 edit its values.
- **REQ-UI-022** (accessibility, Must, scripted wasmtest): Every hold-and-turn gesture shall have a latched equivalent that needs no held control.

**Also verifies.** NFR-A11Y-005, NFR-A11Y-011

**Acceptance criteria.**

```gherkin
Given the SEQ page and no pad or key events at all
When I turn A
Then a step cursor moves over the steps
  And B sets the cursor step's note, and DATA pushed switches the step on or off
  And encoders 1 - 4 edit that step's values
  And the F1 LOCK soft key latches the step for lock editing on GRID and STEP, so no control has to be held down (the VIBE Box has no pads and no ENTER)
  And mutes and pattern select are reachable with encoders and soft keys
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Built: A = cursor step, B = its note, DATA push = on / off, STEP tab for its values, mutes with A + DATA push on the PATTERN tab. **Gap: the latch that makes parameter locks possible without pads is on ENTER, and the VIBE Box has no ENTER** (OI-19). The tour script includes a no-pads path (`notes/ui-seq.md`).

**Changed 16 Dec 2026.** The latch is F1 LOCK (`box-locks.json`). This closes OI-19.

**Evidence (16 Dec 2026).** `box-locks.json` and `test_uiseq` `test_box_locks`: with no pads and no ENTER, F1 LOCK latches a step and writes locks. OI-19 closed.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.4.3.1.a | Step cursor on A, note on B, toggle on DATA push, on the SEQ page | UI | UI-SEQ | scripted wasmtest | done |
| T3.4.3.1.b | Latch a step for lock editing with the F1 LOCK soft key (changed 16 Dec: there is no ENTER on the VIBE Box) | UI | UI-SEQ | scripted wasmtest | done |
| T3.4.3.1.c | Give the latch a control the VIBE Box has: F1 LOCK on SEQ GRID and STEP (`box-locks.json`) | UI | UI-SEQ | scripted wasmtest | done |
| T3.4.3.1.d | Run `nopads.json` and review its screenshots | UI | INTEGRATOR | scripted wasmtest | done |

##### F3.4.4 · Copy, paste, clear

###### S3.4.4.1 · Copy, paste and clear safely

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| SEQ | functional | Should | L | unit test | done |

**Story.** As a sequencer programmer, I want copy, paste and clear for steps, tracks and patterns, so that I can build variations quickly and not lose work by accident.

**Requirements.**

- **REQ-SEQ-021** (functional, Should, unit test): Steps, tracks and patterns shall have copy, paste and clear; tracks can be shifted left and right.
- **REQ-UI-023** (accessibility, Should, scripted wasmtest): Destructive actions shall need a deliberate second gesture and shall name what they did.

**Also verifies.** NFR-A11Y-012

**Acceptance criteria.**

```gherkin
Given a track with trigs and locks
When I copy the track and paste it to another track
Then steps, locks and the sound are identical on the target
  And CLEAR, PASTE, NO LOCK and song DELETE ask SURE? and run only on a second press within 3 s
  And one UNDO restores the state before the last of them (S3.4.4.2)
  And a toast names what was cleared
  And track shift rotates the steps left or right within the length
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Copy, paste and clear act on the track; with SHIFT on the pattern; with a step held on the step. SHIFT + A rotates the track. Not built: pattern naming, step-range copy, song-row copy. Whether a plain CLEAR of a track asks for a second gesture is to be checked at integration (NFR-A11Y-012) (`notes/ui-seq.md`).

**Changed 16 Dec 2026.** Clear now asks "SURE?" and can be undone (ADR 0019).

**Evidence (16 Dec 2026).** `test_edit` `t_copy`, `t_shift`; `test_seq` `t_paste_atomic`; `test_uiseq`: SURE? and UNDO on CLEAR, PASTE, NO LOCK, song DELETE.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.4.4.1.a | `rp_edit_copy_*` / `_paste_*` / `_clear` / `_track_shift` | SEQ | SEQ | unit test | done |
| T3.4.4.1.b | PATTERN tab: bank and pattern pads, cue / now, mutes, length, scale, swing, tempo; copy / paste / clear on GRID's soft keys | SEQ | UI-SEQ | scripted wasmtest | done |
| T3.4.4.1.c | Test: copy / paste round-trip; clear leaves the sound; shift wraps | SEQ | SEQ | unit test | done |

###### S3.4.4.2 · Undo the last destructive step

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| UI | accessibility | Should | M | scripted wasmtest | done |

**Story.** As a sequencer programmer, I want to take back the last clear, paste or delete, so that a slip costs me nothing.

**Requirements.**

- **REQ-UI-029** (accessibility, Should, scripted wasmtest): CLEAR, PASTE, NO LOCK, song DELETE, router CLEAR and CLR ALL shall ask SURE? within 3 s, and after they run, one UNDO shall restore the previous state.

**Also verifies.** NFR-A11Y-012

**Acceptance criteria.**

```gherkin
Given I press CLEAR on a track
When I press it again within 3 s
Then the track is cleared and a toast names what was cleared
  And UNDO restores it
  And without the second press the action is cancelled
```

**Evidence (16 Dec 2026).** `test_uiseq` and `nopads.json` cover SURE?, cancel and UNDO (`notes/ui-fixes.md` R05). UNDO writes `RP.pat` and `RP.song` from the UI flow without `bulk_begin` / `bulk_end` (OI-23); a clean `rp_edit_restore_*` is a later task. A change of sound with encoder B has no SURE? or UNDO (OI-27). ADR 0019.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T3.4.4.2.a | SURE? and the UNDO buffer in the sequencer pages | UI-SEQ | UI-SEQ | scripted wasmtest | done |
| T3.4.4.2.b | Tests: `test_uiseq` and `nopads.json` | UI-SEQ | UI-SEQ | scripted wasmtest | done |
| T3.4.4.2.c | Move the restore into `rp_edit_restore_*` with `bulk_begin` / `bulk_end` (OI-23) | SEQ | SEQ | unit test | done |

### M4 · Effects and Mix

| | |
|---|---|
| **Goal** | Exactly two effects, a spring reverb and an optical levelling amplifier, and the mixer that feeds them. |
| **Exit criteria** | Both effects pass their unit tests; the mix bus stays within +/-1; the FX page controls everything. |
| **Status (16 Dec 2026)** | done. 7 of 7 stories done, 0 in progress, 0 ready, 0 deferred. 18 of 18 tasks done. |

#### E4.1 · Spring reverb

##### F4.1.1 · The tank

###### S4.1.1.1 · Splash into a spring

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-FX | functional | Must | M | unit test | done |

**Story.** As a player, I want a spring reverb with decay, tone and drip, so that struck notes get the boingy space of a Buchla-style spring.

**Requirements.**

- **REQ-FX-001** (functional, Must, unit test): The spring reverb shall have decay (RT60 0.5 - 6 s), tone, drip (dispersion and drive) and mix controls.
- **REQ-FX-002** (functional, Must, unit test): The spring shall take the mono send bus and add a stereo wet signal to the mix.

**Also verifies.** NFR-RT-001, NFR-PERF-001

**Acceptance criteria.**

```gherkin
Given an impulse on the send bus and SPRING MIX at 1
When SPRING DECAY goes from 0 to 1
Then the measured RT60 goes from about 0.5 s to about 6 s, monotonically
  And the response is dispersive: high and low frequencies arrive at different times (the 'drip' chirp), more so with DRIP up
  And TONE moves the wet signal from dark to bright
  And with silence in, the output decays to below -90 dBFS and never produces NaN or denormal slow-down
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Three springs at a reduced internal rate, with the chirp inside each loop. RT60 measured 0.51 / 0.93 / 1.71 / 3.21 / 5.95 s for labels 0.5 / 0.9 / 1.7 / 3.2 / 6.0 s (within 2 % at mid TONE, 10 % at any TONE); 1.90 s at all four sample rates. Chirp: 1 kHz arrives about 10 ms before 3.3 kHz. Silence: -141 dB 24 s after a burst. Bit-identical for any chunk size. **Cost: 521 instructions per sample at 44.1 kHz, above the design target** (R-01). **Nobody has listened to it** (OI-18) (`notes/fx.md`).

**Evidence (16 Dec 2026).** `test_spring`: RT60 within 2 % at mid TONE; 521 instructions per sample (38.5 ns at 44.1 kHz). Not yet heard (OI-18).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.1.1.1.a | Model the tank: dispersive all-pass chain plus feedback delay, with static buffers sized for 96 kHz | DSP-FX | FX | unit test | done |
| T4.1.1.1.b | Map DECAY to feedback so the RT60 spans 0.5 - 6 s at every sample rate | DSP-FX | FX | unit test | done |
| T4.1.1.1.c | Implement TONE and DRIP | DSP-FX | FX | unit test | done |
| T4.1.1.1.d | Test: RT60 at DECAY 0 / 0.5 / 1; stability with full-scale input; silence in gives silence out | DSP-FX | FX | unit test | done |

##### F4.1.2 · Per-track send

###### S4.1.2.1 · Send each track to the spring

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-FX | functional | Must | L | unit test | done |

**Story.** As a player, I want a send amount per track, so that I choose which parts are wet.

**Requirements.**

- **REQ-FX-003** (functional, Must, unit test): Each track shall have a send level to the spring (`RP_SEND`).

**Acceptance criteria.**

```gherkin
Given track 1 SEND at 0 and track 2 SEND at 1
When both play
Then only track 2 is heard in the spring
  And with SPRING MIX at 0 the output is identical to the dry mix
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** At MIX 0 the spring adds nothing at all (bit-exact, tested) (`notes/fx.md`).

**Evidence (16 Dec 2026).** `test_voice` `mixer`: per-track send; the send bus is mono.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.1.2.1.a | Sum the per-track sends into the mono send bus in `rp_voice_render` | DSP-FX | VOICE | unit test | done |
| T4.1.2.1.b | Test: send 0 is dry; mix 0 is dry | DSP-FX | FX | unit test | done |

#### E4.2 · Levelling amplifier

##### F4.2.1 · Optical compression

###### S4.2.1.1 · Glue the mix with a levelling amplifier

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-FX | functional | Must | M | unit test | done |

**Story.** As a player, I want an LA-2A style optical compressor with PEAK REDUCTION and GAIN, so that the mix is controlled and warm with two knobs.

**Requirements.**

- **REQ-FX-004** (functional, Must, unit test): The levelling amplifier shall have PEAK REDUCTION, GAIN (make-up), COMPRESS (about 3 : 1) and LIMIT modes, with a programme-dependent optical release.
- **REQ-FX-005** (functional, Must, unit test): The levelling amplifier shall be stereo-linked and report its gain reduction in dB.

**Acceptance criteria.**

```gherkin
Given COMP is ON in COMPRESS mode with a 1 kHz tone well above threshold
When the input rises by 9 dB
Then the output rises by about 3 dB (ratio about 3 : 1)
  And in LIMIT mode the ratio is clearly higher (at least 10 : 1 †)
  And the attack is about 10 ms † and the release has two stages: a fast first half, then a slow tail that is longer after long loud passages †
  And `rp_comp_gr_db()` reports the gain reduction and matches the measured reduction within 1 dB †
  And left and right get the same gain (stereo-linked)
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** COMPRESS 3.00 : 1, LIMIT 12.0 : 1, soft knee. Attack 9.4 ms (COMPRESS), 11.2 ms (LIMIT), no overshoot. Release after 1 s at 15 dB: 50 % in 80 ms, 90 % in 3.7 s. Programme-dependent: 90 % recovery in 0.22 s after a 100 ms burst, 4.5 s after 3 s. Stereo-linked. Make-up 0 to +24 dB with a gentle valve curve; output bounded at 1.75, so the master soft clip is still needed. Timing set from published behaviour of the type, not from a measured unit; not yet heard (`notes/fx.md`).

**Evidence (16 Dec 2026).** `test_comp`: attack, ratio, two-stage release; 157 instructions per sample (20 ns). The default is now PEAK RD 0.44 with MASTER 0.88, which gives a mean gain reduction of 2.5 dB on A01 (`notes/sound-qa.md`). Not heard yet (OI-18).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.2.1.1.a | Model the optical cell: fast attack, two-stage programme-dependent release | DSP-FX | FX | unit test | done |
| T4.2.1.1.b | Implement the gain computer for COMPRESS and LIMIT, and the make-up gain | DSP-FX | FX | unit test | done |
| T4.2.1.1.c | Test: static ratio in both modes; attack time; two-stage release; meter accuracy | DSP-FX | FX | unit test | done |

##### F4.2.2 · Bypass

###### S4.2.2.1 · Switch the compressor in and out silently

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-FX | functional | Must | L | unit test | done |

**Story.** As a player, I want to switch the levelling amplifier on and off without a click, so that I can compare while playing.

**Requirements.**

- **REQ-FX-006** (functional, Must, unit test): The levelling amplifier shall have a click-free on / off switch.

**Also verifies.** NFR-RT-003

**Acceptance criteria.**

```gherkin
Given a steady tone
When COMP ON toggles
Then the output has no step larger than the signal's own slope (cross-faded over at least 5 ms †)
  And when off, the output equals the input
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** 15 ms linear cross-fade. Toggled every 109 ms under a tone: largest step 0.0349 against the signal's own 0.0336. When out, the function returns at once: bit-exact (`notes/fx.md`).

**Evidence (16 Dec 2026).** `test_comp` (bypass and gain-reduction cross-over checks).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.2.2.1.a | Cross-fade the bypass | DSP-FX | FX | unit test | done |
| T4.2.2.1.b | Test: no discontinuity on toggle; off is transparent | DSP-FX | FX | unit test | done |

##### F4.2.3 · Only two effects

###### S4.2.3.1 · Exactly two effects, no more

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-FX | constraint | Must | L | inspection | done |

**Story.** As a owner, I want the effect section limited to the spring and the levelling amplifier, so that the instrument stays focused, as I asked.

**Requirements.**

- **REQ-FX-007** (constraint, Must, inspection): The firmware shall contain exactly two effects: a spring reverb and an LA-2A style levelling amplifier.

**Acceptance criteria.**

```gherkin
Given the `rp_fx` parameter list and the FX page
When I inspect them
Then the only effects are the spring reverb and the levelling amplifier
  And the master soft clip is a safety stage with no control, not a third effect
  And any further effect idea is in `docs/FUTURE-MODULES.md`, marked out of scope
```

**Evidence (16 Dec 2026).** Inspected on 16 Dec: `rp.h` has 9 effect parameters (`RP_FX_COUNT`), `rp_fx_params.c` and the FX page show two effects; no third effect in `main.c`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.2.3.1.a | Inspect `rp.h`, `main.c` and the FX page for any third effect at integration | DSP-FX | INTEGRATOR | inspection | done |

#### E4.3 · Mixer and master

##### F4.3.1 · Track mixer

###### S4.3.1.1 · Balance eight tracks

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DSP-FX | functional | Must | L | unit test | done |

**Story.** As a player, I want level and pan per track and a mixer view, so that I can balance the kit and place parts in stereo.

**Requirements.**

- **REQ-FX-008** (functional, Must, unit test): Each track shall have level and pan; pan is also a matrix destination.
- **REQ-UI-024** (functional, Must, scripted wasmtest): The FX page (K5) shall have SPRING, LEVELER and MIXER tabs.

**Acceptance criteria.**

```gherkin
Given a track with PAN at 0.5
When it plays
Then left and right are equal
  And PAN at 0 gives left only and at 1 right only, with constant power in between †
  And LEVEL at 0 is silent
  And the FX page MIXER tab shows the 8 levels with meters and the track numbers
```

**Evidence (16 Dec 2026).** `test_voice` `mixer`; `play.json` (peak 0.749, rms 0.1103).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.3.1.1.a | Level and pan with smoothing in `rp_voice_render` | DSP-FX | VOICE | unit test | done |
| T4.3.1.1.b | Write `rp_fx_params.c`: `RP_FX_PARAM[]` and `rp_fx_format` | DSP-FX | FX | unit test | done |
| T4.3.1.1.c | FX page: SPRING, LEVELER (with gain-reduction meter) and MIXER tabs | DSP-FX | UI-CORE | scripted wasmtest | done |

##### F4.3.2 · Master chain

###### S4.3.2.1 · Never clip, never click

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Must | M | scripted wasmtest | done |

**Story.** As a player, I want a master stage that keeps the output safe, so that no setting can produce harsh digital clipping or a burst.

**Requirements.**

- **REQ-PLATFORM-009** (functional, Must, scripted wasmtest): The master chain shall be: dry + spring, levelling amplifier, master level, soft clip; the output shall always stay within +/-1.

**Also verifies.** NFR-RT-001, NFR-RT-003

**Acceptance criteria.**

```gherkin
Given all 8 tracks at full level with the compressor's GAIN at maximum
When they play together
Then every output sample is within -1..+1
  And the chain order is: dry mix + spring, then the levelling amplifier, then master level, then a soft clip
  And `ST.peak_l` / `ST.peak_r` report decaying peaks for the meters
```

**Evidence (16 Dec 2026).** `torture.json` (everything dense) peaks at 0.996, below 1; `test_main` checks the soft clip. `loud.json` was not written; `torture.json` stands in for it.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T4.3.2.1.a | Write the master chain in `main.c` | PLATFORM | PLATFORM | scripted wasmtest | done |
| T4.3.2.1.b | Peak meters into `ST` | PLATFORM | PLATFORM | scripted wasmtest | done |
| T4.3.2.1.c | Script `torture.json` (everything dense and loud) peaks below 1 (changed 16 Dec: `loud.json` was not written) | PLATFORM | INTEGRATOR | scripted wasmtest | done |

### M5 · Ship

| | |
|---|---|
| **Goal** | Link everything, pass compliance, save and recall, work in a DAW, document it and submit it. |
| **Exit criteria** | `vibe-check` ends with PASSED; the project survives a restart; the manual, icon, package and video exist; the owner submits to the hub. |
| **Status (16 Dec 2026)** | in progress. 13 of 17 stories done, 2 in progress, 2 ready, 0 deferred. 56 of 67 tasks done (recounted 17 Dec 2026, ADR 0026). |

#### E5.1 · Platform integration

##### F5.1.1 · The four callbacks

###### S5.1.1.1 · Run on every host

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | compliance | Must | H | vibe-check | done |

**Story.** As a player, I want one firmware that runs in the plugin, the browser and on the hardware, so that I can use it wherever I work.

**Requirements.**

- **REQ-PLATFORM-010** (compliance, Must, vibe-check): The firmware shall implement the four SDK callbacks with `VIBE_PARALLEL_AUDIO` and work in one flow and in two.
- **REQ-PLATFORM-011** (constraint, Must, unit test): Audio shall be rendered in chunks of at most 32 frames (the control rate), split at event boundaries.
- **REQ-PLATFORM-012** (functional, Must, scripted wasmtest): Notes from the device's keys shall play the selected track; MIDI and DAW notes shall play the selected track (OMNI, the default) or the track of their channel (MULTI) (ADR 0020); bend and pressure are passed on.

**Also verifies.** NFR-RT-001, NFR-RT-002

**Acceptance criteria.**

```gherkin
Given the linked firmware
When the host calls init, event, audio and draw in one flow or in two flows
Then it behaves the same
  And `vibe_on_audio` writes every frame of both outputs for any block size of 1 - 256
  And audio is rendered in chunks of at most 32 frames, split at sequencer and keyboard events
  And `VIBE_PARALLEL_AUDIO` is declared and `vibe_notes(VIBE_NOTES | VIBE_NOTES_OWN_OCTAVE)` is called
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Skeleton with stubs: `vibe-check` PASSED. A private link of all real modules as they stood at 18:05 also linked, passed `vibe-check` and four scripts (torture peak 0.999, no NaN) - not a substitute for the integrator's run. MIDI channels 1 - 8 play tracks 1 - 8, channels 9 - 16 the selected track (ADR 0015, OI-14). Pitch bend is fixed at +/-2 semitones. The chunk loop is nested (ADR 0013) (`notes/platform.md`).

**Changed 16 Dec 2026.** The firmware keeps its own octave setting, so the host must not shift notes (`main.c`).

**Evidence (16 Dec 2026).** `test_main` (`note`, `cc`, `audio`, `gates`); `vibe-check` stage 1 does not yet check block sizes and sample rates ("to follow"), so the unit tests cover them (CON-004); `main.c` calls `vibe_notes(VIBE_NOTES | VIBE_NOTES_OWN_OCTAVE)`; MIDI is OMNI by default (ADR 0020).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.1.1.1.a | `vibe_on_init`: sample rate, core, voice, seq, keys, fx, store, daw, ui | PLATFORM | PLATFORM | scripted wasmtest | done |
| T5.1.1.1.b | `vibe_on_audio`: pop commands, the chunk loop, the master chain | PLATFORM | PLATFORM | scripted wasmtest | done |
| T5.1.1.1.c | `vibe_on_event`: FOCUS first, then UI, then notes / MIDI / transport buttons | PLATFORM | PLATFORM | scripted wasmtest | done |
| T5.1.1.1.d | `vibe_on_draw`: `rp_ui_draw`, `rp_store_tick`, `rp_daw_sync` | PLATFORM | PLATFORM | scripted wasmtest | done |
| T5.1.1.1.e | First full link: resolve every unresolved symbol and contract mismatch | PLATFORM | INTEGRATOR | inspection | done |

###### S5.1.1.2 · Play from any MIDI keyboard

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Should | M | scripted wasmtest | done |

**Story.** As a player with a MIDI keyboard on any channel, I want it to play without setup, so that I can start at once.

**Requirements.**

- **REQ-PLATFORM-019** (functional, Should, scripted wasmtest): MIDI shall be OMNI by default (every channel plays the selected track) with a MULTI mode in which channels 1 - 8 play tracks 1 - 8 and channels 9 - 16 the selected track. The mode is stored (`RP.keys.midi_mode`).
- **REQ-PLATFORM-021** (functional, Should, unit test): The sustain pedal (CC 64 and the pedal switch) shall hold notes; pedal up shall release them.

**Acceptance criteria.**

```gherkin
Given a MIDI keyboard on channel 3
When MIDI is OMNI
Then it plays the selected track
  And when MIDI is MULTI it plays track 3
  And the pedal holds notes and pedal up releases them
```

**Evidence (16 Dec 2026).** `test_main` (MULTI routing, `t_pedal`) passes. OMNI routing has no direct test (T5.1.1.2.c). `MIDI OMNI/MULTI` shows as a chip on KEYS. Supersedes ADR 0015 (ADR 0020). Closes OI-14.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.1.1.2.a | `track_of_channel` and the OMNI / MULTI switch in `main.c`; chip on KEYS | PLATFORM | PLATFORM | inspection | done |
| T5.1.1.2.b | Test: pedal and MULTI channels (`test_main`) | PLATFORM | PLATFORM | unit test | done |
| T5.1.1.2.c | Test: OMNI routing in `test_main` | PLATFORM | PLATFORM | unit test | done |

##### F5.1.2 · Storage

###### S5.1.2.1 · Keep my work

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Must | H | scripted wasmtest | done |

**Story.** As a player, I want my project to be saved by itself and to be there after a restart, so that I never lose a pattern.

**Requirements.**

- **REQ-PLATFORM-013** (functional, Must, scripted wasmtest): The project shall be saved automatically a short time after the last edit and loaded at start.
- **REQ-PLATFORM-014** (functional, Must, unit test): The stored format shall carry a version and a size check; an unreadable file falls back to the factory project.

- **REQ-PLATFORM-022** (functional, Should, scripted wasmtest): The saved project shall also hold the place on the screen (`RP.view`), the MIDI mode and MOTION.

**Also verifies.** NFR-RT-001

**Acceptance criteria.**

```gherkin
Given I edit a step and wait for the autosave delay
When the firmware restarts
Then the whole project (64 patterns with kits, song, keyboard, fx, tempo) is as I left it, including the saved place on the screen (`RP.view`), the MIDI mode and MOTION
  And a save followed by a load gives a byte-identical `RP`
  And a missing, short or corrupt file loads the factory project instead of crashing
  And storage is never called from the audio flow
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Head file plus one file per used pattern, each with magic, version, dimensions and CRC32 (ADR 0012). Autosave 3 s after the last edit, at most one write per draw. Round trip, truncation, version and 1000 fuzz cases pass under ASan / UBSan. The selected track is not saved (`notes/platform.md`).

**Changed 16 Dec 2026.** The head file also stores the view, the MIDI mode (keys byte 10) and MOTION (keys byte 11); `rp_keys_cfg` has no reserve byte left.

**Evidence (16 Dec 2026).** `test_store` (`random_project`, `valid_project`, `boot`, corrupt-file cases, 1000-case fuzz). `vibe-check` restarted with 34 own files and no error. `store.json` was not written.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.1.2.1.a | Design the file format: header (magic, version, sizes) plus chunks small enough for one draw call | PLATFORM | PLATFORM | inspection | done |
| T5.1.2.1.b | `rp_store_save` / `_load` / `_init` / `_tick` with the dirty flag | PLATFORM | PLATFORM | unit test | done |
| T5.1.2.1.c | Spread a large save over several draw calls so `draw_max_ms` stays low | PLATFORM | PLATFORM | scripted wasmtest | done |
| T5.1.2.1.d | Restart with the same store folder (covered by `vibe-check` restart with 34 own files and by `test_store`; changed 16 Dec: no `store.json`) | PLATFORM | INTEGRATOR | scripted wasmtest | done |
| T5.1.2.1.e | Test: truncated and corrupt files fall back to the factory project | PLATFORM | PLATFORM | unit test | done |

##### F5.1.3 · DAW parameters, mixer and Editor

###### S5.1.3.1 · Automate it from the DAW

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Should | M | vibe-check | done |

**Story.** As a DAW user, I want the main parameters, the mixer and an Editor view in my DAW, so that I can automate and mix it like any plugin.

**Requirements.**

- **REQ-PLATFORM-015** (functional, Should, vibe-check): The firmware shall expose per-track DAW parameters with permanent ids, the SDK mixer ids for 8 tracks, and Editor groups.
- **REQ-PLATFORM-016** (compliance, Must, inspection): The firmware shall contain no controller-specific code.

**Acceptance criteria.**

```gherkin
Given the plugin in a DAW
When I open the parameter list
Then each track exposes its most performable parameters (those with `daw = 1`) with permanent ids
  And the mixer ids `mix_<n>_level`, `mix_<n>_pan`, `mix_<n>_mute`, `mix_<n>_solo` and `mix_select` exist for n = 1..8
  And a change from the DAW changes `RP`, and a change on the device is reported back with `vibe_param_set`
  And the Editor shows the parameters in named groups
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** Ids: `t<n>_<id>` per track, the mixer ids, `fx_<id>`, `tempo`. 14 parameters per track are flagged for the DAW; the host limit is 256 parameters in all. Track parameters address the open pattern's kit, so automation follows pattern changes (`notes/platform.md`, `notes/voice.md`).

**Evidence (16 Dec 2026).** `rp_daw.c` registers parameters; `vibe-check`: no storage or logging in the audio path, 9 Editor cards.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.1.3.1.a | Build the `vibe_param` list from `RP_PARAM[]` (`daw = 1`) and the fx table | PLATFORM | PLATFORM | vibe-check | done |
| T5.1.3.1.b | Mixer ids and `mix_select` | PLATFORM | PLATFORM | vibe-check | done |
| T5.1.3.1.c | `rp_daw_event` (host to RP) and `rp_daw_sync` (RP to host, a few per call) | PLATFORM | PLATFORM | scripted wasmtest | done |
| T5.1.3.1.d | Editor groups and cards | PLATFORM | PLATFORM | demo | done |

##### F5.1.4 · Factory content as data

###### S5.1.4.1 · Change the factory content without touching code

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | maintainability | Must | H | unit test | done |

**Story.** As a developer or the owner, I want the factory sounds, patterns, demo song and a fresh project's settings to be text files, so that I change content by editing data, and code cannot build content again.

**Requirements.**

- **REQ-PLATFORM-024** (maintainability, Must, unit test): The factory sound library, the empty pattern, the factory patterns, the song and a fresh project's settings shall be text in `data/factory/`. The build shall turn them into store files with `rp_store.c`'s own writer and build them into the `.wasm` as a generated table that is never committed. `rp_factory_load()` shall load them with the loader of a saved project. No C code shall build content or set those settings (`CLAUDE.md` rule 1; ADR 0026 states the platform constraint).
- **REQ-PLATFORM-025** (maintainability, Must, unit test): The content shall survive a round trip: the embedded files, loaded and saved with the normal writer, give the same bytes; the text, built, written back from the bytes and built again, gives the same bytes.
- **REQ-PLATFORM-026** (maintainability, Must, unit test): A guard in `tools/test.sh` shall fail when content or a fresh-project setting comes back into C, when a generated file is tracked by git, when the data does not rebuild to the same bytes, or when a test other than the tests of the content reads the factory data.

**Also verifies.** NFR-MAINT-001, NFR-MAINT-002, NFR-MAINT-003

**Acceptance criteria.**

```gherkin
Given the last commit whose rp_factory.c built the content in C (8ccd626)
When the firmware boots from data/factory instead
Then the fresh project (all of RP, 694 336 bytes) and the 29 library sounds are bit-identical
  And 58 sound renders (notes 48 and 72), the MOTM loop (20 s) and the whole MOTM FULL song from a fresh PLAY (190 s) are bit-identical
Given the embedded factory files
When they are loaded and saved with rp_store_save
Then every saved file equals its embedded file, byte for byte, and no other file is saved
Given a builder call, a table, a tempo or a song setting written into rp_factory.c or rp_core.c, or a value into rp_pattern_init
When tools/test.sh runs
Then the content guard fails and names the file and the line
```

**Evidence (17 Dec 2026).** `test_content` (round trip, the empty pattern, names, a second boot, the pin of `RP` and the library); `tools/factory/guard.sh` clean on the tree and 11 findings on the old firmware; `factory.py check`; the bit-identity runs (60 render hashes and the fresh project against `8ccd626`); `tools/test.sh` ALL PASSED. Native tests start from `tests/fixtures/factory`, scripts from `tests/fixtures/project`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.1.4.1.a | ADR 0026: the platform constraint (a package cannot ship data files) and the decision, before the code | DOCS | INTEGRATOR | inspection | done |
| T5.1.4.1.b | The text format and `tools/factory/factory.py` (standard library only): read, check every name against the firmware's tables, write back | PLATFORM | INTEGRATOR | unit test | done |
| T5.1.4.1.c | `tools/factory/rpfac.c` linked with `rp_store.c`; store kinds 3 (sound library) and 4 (empty pattern), append-only; `rp_store_load_files()` | PLATFORM | INTEGRATOR | unit test | done |
| T5.1.4.1.d | `rp_factory.c` loads only; `rp_core_init()` and `rp_pattern_init()` set no values; `build/gen/rp_factory_data.c` generated | PLATFORM | INTEGRATOR | unit test | done |
| T5.1.4.1.e | Move the content mechanically (`tools/factory/extract.c`, one-off) and prove bit-identity | QA | INTEGRATOR | unit test | done |
| T5.1.4.1.f | `test_content`: round trip, empty slots, names, second boot, the pin | QA | INTEGRATOR | unit test | done |
| T5.1.4.1.g | The content guard in `tools/test.sh` | QA | INTEGRATOR | unit test | done |
| T5.1.4.1.h | Tests on their own data: `tests/fixtures/factory` (native tests through `run.sh`), `tests/fixtures/project` (scripts) | QA | INTEGRATOR | unit test | done |
| T5.1.4.1.i | `tools/build.sh`, `run.sh`, the render tools and CI run the generator; one command builds a clean checkout | PLATFORM | INTEGRATOR | scripted wasmtest | done |
| T5.1.4.1.j | `docs/CONTENT.md`, `ARCHITECTURE.md` (content pipeline), README, playbook | DOCS | INTEGRATOR | inspection | done |

###### S5.1.4.2 · Make it on the instrument, ship it as data

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | functional | Should | M | scripted wasmtest | done |

**Story.** As the owner, I want to make a demo on the instrument and turn it into factory content with one command, so that factory content is made by playing, not by typing.

**Requirements.**

- **REQ-PLATFORM-027** (functional, Should, scripted wasmtest): A project saved by the firmware (a store folder, or the phone player's storage as JSON) shall export to the `data/factory` text format with the firmware's own loader, and that text shall build back to the saved files, byte for byte.

**Also verifies.** NFR-MAINT-001

**Acceptance criteria.**

```gherkin
Given the factory project, edited through two DAW parameters and saved by the host's SAVE into a store folder
When factory.py verify-export reads that folder
Then the exported text builds to every saved file, byte for byte
  And at least one saved file differs from the factory's (the edit is in the export)
```

**Evidence (17 Dec 2026).** `tools/test.sh` "content export" (`tests/content/edit-and-save.json`: 21 saved files, byte for byte); the phone player's JSON form checked by hand (21 files). VIBE FM VST keeps the files inside the DAW project; the SDK has no way to read them out (`docs/CONTENT.md` section 6).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.1.4.2.a | `factory.py export` and `verify-export` (store folder or phone JSON) | PLATFORM | INTEGRATOR | unit test | done |
| T5.1.4.2.b | The content export test in `tools/test.sh` | QA | INTEGRATOR | scripted wasmtest | done |
| T5.1.4.2.c | How to get a saved project out of the phone player, the hardware and a script (`docs/CONTENT.md` section 6) | DOCS | INTEGRATOR | inspection | done |

#### E5.2 · Compliance and performance

##### F5.2.1 · vibe-check

###### S5.2.1.1 · Pass the hub's check

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | compliance | Must | H | vibe-check | done |

**Story.** As a owner, I want `vibe-check` to pass, so that the firmware can be submitted to the hub and trusted on the hardware.

**Requirements.**

- **REQ-QA-005** (compliance, Must, vibe-check): `vibe-check` shall end with PASSED on the release build.

**Also verifies.** NFR-COMP-001

**Acceptance criteria.**

```gherkin
Given `build/red-panel.wasm`
When I run `node sdk/tools/vibe-check.mjs build/red-panel.wasm`
Then the last line is `PASSED`
  And there are no forbidden imports, no NaN, no storage or logging in the audio path and no block over budget at start
  And the touch hints report an answering tab row and reported encoder positions
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** PASSED on three private builds so far (PLATFORM skeleton, UI-CORE, and PLATFORM's private link of all modules at 18:05). The integrator's official run on `build/red-panel.wasm` is still to come.

**Evidence (16 Dec 2026).** `build/test-logs/build.log`: `vibe-check` PASSED on 16 Dec (stage 1: HOME ok, touch tab row answers 7 of 8, buttons 16 of 18, 60 s fuzz ok, no NaN, 9 Editor cards). The extension check was skipped (WABT missing) and block sizes and sample rates are "to follow".

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.2.1.1.a | Run `vibe-check` on the first linked build and file each failure to its owner | QA | INTEGRATOR | vibe-check | done |
| T5.2.1.1.b | Fix failures until PASSED; paste the final report into `notes/integration.md` | QA | INTEGRATOR | vibe-check | done |

##### F5.2.2 · CPU budget

###### S5.2.2.1 · Leave headroom on the hardware

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | performance | Must | H | vibe-check | done |

**Story.** As a player, I want 8 voices and both effects to run without drop-outs, so that it is safe on stage.

**Requirements.**

- **REQ-QA-006** (performance, Must, vibe-check): The CPU cost of 8 voices plus both effects shall be measured and kept within the budget in NFR-PERF-001.

**Also verifies.** NFR-PERF-001

**Acceptance criteria.**

```gherkin
Given all 8 tracks playing dense patterns with FOLD, WOOD and both effects on
When `vibe-check` measures CPU
Then the 99.9th percentile block time is at most 25 % † of a 128-frame block on the build machine
  And no per-sample `vd_pow`, `vd_exp2` or `vd_tanh` chain remains where a per-chunk value would do
  And each DSP module states its cost per voice per sample in its notes file
```

**Evidence (16 Dec 2026).** `vibe-check` CPU line (Node / V8 on the build machine): mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % of a 128-frame block. Longest block 9 - 11 %. No device number exists (OI-10).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.2.2.1.a | Script `stress.json`: 8 dense tracks, everything on (deferred to the owner's device test: `torture.json` is the dense case and measured 1.4 % cpu) | QA | INTEGRATOR | scripted wasmtest | deferred |
| T5.2.2.1.b | Record the `vibe-check` CPU line (mean, 99.9th percentile, peak) in `notes/integration.md` | QA | INTEGRATOR | vibe-check | done |
| T5.2.2.1.c | If over budget: profile per module and cut (fewer wood resonators, cheaper folder) (not needed: 99.9th percentile 5.9 - 10.7 % against a 25 % budget) | QA | INTEGRATOR | vibe-check | deferred |

##### F5.2.3 · Independent reviews and fix waves

###### S5.2.3.1 · Have the audio engine reviewed

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | compliance | Should | M | inspection | done |

**Story.** As the owner, I want a reader who did not write the audio code to look for faults, so that bugs are found before the hub finds them.

**Requirements.**

- **REQ-QA-007** (compliance, Should, inspection): The audio engine shall be reviewed by a separate agent, every finding shall get a resolution (fixed, verified already fixed, or deferred with a reason), and the gate shall pass after the fixes.

**Acceptance criteria.**

```gherkin
Given a read-only review of the audio engine
When the findings are triaged
Then each has a resolution in `notes/review-audio.md`
  And the gate is green after the fix wave
```

**Evidence (16 Dec 2026).** `notes/review-audio.md`: 13 findings (A1 - A13). Resolution: 10 FIXED, 1 VERIFIED ALREADY FIXED, 2 DEFERRED (A10 DAW automation addresses the open pattern's kit: OI-20; A11 NaN recovery re-initialises the spring and leveller in the audio flow: OI-21). Fix wave commit 0d79d10.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.2.3.1.a | Review the audio engine (read-only) | QA | INTEGRATOR | inspection | done |
| T5.2.3.1.b | Fix wave: A1 - A9 and A13; verify A12 | QA | INTEGRATOR | unit test | done |
| T5.2.3.1.c | Close A10 and A11 (deferred to the next sprint; see OI-20 and OI-21) | QA | INTEGRATOR | unit test | deferred |

###### S5.2.3.2 · Have the user interface reviewed

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| QA | compliance | Should | M | inspection | done |

**Story.** As a player, I want the screens reviewed against the house rules and the accessibility rules, so that the interface is usable without pads and without colour.

**Requirements.**

- **REQ-QA-008** (compliance, Should, inspection): The user interface shall be reviewed by a separate agent against the UI guide and NFR-A11Y; every finding shall be fixed or listed as an open issue.

**Acceptance criteria.**

```gherkin
Given a read-only review of the interface with screenshots
When the findings are fixed
Then each of the 24 findings is marked FIXED in `notes/ui-fixes.md`
  And `nopads.json`, `box-locks.json` and the flash check pass
```

**Evidence (16 Dec 2026).** `notes/review-ui.md`: 24 findings (R01 - R24). `notes/ui-fixes.md`: all 24 FIXED. Fixed items include the F1 LOCK latch (OI-19), MOTION, the legend strip, SHIFT latch, SURE? / UNDO, the touch keyboard, FOCUS reach and `RPC_BLACK`.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.2.3.2.a | Review the interface with screenshots (read-only) | QA | INTEGRATOR | inspection | done |
| T5.2.3.2.b | Fix wave: R01 - R24 | UI-CORE | UI-CORE | scripted wasmtest | done |
| T5.2.3.2.c | Re-run the tours and `nopads.json` after the fixes | QA | INTEGRATOR | scripted wasmtest | done |

#### E5.3 · Documentation

##### F5.3.1 · Operator manual

###### S5.3.1.1 · Learn it from the manual

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | usability | Must | M | inspection | in progress |

**Story.** As a new player, I want an operator manual in plain language, so that I can learn the instrument without reading code.

**Requirements.**

- **REQ-DOCS-007** (functional, Must, inspection): An operator manual shall be delivered as `docs/OPERATOR-MANUAL.md`, covering every page, the sequencer, the matrix, the keyboard mode, the effects and play without pads.
- **REQ-DOCS-008** (usability, Should, inspection): The manual's parameter reference shall be generated from, or checked against, `RP_PARAM[]` and `RP_FX_PARAM[]`.

**Also verifies.** NFR-DOC-001, NFR-DOC-002, NFR-DOC-003

**Acceptance criteria.**

```gherkin
Given `docs/OPERATOR-MANUAL.md`
When I read it
Then it has a summary box, a quick start ('sound in 60 seconds'), one chapter per page of the UI, the sequencer and song mode, the matrix, the keyboard mode, both effects, a 'without pads' chapter and a parameter reference
  And every control name matches the screen exactly
  And it meets the document accessibility rules (NFR-DOC-001 to NFR-DOC-003)
  And it names inspirations only as inspirations
```

**Evidence (16 Dec 2026).** `docs/OPERATOR-MANUAL.md` (2044 lines, 13 chapters, each with an "In short" box; sections 10.4 to 10.6 and the song rows added 17 Dec, S5.3.1.2; sections 6.9 and 6.10 and the NOISE and FUNCTION pictures added 17 Dec, S1.6.11.3), `docs/QUICKSTART.md`, 45 screenshots in `docs/img/manual/` with alt text, parameter tables written row by row from `RP_PARAM[]` and `RP_FX_PARAM[]`. `notes/manual.md` lists 17 inconsistencies; three need a decision (OI-27, OI-28, OI-29). The readability pass against NFR-DOC (T5.3.1.1.f) is not done.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.3.1.1.a | Outline the manual from the final `rp_ui*.c` help rows and the notes files | DOCS | MANUAL | inspection | done |
| T5.3.1.1.b | Write the quick start and one chapter per page | DOCS | MANUAL | inspection | done |
| T5.3.1.1.c | Write the sequencer, song mode and 'without pads' chapters | DOCS | MANUAL | inspection | done |
| T5.3.1.1.d | Write the parameter reference from the descriptor tables | DOCS | MANUAL | inspection | done |
| T5.3.1.1.e | Add screenshots from wasmtest with alt text | DOCS | MANUAL | inspection | done |
| T5.3.1.1.f | Readability pass against NFR-DOC-001 to NFR-DOC-003 | DOCS | MANUAL | inspection | ready |

###### S5.3.1.2 · Play MOTM FULL and the 606-style kit from the manual

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | usability | Should | L | inspection | done |

**Story.** As a player, I want exact steps to play the two factory pieces, and a plain account of the kit, so that I can start them without reading code or losing the second piece by accident.

**Requirements.**

- **REQ-DOCS-012** (usability, Should, inspection; changed 17 Dec 2026, ADR 0024): The manual shall give numbered steps, with every key name verified against `rp_ui_seq.c`, to play MOTM FULL (SONG on, PLAY); say that the factory song loads only into a fresh project and how to get one; describe exactly what F5 END does; keep A04 as the one-bar loop; explain the velocity sweep in one plain paragraph; and give each kit voice's known miss in an honest table.
- **REQ-DOCS-013** (compliance, Should, inspection; changed 17 Dec 2026, ADR 0024 and ADR 0025): The counts of factory content (29 sounds, A01 and banks C and D with 20 patterns in use, a 19-row song, 57 parameters per sound) shall be the same in every document, and a script shall check that the relative links and image paths in `docs/` resolve.

**Also verifies.** NFR-DOC-001, NFR-DOC-002, NFR-DOC-003

**Acceptance criteria.**

```gherkin
Given docs/OPERATOR-MANUAL.md and docs/QUICKSTART.md
When I follow "Play it" (10.5) with F1 SONG, then "Play it from row 08" (10.4)
Then each step names a control that exists on that tab (K6, PATTERN, SONG, F5 BPM/PAT, F6 GO, F1 SONG, PLAY, STOP, DATA) and gives its result
  And the F5 END rules match the code: pressing it clears every END and sets one on the row unless that row had it
  And no document names the style reference's artist or track
Given the six documents that state counts
When the counts are grepped
Then they agree: 36 sounds, 26 song rows, 57 parameters, banks A to D
```

**Changed 17 Dec 2026 (ADR 0024).** LANTERN was removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song. The manual now has one song (10.5, "Play it": K6, SONG tab, F1 SONG, PLAY), the END rules for one END, BPM/PAT on by default (5.7, 10.4) and the counts 29 sounds, 23 patterns, 19 rows, 57 parameters. The criteria above read accordingly; the STOP-twice warning is gone, because a second STOP now rewinds to MOTM FULL's start. Screenshots `seq-song`, `seq-song-playing` and the new `seq-song-end` regenerated and looked at; `seq-song-row8` deleted. The pictures after the SONG section show A01 again (they showed B01).

**Evidence (17 Dec 2026).** `docs/OPERATOR-MANUAL.md` sections 4.8, 5.7, 7.5, 7.6, 10.1, 10.3 to 10.6 and 13; `docs/QUICKSTART.md` (two recipes); the three screenshots `seq-song`, `seq-song-playing` (now the real rows) and the new `seq-song-row8`, regenerated with `docs/manual-shots/gen_shots.py` and looked at. A link and image-path check ran over `docs/` and `README.md`: all resolve. Not tried on a device or in the plugin.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.3.1.2.a | Real song table, LANTERN section, MOTM FULL steps, F5 END rules, the kit section | DOCS | MANUAL | inspection | done |
| T5.3.1.2.b | Quickstart recipes and README / SUBMISSION counts | DOCS | MANUAL | inspection | done |
| T5.3.1.2.c | Regenerate the three song screenshots and add `seq-song-row8` to `gen_shots.py` and `copy.sh` | DOCS | MANUAL | scripted wasmtest | done |
| T5.3.1.2.d | Check counts by grep and links by script | DOCS | MANUAL | inspection | done |
| T5.3.1.2.e | Take LANTERN out of the manual, quick start, README and submission; the new MOTM FULL steps; BPM/PAT on by default; the counts; regenerate the song screenshots (`seq-song-end` replaces `seq-song-row8`) and look at them | DOCS | MANUAL | inspection | done |

##### F5.3.2 · Engineering record

###### S5.3.2.1 · Leave a record others can learn from

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | usability | Should | L | inspection | done |

**Story.** As a SDK maintainer or future contributor, I want notes, ADRs and SDK feedback from the build, so that the next project starts further ahead.

**Requirements.**

- **REQ-DOCS-009** (compliance, Should, inspection): Each agent shall leave `notes/<module>.md`; SDK feedback shall be collected in `docs/playbook/engineering-feedback.md`.

**Acceptance criteria.**

```gherkin
Given the repository at release
When I open `notes/`, `docs/adr/` and `docs/playbook/engineering-feedback.md`
Then each agent has a notes file (built, decisions, gaps, CPU)
  And each contract decision has an ADR
  And SDK friction found during the build is listed with a suggested fix
```

**Evidence (16 Dec 2026).** `docs/playbook/engineering-feedback.md` now holds the contract and platform feedback from the notes (EF-45 and on); resolved items are marked.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.3.2.1.a | Seed `engineering-feedback.md` from the scaffold and the SDK documents | DOCS | DOCS | inspection | done |
| T5.3.2.1.b | Fold `notes/*-contract.md` into ADRs and engineering feedback | DOCS | INTEGRATOR | inspection | done |

#### E5.4 · Release

##### F5.4.1 · Icon

###### S5.4.1.1 · Give it a face in the library

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| ART | compliance | Must | L | inspection | done |

**Story.** As a hub visitor, I want an icon that reads at small size, so that I recognise THE RED PANEL in the library and on the hub.

**Requirements.**

- **REQ-ART-003** (compliance, Must, inspection): The firmware shall ship an original `icon.png` (16 : 9, 960 x 540, at most 1 MB).

**Acceptance criteria.**

```gherkin
Given `firmware/red-panel/icon.png`
When I inspect it
Then it is 16 : 9 (960 x 540), at most 1 MB, with one strong motif (the opossum on the red panel) and little or no text
  And it is original artwork
```

**Reported at hand-over (before the fix waves; the Evidence line below is current).** `icon.png` exists: 960 x 540, 97 kB. The opossum is generated from the same drawing code as on the device. It carries a small silk-screened 'THE RED PANEL' (`notes/art.md`; OI-12).

**Evidence (16 Dec 2026).** `firmware/red-panel/icon.png` is 960 x 540, 96 KB (limit 1 MB). The text in it is OI-12.

**Changed 18 Dec 2026.** The icon is drawn by `python3 tools/art/art.py icon` from `data/art/possum/` (the same drawing as the 88 px mascot, large, and the setting and lettering as data; ADR 0027): 960 x 540, 71 KB. `art.py check` fails when `icon.png` is not what the data gives.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.4.1.1.a | Produce `icon.png` (opossum on the red panel) from the mascot's own drawing (since 18 Dec 2026: `tools/art/art.py icon` from `data/art/possum/`, ADR 0027) | ART | ART | inspection | done |
| T5.4.1.1.b | Check size, ratio and legibility at tile size | ART | INTEGRATOR | inspection | done |

##### F5.4.2 · Package

###### S5.4.2.1 · Install it by drag and drop

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | compliance | Must | L | demo | in progress |

**Story.** As a player, I want one zip I can drop onto the plugin, so that installing takes seconds.

**Requirements.**

- **REQ-PLATFORM-017** (compliance, Must, inspection): The release shall be one `.zip` with a correct `firmware.json`; sources carry SPDX `GPL-3.0-or-later` lines.

**Also verifies.** NFR-COMP-002, NFR-COMP-003

**Acceptance criteria.**

```gherkin
Given `build/red-panel.zip`
When I drop it onto the VIBE FM VST window or load it in the emulator
Then THE RED PANEL starts and plays
  And `firmware.json` has name, version, author, description and licence `GPL-3.0-or-later`
  And every source file has an SPDX line and the repository has the licence text and the SDK notice
```

**Evidence (16 Dec 2026).** `README.md` and `firmware.json` (version 0.1.0) exist. There is no `LICENSE` file, no git tag, and 9 helper scripts lack an SPDX line (T5.4.2.1.e).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.4.2.1.a | Write `README.md` (front page) | PLATFORM | PLATFORM | inspection | done |
| T5.4.2.1.b | Add `LICENSE` (the GPL-3.0 text) | PLATFORM | INTEGRATOR | inspection | ready |
| T5.4.2.1.c | Scan sources for SPDX lines and for product names used as anything but inspirations | PLATFORM | INTEGRATOR | inspection | done |
| T5.4.2.1.d | Set the release version in `firmware.json`; tag the commit | PLATFORM | INTEGRATOR | inspection | ready |
| T5.4.2.1.e | Add an SPDX line to the 9 helper files that lack one (`tests/native/mkshim.sh`, `run.sh`, `wasmcheck.sh`, `tools/private-build.sh`, `tools/render/try.sh`, `art/zoom.js`, `art/build-preview.sh`, `art/test.sh`, and the notice in `vd_native.c` stays) | INTEGRATOR | INTEGRATOR | inspection | done |

##### F5.4.3 · Hub submission

###### S5.4.3.1 · Enter the VIBE Box Challenge

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| PLATFORM | compliance | Must | H | demo | ready |

**Story.** As a owner, I want the firmware submitted to the hub before the deadline, so that it counts for the challenge.

**Requirements.**

- **REQ-PLATFORM-018** (compliance, Must, demo): The release shall be submitted to the hub by the owner before the challenge deadline; the swarm prepares everything but the submission itself.

**Acceptance criteria.**

```gherkin
Given a release that passed the quality gate
When the owner submits it at the hub with the owner's own account
Then the submission is in before the challenge deadline, 27 Dec 2026
  And `fmhub.json` links the video
  And the integrator has handed the owner one short checklist: zip, icon, description, video link, licence
```

**Evidence (16 Dec 2026).** Nothing done yet: `fmhub.json` is not written. Needs the owner (OI-04, OI-06).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.4.3.1.a | Write `fmhub.json` | PLATFORM | INTEGRATOR | inspection | ready |
| T5.4.3.1.b | Confirm the deadline: the owner states 27 December from the contest page (OI-06) | PLATFORM | OWNER | inspection | done |
| T5.4.3.1.c | Prepare the one-page submission checklist for the owner | PLATFORM | INTEGRATOR | inspection | ready |
| T5.4.3.1.d | Submit at thefirmwarehub.com (owner's account) | PLATFORM | OWNER | demo | ready |

##### F5.4.4 · Sixty-second video

###### S5.4.4.1 · Show it in one minute

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | usability | Should | M | demo | ready |

**Story.** As a hub visitor, I want a 60-second video, so that I understand the instrument before I install it.

**Requirements.**

- **REQ-DOCS-010** (usability, Should, demo): A 60-second video shall show start, first sound, sequencer, one performance trick and play without pads.

**Also verifies.** NFR-A11Y-003

**Acceptance criteria.**

```gherkin
Given the video
When I watch it
Then in about 60 seconds it shows: start, the first sound, the sequencer, one performance trick (pad-toggled routes), and play without pads
  And it needs no speech to be understood
  And it has no flashing faster than 2 Hz
```

**Evidence (16 Dec 2026).** Not started. Needs the owner (OI-05).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T5.4.4.1.a | Write the shot list and a wasmtest script that performs it (audio + screenshots) | DOCS | INTEGRATOR | scripted wasmtest | ready |
| T5.4.4.1.b | Record and cut the video (needs the owner or a screen-capable host) | DOCS | OWNER | demo | ready |

### M6 · Stretch

| | |
|---|---|
| **Goal** | Other modules, for consideration only if time allows. Nothing here may delay M0 - M5. |
| **Exit criteria** | No exit criteria: every item is optional. See `docs/FUTURE-MODULES.md`. |
| **Status (16 Dec 2026)** | done. 1 of 2 stories done, 0 in progress, 0 ready, 1 deferred. 1 of 4 tasks done. |

#### E6.1 · Future modules

##### F6.1.1 · Candidate list

###### S6.1.1.1 · Know what could come next

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| DOCS | functional | Should | L | inspection | done |

**Story.** As a owner, I want a ranked list of further modules and how each would fit, so that I can pick the next step quickly if time is left.

**Requirements.**

- **REQ-DOCS-011** (functional, Should, inspection): A ranked list of candidate modules shall be kept in `docs/FUTURE-MODULES.md`; none is in scope unless the owner says so.

**Acceptance criteria.**

```gherkin
Given `docs/FUTURE-MODULES.md`
When I read the table
Then each candidate has value, effort, risk, a rank, and one line on how it fits the contract (source, destination, parameters, CPU)
  And anything that would be a third effect is marked out of scope under the two-effects rule
```

**Evidence (16 Dec 2026).** `docs/FUTURE-MODULES.md`, checked against the final contract on 16 Dec 2026.

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T6.1.1.1.a | Write `docs/FUTURE-MODULES.md` | DOCS | DOCS | inspection | done |

##### F6.1.2 · First stretch module

###### S6.1.2.1 · Add one more module if there is time

| Domain | Type | Priority | Risk | Verification | Status |
|---|---|---|---|---|---|
| MOD | functional | Could | M | unit test | deferred |

**Story.** As a owner, I want the top-ranked candidate built only when M0 - M5 are done, so that stretch work never puts the release at risk.

**Requirements.**

- **REQ-MOD-009** (constraint, Could, inspection): Stretch modules shall be started only after M5 is complete and with the owner's approval.

**Acceptance criteria.**

```gherkin
Given M5's exit criteria are met and at least 4 hours remain before the deadline
When the owner approves one candidate
Then it is built behind the contract (append-only parameters, new source or destination) with unit tests
  And the quality gate is green again before it is committed
  And otherwise nothing from M6 is started
```

**Evidence (16 Dec 2026).** Deferred: M6 starts only when M5 is done (CON-015).

| Task | What | Domain | Owner | Verification | Status |
|---|---|---|---|---|---|
| T6.1.2.1.a | Ask the owner for a go / no-go with the top three candidates | MOD | INTEGRATOR | inspection | deferred |
| T6.1.2.1.b | Design note: contract changes needed (append-only) | MOD | INTEGRATOR | inspection | deferred |
| T6.1.2.1.c | Build and unit-test the module | MOD | VOICE | unit test | deferred |

## 8. Non-functional requirements

These apply across the whole product. Each has an ID, a priority and a way to verify it. "Checked in" lists the
stories whose acceptance criteria exercise it. Accessibility is a first-class requirement: the owner builds accessibility
software for neurodivergent users, and the VIBE Box has neither pads nor keys.

### Performance

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-PERF-001** | **CPU budget.** Eight voices plus both effects fit comfortably on one Cortex-A53 core. Design target: about 150 instructions per voice per sample or fewer. Measured target: 99.9th percentile block time at most 25 % † of a 128-frame block in `vibe-check` on the build machine. **Measured 16 Dec:** mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % (Node / V8). No device budget is published yet (OI-10). | Must | vibe-check; module notes | S1.6.1.1, S4.1.1.1, S5.2.2.1 |
| **NFR-PERF-002** | **Draw time.** `draw_max_ms` reported by `wasmtest` is at most 5 ms †. | Must | scripted wasmtest | S0.3.2.1 |
| **NFR-PERF-003** | **Sample-rate independence.** Pitch, tempo, envelope times, decay times and filter tuning are the same at 44.1 kHz, 48 kHz and 96 kHz. Nothing assumes 48 kHz or a block of 128. | Must | unit test at three rates | S1.1.1.2, S1.1.3.1, S3.1.1.1 |

### Real-time safety

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-RT-001** | **Audio path.** `vibe_on_audio` and everything it calls: no storage, no logging, no drawing, no lights, no unbounded loops, no NaN or infinity, denormals flushed in feedback paths, every frame of both outputs written, output within +/-1. | Must | vibe-check; code review | S4.1.1.1, S4.3.2.1, S5.1.1.1, S5.1.2.1 |
| **NFR-RT-002** | **Two-flow thread safety.** `RP` is written only by the control flow, `ST` only by the audio flow. Shared fields are 32 bits or less. Requests cross through the command ring. Neither flow read-modify-writes the other's data. The control flow never waits for the audio flow. The firmware also works when the host uses one flow. | Must | code review; vibe-check | S0.2.3.1, S5.1.1.1 |
| **NFR-RT-003** | **No clicks.** Note on, note off, voice steal, parameter change, pattern change, mute, bypass and all-notes-off cause no audible discontinuity. Parameters are smoothed or interpolated per chunk. | Must | unit test; listening test | S1.4.1.2, S1.6.1.1, S4.2.2.1, S4.3.2.1 |
| **NFR-RT-004** | **Sample-accurate events.** Sequencer and arpeggiator events land within +/-1 sample of their ideal time, for any block size. | Must | unit test | S2.2.1.1, S3.1.1.1 |

### Accessibility of the instrument

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-A11Y-001** | **Colour independence.** No state or meaning is carried by colour alone. On / off, selected, muted, locked, playing, track identity and trig type each have a second cue: shape, text, number, position or brightness. | Must | inspection of greyscale screenshots | S2.1.2.1, S2.2.3.1, S2.3.2.1, S2.3.4.1, S3.2.2.1, S3.3.2.1, S3.4.1.1, S3.4.2.1 |
| **NFR-A11Y-002** | **Contrast.** Lettering has a contrast ratio of at least 4.5 : 1 against its ground. Graphic marks that carry meaning have at least 3 : 1. See the measured table in 8.1. | Must | inspection (table 8.1) | S2.3.2.1, S2.3.4.1 |
| **NFR-A11Y-003** | **Flash rate.** Nothing blinks faster than 2 Hz. No blinking area is larger than one grid cell. The screen never flashes as a whole. Pad lights follow the same rule. | Must | inspection; code review | S2.3.4.1, S2.4.1.1, S3.4.1.1, S5.4.4.1, S0.3.4.1, S2.3.4.2 |
| **NFR-A11Y-004** | **One knob and one button.** Every control shown on the display can be reached and operated with DATA and one button (FOCUS starts with ENTER, or with DATA held for 0.6 s on devices without ENTER). | Must | scripted wasmtest | S2.1.3.1, S2.2.5.1, S2.3.3.1 |
| **NFR-A11Y-005** | **No pads or keys needed.** Every page, step, route, mute and setting is reachable with encoders, buttons and touch. Pads and keys are a faster way, never the only way. | Must | scripted wasmtest (`nopads.json`) | S2.1.3.1, S2.3.3.1, S3.3.2.1, S3.4.3.1, S2.3.3.4 |
| **NFR-A11Y-006** | **Consistent layout.** Every page uses the same zones: header, tabs, body, four values, six soft keys. Encoders 1 - 4 always edit the four values left to right. A is always the track, B the sound, DATA the pattern. RETURN always goes to PLAY. | Must | inspection of screenshots | S1.6.2.1, S2.2.5.1, S2.3.1.1 |
| **NFR-A11Y-007** | **Readable type.** Values and page names use the SDK's medium font or larger †. The small font is used only for secondary labels. No text is clipped or overlaps. | Should | inspection of screenshots | release gate |
| **NFR-A11Y-008** | **Help in place.** HOME shows what every control does on the open page, in plain words, on every page. | Must | vibe-check; inspection | S2.3.3.2 |
| **NFR-A11Y-009** | **No information that vanishes.** A toast (a message shown for 2.2 s) is never the only place a fact appears: chips in the legend strip hold the lasting state. The lasting state is always visible on the page. | Must | inspection | S2.3.4.1, S2.3.4.3 |
| **NFR-A11Y-010** | **Calm motion.** Animation is slow and smooth and never needed to understand state. The mascot's animation is switchable to a still pose: MOTION FULL / CALM (REQ-UI-025). | Should | inspection | S2.4.1.1, S2.3.4.2 |
| **NFR-A11Y-011** | **No held or timed gestures required.** Every hold-and-turn or two-button gesture has a latched, one-control-at-a-time equivalent. Nothing depends on a fast double press. (FOCUS entry by a held button is the platform's own gesture. SHIFT latches. The VIBE Box has no ENTER: FOCUS starts with DATA held for 0.6 s.) | Must | scripted wasmtest | S3.4.3.1, S2.3.4.4 |
| **NFR-A11Y-012** | **Error prevention.** Destructive actions (clear, paste over, delete row) need a deliberate second gesture and say what they did. Autosave means there is no 'forgot to save' failure. | Should | inspection | S3.4.4.1, S3.4.4.2 |
| **NFR-A11Y-013** | **One name per thing.** A parameter has the same name and abbreviation on the screen, in the HOME help, in the DAW and in the manual. All come from the descriptor tables. | Should | inspection | release gate |

### Accessibility of the documents

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-DOC-001** | **Plain language.** Short sentences. One idea per sentence. Every document starts with a summary box. A term that is not everyday English is in the glossary of `TAXONOMY.md`. | Must | inspection | S0.4.1.1, S5.3.1.1 |
| **NFR-DOC-002** | **Structure.** Headings in order with no skipped levels beyond what the hierarchy needs. Tables instead of long paragraphs. Every requirement, story, task, decision, risk and open issue has an ID. | Must | inspection | S5.3.1.1 |
| **NFR-DOC-003** | **Robust rendering.** GitHub-flavoured Markdown only. No meaning by colour or emoji alone. Images have alt text. Diagrams are text and read correctly in a monospaced font and with a screen reader's linear reading. | Must | inspection | S5.3.1.1 |

### Usability

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-USE-001** | **It plays at once.** Sound on keys, pads and MIDI notes directly after start. No set-up step. | Must | scripted wasmtest | release gate |
| **NFR-USE-002** | **Common ground.** The firmware follows the SDK's `UI-GUIDE.md`: start page is the playing page, the sequencer is on K6, F1 - F6 always have captions, SHIFT + K1 - K6 stay free for the host's play keys. | Should | inspection against the UI-GUIDE check list | release gate |

### Compliance

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-COMP-001** | **SDK compliance.** `vibe-check` ends with `PASSED`. The house rules of `sdk/AGENTS.md` are met. | Must | vibe-check | S5.2.1.1 |
| **NFR-COMP-002** | **Licence.** The firmware is `GPL-3.0-or-later`. Every source file has an SPDX line. The SDK is Apache-2.0 and is used unmodified; its notice is kept where SDK code is extracted (the test shim). | Must | inspection | S5.4.2.1 |
| **NFR-COMP-003** | **Names and trademarks.** Buchla, Verbos, Make Noise, Teletronix / LA-2A, Elektron / Digitakt and Music Easel are named only as inspirations, in comments and documents. They do not appear in the product name, on the screen, in parameter names or in the icon. The firmware says 'built with the VIBE FM SDK', never 'VIBE FM compatible'. | Must | inspection (text scan) | S5.4.2.1 |

### Maintainability

| ID | Requirement | Priority | Verification | Checked in |
|---|---|---|---|---|
| **NFR-MAINT-001** | **Content and configuration are data.** Factory content and default settings live in text files (`data/factory/`), loaded by the code that loads a saved project. Code builds no content. Physics and protocol constants are named and their source is stated. An exception needs an ADR with the constraint, written before the code (`CLAUDE.md` rule 1; ISE playbook, maintainability). | Must | content guard; inspection | S5.1.4.1, S5.1.4.2 |
| **NFR-MAINT-002** | **One format authority.** Only `rp_store.c` writes and reads the project format; tools link it instead of re-implementing it. | Must | inspection; `test_content` | S5.1.4.1 |
| **NFR-MAINT-003** | **Tests use their own data.** Tests build their inputs from `tests/fixtures/`. Only the tests of the factory content read it (ISE playbook, automated testing: "Parameterize everything"). | Must | content guard | S5.1.4.1 |

### 8.1 Measured contrast of the contract palette

Contrast ratios (WCAG 2.1 formula) of the `RPC_*` colours in `rp_ui.h`, computed for this document. **Bold** = below 4.5 : 1.

| Lettering colour | on `RPC_BG` | on `RPC_CELL` | on `RPC_PANEL` | on `RPC_PANEL_HI` | on `RPC_PANEL_DK` |
|---|---|---|---|---|---|
| `RPC_CREAM` | 16.2 | 14.8 | 5.5 | **3.9** | 9.9 |
| `RPC_WHITE` | 19.5 | 17.8 | 6.6 | 4.7 | 11.9 |
| `RPC_SILVER` | 12.1 | 11.1 | **4.1** | **2.9** | 7.4 |
| `RPC_YELLOW` (also the lock colour) | 12.0 | 11.0 | **4.1** | **2.9** | 7.3 |
| `RPC_ORANGE` | 7.8 | 7.2 | **2.7** | **1.9** | 4.8 |
| `RPC_GREEN` | 6.5 | 5.9 | **2.2** | **1.6** | **4.0** |
| `RPC_DIM` | 6.0 | 5.5 | **2.0** | **1.4** | **3.7** |
| `RPC_BLUE` | **4.1** | **3.8** | **1.4** | **1.0** | **2.5** |
| `RPC_VIOLET` | **3.9** | **3.6** | **1.3** | **1.1** | **2.4** |

What follows from the table:

- On the red panel, letter only in `RPC_CREAM` or `RPC_WHITE`. On `RPC_PANEL_HI`, only `RPC_WHITE` (or black, 4.2, for large type).
- `RPC_DIM` is for the dark grounds only.
- `RPC_BLUE` and `RPC_VIOLET` are for caps, jacks and lamps (they pass 3 : 1 on the dark grounds), **not for lettering**.
- Blue and violet sit next to the red panel at about 1.0 to 1.4 : 1. A blue or violet mark on red needs a cream outline.
- Track colours alone do not identify a track for a colour-blind player. Always show the track number too (NFR-A11Y-001).


### 8.2 Contrast after the review fixes (16 Dec 2026)

From `notes/ui-fixes.md` (WCAG 2.1; text at least 4.5 : 1, graphics at least 3 : 1). `RPC_BLACK` is now 0x000000.

| Pair | Ratio | Where |
|---|---|---|
| `RPC_CREAM` on `BG` / `CELL` / `PANEL` / `PANEL_DK` | 16.15 / 14.78 / 5.50 / 9.87 | lettering, legend strip, overview and song numbers, lock values, MUTES cells |
| `RPC_DIM` on `BG` / `CELL` | 6.01 / 5.50 | dim labels, separators, dead-key dash, SHIFT chip when off |
| black on `RPC_CREAM` / `RPC_YELLOW` | 17.4 / 12.94 | toast, latched chips, `LOCKS FULL` |
| black on `RPC_PANEL` | 3.16 | value and slider slots (was 2.99) |
| step rim on `BG` / `CELL` | 3.46 / 3.16 | step cells in length (were 1.09 / 1.38) |
| router OFF ring on `BG` / `CELL` | 3.47 / 3.17 | was 2.12 |
| song dots on `CELL` | 3.61 to 3.81 | selected row on `CELL` with a cream frame (were 2.41 to 2.54) |
| lock flag on `PANEL` | 4.09 | step corner flag, value frame |
| `RPC_CREAM` on `RPC_BLUE` | 3.94 | not used for text; track chips carry no text |

## 9. Constraints

| ID | Constraint | Source | Verification |
|---|---|---|---|
| **CON-001** | No heap, no libc, no `<math.h>`, `<string.h>` or `<stdio.h>` in firmware code. Maths from `vd_*`. Tests may use libc. | SDK hard rule 1 | `wasmcheck.sh`; vibe-check (forbidden imports) |
| **CON-002** | All memory is `static`. Nothing runs at load time except constant data. | SDK hard rules 1, 6 | code review |
| **CON-003** | Exactly the four SDK callbacks, with `VIBE_PARALLEL_AUDIO`. | SDK hard rule 7 | vibe-check |
| **CON-004** | The sample rate and block size are the host's. Use `RP_SR`; accept 1 - 256 frames. | SDK hard rule 2 | unit test |
| **CON-005** | Audio is rendered in chunks of at most 32 frames (`RP_MAX_CHUNK`). This is also the control rate. | Contract; ADR 0011 | code review |
| **CON-006** | The order of `enum rp_param` and `enum rp_fx` is permanent: append only. Parameter ids never change. | Contract; ADR 0002 | code review |
| **CON-007** | The SDK, the host and the emulator are never edited. Missing host features are reported as feedback. | SDK house rule 8 | inspection (`sdk/` is a link, git-ignored) |
| **CON-008** | No controller-specific code. Tracks are reported through the SDK mixer ids. | SDK house rule 3 | code review |
| **CON-009** | Exactly two effects: spring reverb and levelling amplifier. | Owner's brief; ADR 0007 | inspection |
| **CON-010** | Original work only. Model behaviour; copy no code and no artwork from any product. Inspirations are named only as inspirations. | Working agreement 7 | inspection |
| **CON-011** | Firmware licence `GPL-3.0-or-later`; SPDX line in every source file. | ADR 0010 | text scan |
| **CON-012** | C11, 2-space indent, lines of 140 columns or fewer, `static` for file-local names, a header comment per file. | Working agreement 5 | code review |
| **CON-013** | Each agent edits only its own files. Only the integrator edits the contract and commits. | Working agreements 1, 6; ADR 0008 | inspection of the diff per agent |
| **CON-014** | The firmware is fully playable on the base device (480 x 320, 16 pads, 25 keys) and on the VIBE Box (no pads, no keys, no ENTER). | SDK 19; `HARDWARE.md` | scripted wasmtest |
| **CON-015** | Time: all of M0 - M5 fits in two days. M6 starts only when M5 is done. | Owner's brief | sprint plan |

## 10. Traceability matrix

Each line of the owner's brief, the requirements that answer it, the stories that deliver them, how they are verified, the evidence found on 16 Dec 2026, and the status. "Owner" means a listening test, an approval or a submission that only the owner can do; the open issue says what.

| Brief | The owner asked for | Requirements | Stories | Verification | Evidence | Status |
|---|---|---|---|---|---|---|
| **B01** | A two-day hackathon firmware in the Buchla / Verbos / Make Noise 'West Coast' tradition, called THE RED PANEL | REQ-PLATFORM-001, REQ-OSC-013, REQ-PLATFORM-006, REQ-PLATFORM-008, REQ-OSC-014, REQ-PLATFORM-010, REQ-PLATFORM-011, REQ-PLATFORM-012, REQ-PLATFORM-013, REQ-PLATFORM-014, REQ-PLATFORM-015, REQ-PLATFORM-016, REQ-QA-005, REQ-QA-006, REQ-PLATFORM-017, REQ-PLATFORM-018, REQ-DOCS-010, NFR-A11Y-003, NFR-COMP-001, NFR-COMP-002, NFR-COMP-003, NFR-PERF-001, NFR-RT-001, NFR-RT-002, NFR-RT-003, NFR-USE-001, REQ-PLATFORM-019, REQ-PLATFORM-020, REQ-PLATFORM-021, REQ-PLATFORM-022 | S0.1.1.1, S0.2.3.2, S1.6.1.1, S1.6.3.1, S5.1.1.1, S5.1.1.2, S5.1.2.1, S5.1.3.1, S5.2.1.1, S5.2.2.1, S5.4.2.1, S5.4.3.1, S5.4.4.1 | demo, inspection, scripted wasmtest, unit test, vibe-check | Gate 26 of 26 (`tools/test.sh`, 16 Dec); `build/test-logs/build.log` `vibe-check` PASSED; one `.wasm` and `.zip`; `firmware.json` 0.1.0. Missing: `LICENSE` file, tag, SPDX in 9 helpers (OI-26), hub submission (owner, OI-04). | in progress |
| **B02** | Primary target: a Verbos / Buchla style harmonic oscillator | REQ-OSC-001, REQ-OSC-002, REQ-OSC-003, REQ-OSC-004, REQ-OSC-005, REQ-OSC-006, REQ-OSC-007, REQ-OSC-008, REQ-OSC-009, REQ-OSC-010, REQ-OSC-013, REQ-PLATFORM-006, NFR-PERF-001, NFR-PERF-003, NFR-RT-003, REQ-OSC-015 | S1.1.1.1, S1.1.1.2, S1.1.2.1, S1.1.3.1, S1.2.1.1, S1.3.1.1, S1.6.1.1, S1.6.3.2 | unit test | `test_osc` (pitch +0.61 cent, purity -113.9 dB, 8 harmonics, scan, FM / AM, folder); `notes/osc.md`. The sound itself is judged by the owner (OI-02, OI-22). | done, listening by owner |
| **B03** | Secondary target: a Buchla style low pass gate that replicates a reference recording as closely as possible, slow vactrol | REQ-LPG-001, REQ-LPG-002, REQ-LPG-003, REQ-LPG-004, REQ-LPG-005, REQ-LPG-006, REQ-LPG-007, REQ-LPG-008, REQ-LPG-009, REQ-LPG-010, REQ-LPG-011, REQ-LPG-012, REQ-OSC-013, REQ-OSC-016, REQ-OSC-017, REQ-QA-010, REQ-PLATFORM-006, REQ-MOD-008, NFR-PERF-001, NFR-RT-003, REQ-LPG-013, REQ-LPG-014, REQ-LPG-015 | S1.4.1.1, S1.4.1.2, S1.4.2.1, S1.4.3.1, S1.6.1.1, S1.6.4.1, S1.6.4.2, S1.6.4.3, S1.6.4.4, S1.6.4.6, S1.6.6.1, S1.6.7.1, S1.6.7.2, S2.1.1.2 | listening test, unit test | `test_lpg` (attack, T60, modes, resonance, `test_motm`). The reference was supplied as audio on 17 Dec and measured (`notes/reference-analysis.md`); the open and tail excerpts match within the targets (`notes/acid-tuning.md` 5); the dark section is in progress (T1.6.4.3.g); owner listening test (OI-01). | in progress, owner |
| **B04** | Sequencer controls as close to a Digitakt as possible, including song mode | REQ-SEQ-001, REQ-SEQ-002, REQ-SEQ-003, REQ-SEQ-004, REQ-SEQ-005, REQ-SEQ-006, REQ-SEQ-007, REQ-SEQ-008, REQ-SEQ-009, REQ-SEQ-010, REQ-SEQ-011, REQ-SEQ-012, REQ-SEQ-013, REQ-SEQ-014, REQ-SEQ-015, REQ-SEQ-016, REQ-SEQ-017, REQ-SEQ-018, REQ-SEQ-019, REQ-SEQ-020, REQ-UI-017, REQ-UI-018, REQ-UI-019, REQ-UI-020, REQ-UI-021, REQ-UI-022, REQ-SEQ-021, REQ-UI-023, NFR-A11Y-001, NFR-A11Y-003, NFR-A11Y-005, NFR-A11Y-011, NFR-A11Y-012, NFR-PERF-003, NFR-RT-004, REQ-SEQ-022, REQ-SEQ-023, REQ-SEQ-024, REQ-UI-029 | S1.6.1.2, S3.1.1.1, S3.1.1.2, S3.1.1.3, S3.1.2.1, S3.1.2.2, S3.1.3.1, S3.1.3.2, S3.1.3.3, S3.1.4.1, S3.2.1.1, S3.2.2.1, S3.2.3.1, S3.2.4.1, S3.3.1.1, S3.3.2.1, S3.4.1.1, S3.4.2.1, S3.4.3.1, S3.4.4.1, S3.4.4.2 | inspection, scripted wasmtest, unit test | `test_seq`, `test_edit`, `test_uiseq` (537 checks), `box-locks.json`, `nopads.json`; 64 steps, locks, conditions, micro timing, retrigs, patterns, song, SURE? / UNDO. | done |
| **B05** | Screen style in Buchla colours | REQ-UI-001, REQ-UI-007, REQ-UI-008, REQ-UI-009, REQ-UI-010, NFR-A11Y-001, NFR-A11Y-002, NFR-A11Y-006, REQ-UI-026 | S0.2.2.1, S2.3.1.1, S2.3.2.1, S2.3.4.3 | demo, inspection, scripted wasmtest | `ui-tour.json` (30 screenshots), `build/out/fix1`, `fix2`; contrast table 8.2. Owner approval of the look (OI-03). | in progress, owner |
| **B06** | Mascot: like the Buchla mascot, but an opossum making the open-mouth face | REQ-ART-001, REQ-ART-002, REQ-ART-003, REQ-ART-004, REQ-ART-005, REQ-ART-006, REQ-ART-007, REQ-ART-008, REQ-ART-009, NFR-A11Y-003, NFR-A11Y-010, REQ-QA-009, REQ-UI-025 | S0.3.4.1, S2.3.4.2, S2.4.1.1, S2.4.2.1, S2.4.2.2, S2.4.2.3, S2.4.2.4, S2.4.2.5, S5.4.1.1 | demo, inspection, unit test | `test_art`, `test_art_shipped`, the art guard, `art-sheet.json`, `art-bench.json`, `icon.png` 960 x 540, flash-check PASSED; redrawn true to life from data 18 Dec (ADR 0027), accepted (OI-43); redrawn from above with a pale mouth the same day (S2.4.2.3), then a third time, clearly from above with a see-through mouth (S2.4.2.4); the owner then chose the first drawing's side view with the see-through mouth (S2.4.2.5). Owner acceptance of that fourth drawing (OI-44) and the icon text (OI-12). | in progress, owner |
| **B07** | An SRS using milestones > epics > features > stories > tasks, using a taxonomy | REQ-DOCS-001, REQ-DOCS-002, NFR-DOC-001 | S0.4.1.1 | inspection | This document and `docs/TAXONOMY.md`; roll-up counted by script (7.2). | done |
| **B08** | Leverage the Microsoft ISE Engineering Fundamentals Playbook | REQ-QA-002, REQ-QA-003, REQ-QA-004, REQ-DOCS-003, REQ-DOCS-004, REQ-DOCS-009, NFR-PERF-002, REQ-QA-007, REQ-QA-008 | S0.3.1.1, S0.3.2.1, S0.3.3.1, S0.4.2.1, S5.2.3.1, S5.2.3.2, S5.3.2.1 | inspection, scripted wasmtest, unit test, vibe-check | `docs/playbook/` (adopted, adapted, skipped), ADR 0001 - 0021, `playbook/retrospective.md`, two independent reviews. CI never ran (OI-16); the playbook itself could not be opened (OI-25). | done |
| **B09** | Effects: only a spring reverb (Buchla) and an LA-2A compressor clone | REQ-FX-001, REQ-FX-002, REQ-FX-003, REQ-FX-004, REQ-FX-005, REQ-FX-006, REQ-FX-007, REQ-FX-008, REQ-UI-024, REQ-PLATFORM-009, NFR-PERF-001, NFR-RT-001, NFR-RT-003 | S4.1.1.1, S4.1.2.1, S4.2.1.1, S4.2.2.1, S4.2.3.1, S4.3.1.1, S4.3.2.1 | inspection, scripted wasmtest, unit test | `test_spring` (RT60 within 2 %), `test_comp`, `rp.h` / `rp_fx_params.c` inspection: nine effect parameters, two effects. Not heard yet (OI-18). | done, listening by owner |
| **B10** | A matrix router; the keyboard pads toggle routes on and off | REQ-MOD-006, REQ-MOD-007, REQ-MOD-008, REQ-UI-002, REQ-UI-003, REQ-UI-004, REQ-UI-005, NFR-A11Y-001, NFR-A11Y-004, NFR-A11Y-005 | S2.1.1.1, S2.1.1.2, S2.1.2.1, S2.1.3.1 | scripted wasmtest, unit test | `test_voice`, `test_uiseq`, `uiseq-tour.json`, `nopads.json` (router by A / B / push, two-tap jack by touch). | done |
| **B11** | An operator manual | REQ-DOCS-007, REQ-DOCS-008, NFR-DOC-001, NFR-DOC-002, NFR-DOC-003 | S5.3.1.1 | inspection | `docs/OPERATOR-MANUAL.md` (2044 lines, 13 chapters, 45 screenshots) and `docs/QUICKSTART.md` exist; `notes/manual.md` lists 17 inconsistencies (OI-27 - OI-29). The readability pass against NFR-DOC is not done (T5.3.1.1.f). | in progress |
| **B12** | Replicate the Music Easel features for the keyboard player mode | REQ-MOD-001, REQ-MOD-002, REQ-MOD-003, REQ-MOD-004, REQ-MOD-005, REQ-KEYS-001, REQ-KEYS-002, REQ-KEYS-003, REQ-KEYS-004, REQ-KEYS-005, REQ-UI-006, NFR-A11Y-001, NFR-A11Y-004, NFR-A11Y-006, NFR-RT-004, REQ-PLATFORM-021, REQ-UI-028 | S1.5.1.1, S1.5.2.1, S1.5.3.1, S1.5.4.1, S2.2.1.1, S2.2.2.1, S2.2.3.1, S2.2.4.1, S2.2.5.1, S2.3.3.4, S5.1.1.2 | scripted wasmtest, unit test | `test_mod` (envelope, pulser, random, sequential voltage source), `test_keys` (arpeggiator, hold, presets), `test_voice` (portamento). One deviation: OI-15. | done |
| **B13** | Maximise rich woody harmonics | REQ-OSC-010, REQ-OSC-011, REQ-OSC-012, REQ-PLATFORM-008, REQ-OSC-014, REQ-OSC-015 | S1.3.1.1, S1.3.2.1, S1.6.3.1, S1.6.3.2 | demo, listening test, scripted wasmtest, unit test | `test_osc` wood and folder tests; `test_factory` (3571 checks) and the sound QA numbers in `notes/sound-qa.md`. Nobody has listened; listening files are in `build/listen/`: owner (OI-02, OI-22). | in progress, owner |
| **B14** | A list of other modules, for consideration only if time allows | REQ-DOCS-011, REQ-MOD-009 | S6.1.1.1, S6.1.2.1 | inspection, unit test | `docs/FUTURE-MODULES.md` checked against the final contract on 16 Dec; the stretch module itself is deferred (S6.1.2.1). | done |
| **B15** | Use agent swarms; push forward without the owner; brief actionable approvals only when stuck | REQ-QA-001, REQ-PLATFORM-002, REQ-PLATFORM-003, REQ-PLATFORM-004, REQ-PLATFORM-005, REQ-DOCS-003, REQ-DOCS-004, REQ-DOCS-005, REQ-DOCS-006, REQ-DOCS-009, REQ-PLATFORM-018, REQ-MOD-009, NFR-RT-002, REQ-PLATFORM-020, REQ-QA-007 | S0.1.2.1, S0.2.1.1, S0.2.3.1, S0.2.3.2, S0.4.2.1, S0.4.3.1, S5.2.3.1, S5.3.2.1, S5.4.3.1, S6.1.2.1 | demo, inspection, unit test | Swarm method in `docs/playbook/agent-swarm-protocol.md`; file ownership held; every role left `notes/*.md`; open approvals are only in section 11. Sprint log: `docs/playbook/sprint-plan.md`. | done |
| **B16** | Accessibility of the instrument's UI and of the documents is a first-class non-functional requirement | REQ-UI-001, REQ-PLATFORM-007, REQ-UI-005, REQ-UI-007, REQ-UI-008, REQ-UI-009, REQ-UI-011, REQ-UI-012, REQ-UI-013, REQ-UI-014, REQ-UI-015, REQ-UI-016, REQ-ART-001, REQ-ART-002, REQ-UI-021, REQ-UI-022, REQ-SEQ-021, REQ-UI-023, REQ-DOCS-007, REQ-DOCS-008, NFR-A11Y-001, NFR-A11Y-002, NFR-A11Y-003, NFR-A11Y-004, NFR-A11Y-005, NFR-A11Y-006, NFR-A11Y-008, NFR-A11Y-009, NFR-A11Y-010, NFR-A11Y-011, NFR-A11Y-012, NFR-DOC-001, NFR-DOC-002, NFR-DOC-003, NFR-A11Y-007, NFR-A11Y-013, REQ-PLATFORM-019, REQ-PLATFORM-022, REQ-QA-008, REQ-QA-009, REQ-UI-025, REQ-UI-026, REQ-UI-027, REQ-UI-028, REQ-UI-029, REQ-UI-030 | S0.2.2.1, S0.3.4.1, S1.6.2.1, S1.6.4.5, S2.1.3.1, S2.3.1.1, S2.3.3.1, S2.3.3.2, S2.3.3.3, S2.3.3.4, S2.3.4.1, S2.3.4.2, S2.3.4.3, S2.3.4.4, S2.4.1.1, S3.4.3.1, S3.4.4.1, S3.4.4.2, S5.1.1.2, S5.1.2.1, S5.2.3.2, S5.3.1.1 | demo, inspection, scripted wasmtest, unit test, vibe-check | Flash check PASSED; `nopads.json`; contrast table 8.2; MOTION CALM; SHIFT latch; SURE? / UNDO; review R01 - R24 fixed. Open: mascot on every page (OI-13); manual not yet checked (B11). | in progress, owner |
| **B17** | A long factory demo song, in the general style of a reference the owner supplied (added 17 Dec 2026; withdrawn 17 Dec 2026: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song) | REQ-OSC-018, REQ-OSC-019, REQ-QA-011, REQ-DOCS-012 | S1.6.5.1, S1.6.5.2, S1.6.5.3, S5.3.1.2 | unit test, scripted wasmtest, listening test | `test_factory` 5a / 5b; `song-play.json`; `notes/demo-song.md`. Duration 228.9 s, peak -4.0 dBFS before the clipper. Removed with ADR 0024. | deferred |
| **B18** | Extend the MOTM demo to the whole segment, adding a 606 by additive synthesis with existing modules (added 17 Dec 2026) | REQ-LPG-014, REQ-LPG-015, REQ-OSC-020, REQ-OSC-021, REQ-OSC-022, REQ-OSC-023, REQ-QA-012, REQ-QA-013, REQ-DOCS-012, REQ-DOCS-013 | S1.6.7.1, S1.6.7.2, S1.6.7.3, S1.6.7.4, S1.6.8.1, S1.6.8.2, S1.6.8.3, S5.3.1.2 | unit test, scripted wasmtest, listening test, inspection | `test_factory` section 8; `notes/motm-full.md`. Sweep 0.027 oct rms, 0.11 oct at most per step since the refit of 18 Dec 2026 (was 0.036 oct rms per bar, a figure that no longer held); drums 370 / 370 track-bars; the kit's misses listed (OI-32); 2 dB under the level target (OI-36). Nobody has listened (OI-30). | in progress, owner |
| **B19** | Integrate the Buchla source of uncertainty for noise and the model 281e for the fast envelope (added 17 Dec 2026; the owner's words) | REQ-MOD-010, REQ-MOD-011, REQ-MOD-012, REQ-MOD-013, REQ-PLATFORM-023, REQ-QA-014, REQ-UI-031, REQ-UI-032, REQ-UI-033, REQ-OSC-024, REQ-OSC-025, REQ-QA-015, REQ-QA-016, REQ-DOCS-014, REQ-DOCS-015 | S1.6.9.1, S1.6.10.1, S1.6.10.2, S1.6.10.3, S1.6.11.1, S1.6.11.2, S1.6.11.3, S1.6.12.1, S1.6.12.2, S1.6.12.3 | unit test, scripted wasmtest, inspection, listening test | `test_mod`, `test_voice`, `test_store`, `test_factory`; the 105 old renders bit-identical; `tools/test.sh` ALL PASSED, `build.sh check` and `flash-check.sh` PASSED; screenshots in `docs/img/manual/`; ADR 0023. Nobody has listened (OI-30). | in progress, owner |
| **B20** | "Strip all that shit out I don't like the song as a demo motm is the new demo" (added 17 Dec 2026; the owner's words): MOTM FULL is the only demo and plays on PLAY | REQ-PLATFORM-008, REQ-QA-017 | S1.6.13.1 | unit test, scripted wasmtest, inspection, listening test | `test_factory`, `test_voice`, the fixtures; `tools/test.sh` ALL PASSED; ADR 0025. The owner has not yet listened (OI-39). | in progress, owner |
| **B21** | "There's no excuse for hardcoded content" (added 17 Dec 2026; the owner's words, `CLAUDE.md` rule 1): content and configuration are data, loaded like a saved project; tests use their own data | REQ-PLATFORM-024, REQ-PLATFORM-025, REQ-PLATFORM-026, REQ-PLATFORM-027, NFR-MAINT-001, NFR-MAINT-002, NFR-MAINT-003 | S5.1.4.1, S5.1.4.2 | unit test, scripted wasmtest, inspection | `test_content`, the content guard and the content export in `tools/test.sh` ALL PASSED; bit-identical to `8ccd626`; ADR 0026. Left: OI-41, OI-42. | done |
| **B22** | "Make it easy to initialize a blank song, add a save current song flow like the digitakt. Separately, make it easy to clear all patterns and tracks in current song both with warning and a hold to confirm button" (added 19 Dec 2026; the owner's words; "song" = the whole project) | REQ-SEQ-025, REQ-SEQ-026, REQ-SEQ-027, REQ-SEQ-028, REQ-SEQ-029, REQ-PLATFORM-028, REQ-PLATFORM-029, REQ-UI-034, REQ-UI-035, REQ-UI-036, NFR-A11Y-011, NFR-A11Y-012 | S3.3.3.1, S3.3.3.2, S3.3.3.3, S3.3.3.4 | unit test, scripted wasmtest | `test_slots`, `test_project`, `test_store`, `project-tour.json`, `mobile/test/run.cjs`; ADR 0028. The owner has not yet tried it (OI-45). | in progress, owner |
| **B23** | "1 reset 2 keep 3 make it so there is the equivalent of an init patch it should be totally blank for a new project a bit unclear where that function lives a project section would be nice like the digitakt" (added 19 Dec 2026; the owner's words, after trying the first build) | REQ-SEQ-027, REQ-SEQ-030, REQ-UI-037, REQ-UI-038 | S3.3.3.2, S3.3.3.5, S3.3.3.6 | unit test, scripted wasmtest | `test_slots`, `test_factory` `test_init`, `test_project`, `test_content`, `project-tour.json`, `mobile/test/run.cjs`; ADR 0028 addendum. The owner has not yet tried it (OI-45). | in progress, owner |

## 11. Open issues and validation

Things the swarm cannot close alone. The first table is open (16 Dec 2026, 23 issues; OI-01 and OI-02 updated, and OI-30 to OI-37 added, 17 Dec: 31 open; OI-35 closed and OI-38 added later that day: 31 open; OI-34 closed when LANTERN was removed: 30 open; OI-39 and OI-40 added when MOTM FULL became the demo (ADR 0025): 32 open; OI-40 closed and OI-41, OI-42 added when the content became data (ADR 0026): 33 open; OI-43 added when the mascot was redrawn from data (ADR 0027): 34 open; OI-43 closed and OI-44 added when it was redrawn from above with a pale mouth (S2.4.2.3): 34 open; OI-44 widened to the third drawing (S2.4.2.4): 34 open; OI-44 moved to the fourth drawing (S2.4.2.5): 34 open; OI-45 and OI-46 added and OI-37 answered by the PROJECT tab, ADR 0028, 19 Dec 2026); the second is closed with its evidence. Each open issue says what, why it matters, what is needed and who.

### 11.1 Open

| ID | What | Why it matters | Decision or action needed | Who | Linked to |
|---|---|---|---|---|---|
| OI-01 | **CLOSED 18 Dec 2026 – the owner compared the instrument with the reference by ear and could not hear a difference.** The velocity refit of MOTM FULL (C03 and the rest of C01 - D03, notes/accent.md "Velocity refit") was done on 18 Dec 2026 at the owner's request: the per-step cutoff error over the 526 readable bass steps went from 0.260 oct rms, 1.91 oct at most, to 0.027 oct rms, 0.11 oct at most (C03 steps 14 / 17 / 19: +0.50 / +0.49 / +0.49 -> +0.02 / -0.00 / +0.00 oct; T1.6.7.2.d). The split saw edge (notes/accent.md) is not pursued, by the owner's decision. Low pass gate reference. Updated 17 Dec 2026: the owner supplied the reference as audio, so it has been measured (`notes/reference-analysis.md`) and the gate and the MOTM ACID patch were tuned to it (F1.6.4). A measured match was reached on the open and tail excerpts: Q 4.76 (ref 4.76 and 5.66), roll-off -16.7 dB/oct (ref -16.6), H1 flat to 0.02 dB/oct, harmonic profile 1.2 dB rms, long-term spectrum 1.6 and 3.0 dB rms against a target of 4. The dark (closed) section was closed by the dark-range pass (F1.6.6, 17 Dec): rests 23.2 dB deep (ref 21.9), swell 10.9 dB (ref 9.5), -20 dB after 68.5 ms (ref 54); the tail still releases more slowly (-18.9 against -23.0 oct/s). Nobody has listened. | Brief line B03 asks for the closest replication of that recording. The numbers are not ears. | Listen to the A/B files `build/listen/motm-ab-open.wav`, `motm-ab-tail.wav`, `motm-ab-dark.wav` (check that it was rendered after the dark-range pass) and say slower, faster, darker or brighter. The constants are in `rp_lpg.c` (`T_REL0`, `T_REL_OCT`, `REL_C`, `COMBO_A`, `COMBO_F1`, `LP_RES_R0`). | Owner (listening); integrator renders | S1.4.3.1, S1.6.4.1, S1.6.4.3, S1.6.4.6, S1.6.6.1, R-02 |
| OI-02 | **"Rich woody harmonics" and the factory kit.** The 19 original sounds and the demo were voiced by reasoning and by level, DC, decay and spread measurement. Nobody has listened, and the four acid sounds (20 - 23) and the 606-style kit (24 - 29) are not heard either (OI-30). `notes/sound-qa.md` has a 13-point checklist. | Brief line B13 is a matter of taste; only ears can close it. | Audition the kit with the checklist, using the listening files in `build/listen/` (`demo-a01.wav`, `song.wav`, `sounds-tour.wav`); about an hour of tuning afterwards. | Owner | S1.3.2.1, S1.6.3.2, R-14 |
| OI-03 | **Look and mascot likeness.** Is the screen "Buchla enough"? Is the opossum right? Screenshots: `build/out/fix1`, `build/out/fix2`, the `ui-tour.json` set. | Brief lines B05 and B06 ask for a look; only the owner approves it. | Approve one screenshot per page and the mascot, or name changes. | Owner | S2.3.2.1, S2.4.1.1 |
| OI-04 | **Hub submission** needs the owner's account. `fmhub.json` is not written (T5.4.3.1.a). | No submission, no entry to the challenge. | The owner submits, using the checklist (T5.4.3.1.c). | Owner | S5.4.3.1 |
| OI-05 | **60-second video** needs screen and sound capture and publishing. | The challenge asks for it. | Record and cut it. The shot list and a scripted performance can be prepared (T5.4.4.1.a). | Owner; integrator prepares | S5.4.4.1 |
| OI-06 | **Deadline.** CLOSED 2026-12-16: the owner states the challenge runs to 27 Dec 2026 (contest page); the SDK README (15 Dec) and the original brief (18 Dec) are superseded. The page was not readable from the build environment. | Nine days of margin: room for listening-driven tuning before submission. | None. | Owner | S5.4.3.1, R-10 |
| OI-10 | **No hardware.** CPU on the Cortex-A53 and touch on the VIBE Box are unverified. `vibe-check` on the build machine (Node / V8): mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % of a 128-frame block; the spring costs 521 instructions per sample, above the design target. | The host numbers may not carry over to the device. | Run on a device, or get the maintainers' CPU budget. | Owner / SDK maintainers | S5.2.2.1, R-01 |
| OI-12 | **Lettering in the icon.** The icon carries a small "THE RED PANEL". The house rule says little or no text. | A rule is bent. | Look at the icon at tile size; keep or redraw. | Owner | S5.4.1.1 |
| OI-13 | **The mascot may distract.** The header possum is drawn on every page, not only on PLAY (the old default said "PLAY only"). MOTION CALM exists and the flash check passes. | Accessibility: motion beside work. NFR-A11Y-010. | Say whether the header possum stays on every page, or only on PLAY, or follows MOTION. | Owner | S2.4.1.1, S2.3.4.2 |
| OI-15 | **A deviation from the Easel.** Self-cycling and pulser-fired envelopes run only while a key is held, HOLD is on, or a step has endless length. A real Easel would cycle for ever. | STOP must be able to silence a track. | Confirm, or ask for a "free-run" switch. | Owner | S1.5.1.1 |
| OI-16 | **CI has never run.** `.github/workflows/ci.yml` is written (SDK pinned to commit bf4b58f, Zig 0.13.0) but the repository is not on GitHub. `tests/a11y/flash-check.sh` is in neither `ci.yml` nor `tools/test.sh`. | The workflow may fail on a runner; the flash gate is only a manual check. | Push the repository and run once. Add the flash check to both (T0.3.3.1.f). | Owner (push); integrator | S0.3.3.1 |
| OI-17 | **Known defects, narrowed.** Closed since the first list: the metronome at every pattern speed, and the selected track (now in `RP.view`). Still open: a just-recorded step can double-strike; the SYNC pulser and the arpeggiator are tempo-locked but not phase-locked to the sequencer; on the SONG page pads 9 - 16 select rows 0 - 7 from the top but only 5 rows show (`notes/manual.md` item 8). | Small timing faults in live play. | Fix, or accept and list in the manual's "known limits". | Integrator decides; owner informed | `notes/seq.md`, `notes/platform.md` |
| OI-18 | **The effects have not been heard.** The spring and the leveller are measured, not heard. The leveller default was raised on 16 Dec to PEAK RD 0.44 with MASTER 0.88 (mean gain reduction 2.5 dB on A01, `notes/sound-qa.md`); `test_voice.c` no longer pins the effect defaults. | Brief line B09; the sound of the glue. | Listen; decide DRIP range, the spring's default MIX and the leveller's default PEAK and MASTER. | Owner decides; FX changes | S4.1.1.1, S4.2.1.1, `notes/sound-qa.md` |
| OI-20 | **Review finding A10 (deferred).** DAW automation addresses the kit of the open pattern, not of the pattern that is playing. | Automation from a DAW may move the wrong sound while another pattern plays. | Decide which pattern's kit the DAW parameters address. Needs a contract change in `rp.h` and `rp_daw.c`. | Owner decides; integrator implements (next sprint) | `notes/review-audio.md`, S5.2.3.1 |
| OI-21 | **Review finding A11 (deferred).** NaN recovery calls `rp_spring_init` and `rp_comp_init` from the audio flow, which are [I] functions. | It breaks the two-flow rule and could allocate or write outside the audio flow's own state. | Add `rp_spring_reset` and `rp_comp_reset` ([A]) to `rp.h`, with tests. | Integrator (next sprint) | `notes/review-audio.md`, S5.2.3.1, R-08 |
| OI-22 | **Folder character.** The wavefolder is now a flat-shouldered trapezoid (ADR 0016), not the 259 resistor-ratio curve. Brightness rises in steps; the old curve made it dip. The old curve is "a constant table away". | The folder is the heart of the woody sound. It was chosen by measurement, not by ear. | Listen to FOLD sweeps on the kit and decide: keep, or restore the 259 curve. | Owner | S1.3.1.1, ADR 0016 |
| OI-23 | **UNDO writes from the UI flow.** UNDO writes `RP.pat` and `RP.song` from the control (UI) flow without `bulk_begin` / `bulk_end`. | A design debt: the audio flow could see a half-written pattern. | Add `rp_edit_restore_*` with `bulk_begin` / `bulk_end` (T3.4.4.2.c). | Integrator (next sprint) | S3.4.4.2, ADR 0019 |
| OI-24 | **Pitch bend is fixed at plus or minus 2 semitones** (`BEND_RANGE_ST`). | Players with ±12 synthesisers expect a setting. | Add a project setting; it needs a place in the head file. | Owner decides; integrator | `notes/platform.md` |
| OI-25 | **The ISE Engineering Fundamentals Playbook could not be opened** from the build environment. The mapping in `docs/playbook/` is from knowledge of that playbook. | Brief line B08. Names and checklists may differ from the official text. | Compare the pages with the official playbook. | Owner | S0.4.2.1 |
| OI-26 | **Release hygiene.** No `LICENSE` file, no git tag, no `fmhub.json`, no SPDX line in 9 helper files (`tests/native/mkshim.sh`, `run.sh`, `wasmcheck.sh`, `tools/private-build.sh`, `tools/render/try.sh`, `art/zoom.js`, `art/build-preview.sh`, `art/test.sh`). Commit messages carry no gate result. | NFR-COMP-002 and the hub check. | Add them (T5.4.2.1.b, .d, .e; T5.4.3.1.a; T0.3.3.1.e). | Integrator | S5.4.2.1, R-16 |
| OI-27 | **Changing the sound with encoder B has no SURE? and no UNDO** (`rp_ui.c` `set_sound`, also in FOCUS). One detent on any page replaces the track's sound and loses every edit of it (`notes/manual.md` item 1). | NFR-A11Y-012 (confirm before destroy) is not met for this action. A player with a tremor can lose a sound. | Decide: add SURE? / UNDO to a sound change when the sound has unsaved edits, or accept and keep the warning in the manual. | Owner decides; UI-CORE | S3.4.4.2, NFR-A11Y-012 |
| OI-28 | **PLAY encoder 1 is CENTER, which is silent on 5 of the 8 kit sounds** (SCAN MIX is 0 on BONGO LO, WOODBLOCK, LOG BASS, KALIMBA and FOLD LEAD, so the scan window is not used). The first knob of the start page does nothing on track 1 (`notes/manual.md` item 2). | A first-time player turns the first knob and hears nothing change. | Give the kit SCAN MIX above 0, or put another value on PLAY encoder 1. | Owner decides; VOICE or UI-CORE | S2.3.1.1, S1.6.3.2 |
| OI-29 | **Encoder pushes on the VIBE Box may play pads.** The firmware does not call `vibe_extras_own`, so on the Box the host may turn the pushes of encoders 1 - 4 into pads 1 - 4 (play track 1, or toggle step 1 on GRID). Unverified (`notes/manual.md` item 15). | It could toggle steps by accident on hardware. | Test on a device, or read the host code; then call `vibe_extras_own` or document it. | Owner (device); PLATFORM | S5.1.1.1, R-01 |
| OI-30 | **Nobody has listened to the noise, the function generator, the rebuilt 606-style kit, MOTM FULL or the dark-range pass.** Everything about them is measured (renders of the real modules and the real wasm), not heard. | Brief lines B03, B13, B17, B18 and B19 end with the owner's ears. The numbers cannot say whether the song is good, the snare is a snare, the sweep follows the hand, or LOW noise rumbles without hum. | Listen to `build/listen/noise-fg-demo.wav`, `606-kit.wav`, `606-kit-before-after.wav`, `motm-full.wav`, `motm-full-fx.wav`, `motm-ab-drums.wav`, `motm-ab-dark.wav`; answer the 11 questions (`notes/motm-full.md` 9) and the table in `notes/noise-fg.md` 7. Plugin and Playground are untested too (OI-04). | Owner | S1.6.7.4, S1.6.8.3, S1.6.12.3, S1.6.6.1, R-14 |
| OI-31 | **Engine limit: matrix route amounts cannot be locked.** Lock lanes hold sound parameters, not route amounts, so A04's hand sweep (the ENV -> LPG amount) cannot be written on steps. MOTM FULL works around it with velocity x LPG VEL, which makes velocity the sweep knob and takes it away from accents. The function generator's depths (F>PITCH, F>GATE, F>NOISE) are ordinary parameters and can be locked (S1.6.10.2), but the matrix routes still cannot. | A lockable amount would let A04 itself carry the sweep and leave velocity free. | Decide whether to add a lockable "route amount" lane (FUTURE-MODULES FM-19). Needs an append-only contract change. | Owner decides; integrator | S1.6.7.2, S1.6.10.2, `notes/motm-full.md` 7 |
| OI-32 | **Engine limit behind the kit's remaining misses: the gate is a low pass only.** There is no high-pass or band-pass to carve the hats' low end; the hat's three lowest bands are 2 - 3 dB hot. (a) The missing audio-rate noise and (b) the single envelope per voice were removed on 17 Dec 2026 by the noise source and the function generator (S1.6.9.1, S1.6.10.1; the kick now starts at 228 Hz and its click dies in 4 - 8 ms). | The rest of the hat's miss comes from this. | Listen first (OI-30). If it matters: FUTURE-MODULES FM-21 (a band-pass or high-pass gate mode). | Owner decides | S1.6.8.2, S1.6.12.1, `notes/noise-fg.md` 5 |
| OI-33 | **Engine limit: every song row restarts all tracks, and a row change jumps every sound setting at once.** Polymeter drift lasts one pass only; there is no slow glide between rows. LANTERN (removed 17 Dec 2026) worked around it with different probabilities per row and trigless lock trigs every second beat; a lock trig replaces all of a track's locks. | The slow arcs of a long piece cost many locks, and the polymeter cannot run on across rows. | Decide whether a row may continue the tracks without restarting, and whether sound settings may glide between rows. | Owner decides; SEQ | S1.6.5.1, `notes/demo-song.md` 7 |
| OI-36 | **MOTM FULL's loudest section is 2 dB under target.** With the rebuilt kit the loudest section is -19.2 dBFS RMS against about -17 (it was -19.1). The kick is at its maximum level and the bass sets the balance (the drums sit 1.9 - 2.3 dB under it, target 2 dB); the coincident kick and snare hits set the true peak before the clipper at -1.8 dBFS. MASTER +2 dB would put only about 0.2 dB of those peaks into the clipper. | It may sound quiet next to LANTERN (-17.4 dBFS in its loudest row) and A04. | Listen (OI-30). If wanted, raise MASTER by 2 dB (about 99 %); or decide that is not acceptable. | Owner | S1.6.7.3, S1.6.12.2, `notes/noise-fg.md` 5 |
| OI-37 | **Answered 19 Dec 2026 by ADR 0028: SEQ › PROJECT › LOAD › FACTORY DEMO loads the factory project into any project (it asks first when there are unsaved changes; UNDO brings the old one back); closes when the owner accepts the PROJECT flows (OI-45).** Was: **The factory song reaches only fresh projects.** The factory content loads only when no saved project exists, and there is no "load factory project" command in the UI. A project saved earlier keeps its own song (the old three-row song, or LANTERN and MOTM FULL). On the phone player RESET PROJECT... starts fresh; on a device the project is the files under `rp/`. | Players with a saved project will not find MOTM FULL as the factory song. | Decide whether to add a "restore the factory song" command (needs a UI place and a SURE? / UNDO). The manual (10.5) says how to get a fresh project. | Owner decides; PLATFORM and UI-SEQ | S1.6.7.3, S5.3.1.2 |
| OI-38 | **606 OPENHAT is unchanged and plays as a quiet tick.** A search with noise found a better shape (cost 0.877) but only at a peak of -17 dBFS, 10 dB quieter and too quiet even at LEVEL 1, so the old additive recipe (cost 0.972) was kept; it sits at track level 0.5 in MOTM FULL. | The open hat is the one kit voice the noise and the function generator did not improve. | Listen (OI-30); if it is wanted, a louder noise recipe needs a way to restore the level (a higher LEVEL range, or a second gate flavour: FUTURE-MODULES FM-02). | Owner decides; VOICE | S1.6.12.1, `notes/noise-fg.md` 5 |
| OI-39 | **CLOSED 18 Dec 2026 – the owner listened and accepted MOTM FULL as the demo** ("It sounds awesome mostly"; after the gate fix of commit e696374 the owner could not hear a difference between the instrument and the reference recording: "I think it's probably fine"). Earlier text: the owner had not yet accepted MOTM FULL as what PLAY plays. Since 17 Dec 2026 (ADR 0025) a fresh project has song mode on and PLAY plays MOTM FULL. It is measured and tested, not heard. | `CLAUDE.md` rule 3: a default is done only when the owner has listened to it and accepted it. | Press PLAY on a fresh project (or play `build/listen/motm-full.m4a`, rendered from exactly that) and accept or reject it. | Owner | S1.6.13.1, T1.6.13.1.e, ADR 0025, OI-30 |
| OI-41 | **Test stubs still build content in C.** `tests/stubs/stub_factory.c` (the skeleton build and `test_store`), `tests/stubs_uiseq/stub_factory.c` (UI-SEQ's page test), `tests/stubs_ui/stub_engine.c`, `tests/native/stub_voice_for_seq.c` and `stub_seq_for_voice.c` stand in for `rp_factory.c` with patterns, kits and settings written in C. | `CLAUDE.md` rule 1: tests build their inputs from fixtures. These stubs are older than the rule. | Replace each stub's content with a fixture folder loaded by the real `rp_factory.c` (as `tests/native/run.sh` does), or record why a stub must stay. | Integrator | NFR-MAINT-003, ADR 0026 |
| OI-42 | **Values still in code that may be configuration.** (a) A new trig's note, velocity and length (60, 100, 4) in `rp_edit.c`; (b) the arpeggiator's fixed velocity (0.8) in `rp_keys.c`; (c) each parameter's `.def` in `rp_params.c` / `rp_fx_params.c` (the DAW's reset value and the value a parameter appended later loads with, ADR 0012; one comment there still says "demo"); (d) `rp.h` still describes `rp_factory_load()` and `rp_pattern_init()` as building content (not changed: `rp.h` is the contract). | Each may be editing behaviour or protocol rather than content; the owner rules what is content (`CLAUDE.md` rule 1). | Decide per item; move what is content into `data/factory` (a new line in `blank.txt` or `project.txt`), correct the `rp.h` comments. | Owner decides; SEQ, VOICE, integrator | ADR 0026, `docs/CONTENT.md` |
| OI-43 | **CLOSED 18 Dec 2026 – the owner looked at the new mascot and accepted it, and asked for the mouth to open all the way.** The mouth is now scaled (`rpui_mouth`, `RPUI_GAPE_PANEL` 0.50, `RPUI_GAPE_HEADER` 0.25 in rp_ui.h) so loud notes reach the full gape; in MOTION CALM the playing pose is the full gape, held still. Was: **Accept the new mascot.** At the owner's request (18 Dec 2026, "more true to life and gritty") the cartoon was replaced by a three-quarter view of a hissing opossum in rough ink, drawn as data (ADR 0027), in the header (32 px), on the PLAY panel (88 px) and in the icon. Not derived from the reference photograph. Known shortfalls: at 32 px the teeth are a dotted row and the eye one dark dash; at 88 px the fur reads partly as noise, the lower jaw is shortened to keep the LPG label clear; in the shipping UI the mood reached 0.6 (panel) and 0.3 (header) at most in our runs, so the full gape is rarely seen. | `CLAUDE.md` rule 3: what a user meets by default is done only when the owner accepts it. | Look at `art/preview/mascot-sweep.png`, `mascot-in-ui.png`, `icon-240.png`, `before-after.png`; accept, or name changes (the drawings are text in `data/art/possum/`). Also say whether the mood should reach the full gape more often (a UI mapping, not the art). | Owner | S2.4.2.1, ADR 0027 |
| OI-44 | **CLOSED 18 Dec 2026 – the owner looked at the fourth drawing (the first drawing's side view with the see-through mouth) and accepted it.** Was: **Accept the fourth drawing of the mascot.** After an isometric view without the dark red patch (S2.4.2.3) and a view clearly from above with nothing behind the open mouth (S2.4.2.4: "Push it further and make it so there's no background where the mouth opens I want to see inside the mouth if you can't do no background then match the red"), the owner was offered "Go back to the first drawing, optionally with the see-through mouth" and chose it (18 Dec 2026). The fourth drawing, at 32 px, 88 px and in the icon (ADR 0027, third addendum): the first drawing, side view facing left, unchanged except the mouth: no dark red; the gap between the jaws see-through (the panel shows); small teeth with a canine on both jaws, a pink gum on each, the tongue on the lower jaw, a thin cheek strip at the hinge. The red-fill fallback was not needed. Known shortfalls: at 88 px the lower teeth are 2 to 3 pixels each, more a white edge than separate teeth; at 32 px the upper teeth merge into a white edge at the full gape; the closed mouth shows pink dashes (as in the first drawing); the "mouth colours grow" check passes only after tuning and is fragile for this drawing. | `CLAUDE.md` rule 3: what a user meets by default is done only when the owner accepts it. | Look at `art/preview/mascot-sweep.png`, `mascot-in-ui.png`, `icon-240.png`, `before-after.png` (the first drawing beside this one) and `mouth-proof.png` (the gap on green); accept, or name changes (the drawings are text in `data/art/possum/`). | Owner | S2.4.2.5, S2.4.2.4, S2.4.2.3, ADR 0027 |
| OI-45 | **Try and accept the PROJECT section, NEW (BLANK) and INIT (ADR 0028 and its addendum).** Rewritten 19 Dec 2026 after the owner tried the first build ("1 reset 2 keep 3 ... a project section would be nice like the digitakt"). To try: open PROJECT from any page (the chip above the four values, SHIFT + REC, MENU) and back; SAVE, SAVE AS with a name, LOAD, FACTORY DEMO; NEW (BLANK) – everything resets to the blank project's data, INIT on every track; CLEAR ALL PATTERNS / TRACKS; UNDO / REDO; the 1.5 s hold and the DATA way; SOUND F6 INIT. Choices met by default, each the owner may change: the reviewer's exception that NEW keeps MOTION and the MIDI mode (CALM is an accessibility setting); INIT's sound (the fundamental, COMBO gate, medium decay); the blank project's 120 BPM, silent spring, leveller off; INIT last in the browser; the chip's place and text; SHIFT + REC; 7 slots; 1.5 s. | `CLAUDE.md` rule 3: nothing is a default until the owner has used it and accepted it. | Try it (`build/preview/project/project-flows.png` shows every screen), listen to INIT, accept or name changes. | OWNER | S3.3.3.1 to S3.3.3.6, ADR 0028 |
| OI-46 | **Two confirm behaviours.** Project-wide actions use the warning + hold (ADR 0028); the small undoable clears and pastes inside one pattern keep SURE? + UNDO (ADR 0019), as the owner's request said to keep them unchanged. | One behaviour is easier to learn; a 1.5 s hold for every track clear would slow everyday editing. | Decide: keep both (recommended: the small ones are one press from UNDO), or move the small clears to the warning too. | OWNER | ADR 0019, ADR 0028 |

### 11.2 Closed

| ID | What | How it was closed |
|---|---|---|
| OI-07 | **Still mascot / reduced motion.** | Closed: MOTION FULL / CALM on PLAY F3, stored in `RP.keys.motion`; `flash-check.sh` CALM = 0. ADR 0018. Open sub-item: `test_store` has no check for `motion` (T2.3.4.2.c). |
| OI-08 | **FOCUS entry on the VIBE Box.** | Closed: DATA held for 0.6 s (SDK source). The HOME text says "hold DATA"; S2.3.3.1 changed. |
| OI-09 | **Target numbers (†).** | Closed: each module's notes gave measured numbers; they are in the Evidence lines. The † values stay as the thresholds the tests use. |
| OI-11 | **Contract comment on the number of A:B conditions.** | Closed: `rp.h` corrected to 35 (`notes/integration.md`). |
| OI-14 | **MIDI channels.** | Closed in the build: OMNI is the default, MULTI is a mode (ADR 0020, supersedes ADR 0015). The owner may still veto. |
| OI-35 | **SERIES was not a DAW automation parameter.** | Closed 17 Dec 2026: `daw` flag 1 on SERIES, NOISE, F.DEC, F>PITCH, F>GATE and F>NOISE; the DAW map has 18 parameters per track (187 in all) and still fits VIBE_MAX_PARAMS (S1.6.10.3). |
| OI-34 | **One END control, two songs; the host cannot reach row 8.** | Closed 17 Dec 2026: LANTERN was removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song (ADR 0024). The factory song has one END, on its last row 19; F5 END's one-END rule fits it, and a host transport starts MOTM FULL at row 1. |
| OI-40 | **Factory content was C code.** | Closed 17 Dec 2026: the content and a fresh project's settings are text in `data/factory/`, written by `rp_store.c`'s writer into the `.wasm` and loaded like a saved project (ADR 0026, F5.1.4); bit-identical to before; the tests read their own fixtures; a guard keeps content out of C. What is left: OI-41, OI-42. |
| OI-19 | **Parameter locks on the VIBE Box.** | Closed: the F1 LOCK latch on SEQ GRID and STEP; `box-locks.json` and `test_uiseq` `test_box_locks` pass. |

## 12. Risk register

Scale: likelihood (L) and impact (I) are H / M / L, as of 16 Dec 2026. Risks are reviewed at each integration point.

| ID | Risk | L | I | Mitigation and what happened | Status | Owner |
|---|---|---|---|---|---|---|
| R-01 | **CPU over budget** with 8 voices plus the spring. | M to L | H | Chunked control rate (ADR 0011); idle voices are skipped; per-module cost in the notes. Measured: `vibe-check` mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 % against 25 %; gate 13.5 ns, spring 38.5 ns, leveller 20 ns, oscillator 14 - 46 ns per sample per voice. | open: device unknown (OI-10) | INTEGRATOR |
| R-02 | **The gate does not match the reference**, which nobody in the swarm can hear. | H | H | All vactrol constants in one block; objective proxies in `test_lpg`; A/B WAV for the owner. The video was unreachable. | open: owner (OI-01) | LPG, OWNER |
| R-03 | **Integration fails late.** | L | H | Contract first (ADR 0008). It did not happen: the first full link passed `vibe-check` (be07c94). | closed | INTEGRATOR |
| R-04 | **A data race between the flows** shows only on the multi-core device. | M | H | Two-flow rules (ADR 0003); function tags; review A1 - A13 found and fixed ring and recovery faults; open: OI-21, OI-23. | open | INTEGRATOR |
| R-05 | **Scope**: a Digitakt-class sequencer plus song mode in two days. | L | M | It was delivered (all of M3 done). Early step 1, host loop and metronome needed fix waves. | closed | SEQ, UI-SEQ |
| R-06 | **`vibe-check` fails** on a house rule found late. | L | H | Run on the first link: PASSED, and again at every gate run. | closed | INTEGRATOR |
| R-07 | **The UI depends on pads, ENTER or colour.** | M | H | It occurred: review R06 and OI-19. Fixed by F1 LOCK, SURE? / UNDO, the touch keyboard, FOCUS reach; `nopads.json`, `box-locks.json`; contrast 8.2. Residual: the touch targets on the device are unverified. | mitigated | UI-CORE, UI-SEQ |
| R-08 | **Instability**: NaN or runaway feedback. | L | H | Bounded feedback and denormal flush; `test_main` `t_denormal`; torture scripts; vibe-check "no NaN". Open: NaN recovery in the audio flow (OI-21). | mitigated | OSC, LPG, FX |
| R-09 | **Stored projects break** when the contract changes. | L | M | Append-only enums; versioned head file (version stays 1; the view is a trailing block); `rp_keys_cfg` has no reserve byte left, so the next keys field needs a format version. | open: low | PLATFORM |
| R-10 | **The owner is the bottleneck** at the end. | H | H | Section 11 is the one approval list; owner items are 20 of the 23 open issues. The deadline is unclear (OI-06). | open | INTEGRATOR, OWNER |
| R-11 | **Likeness or trademark trouble.** | L | H | Original drawing; product names only in comments (scan of 16 Dec); no `LICENSE` file yet (R-16). | open: low | INTEGRATOR |
| R-12 | **Two agents edit one file** or build while others write. | H | M | It occurred repeatedly: `rp_factory.c`, `test_voice.c`, `test_factory.c`, `rp_fx_params.c` were edited by two agents at the same time, so the gate was red for minutes. File ownership held, but shared tests are shared files. See `retrospective.md`. | occurred, mitigated | INTEGRATOR |
| R-13 | **Tests written against a moving module** go red when the module changes. | H | M | It occurred with `test_osc` (folder) and `test_factory` / `test_voice` (kit). Tests state their targets as bands; change the module and its test in one wave. | occurred, open | INTEGRATOR |
| R-14 | **Sound design by measurement only**: the kit, the effects and the gate are correct on paper and unheard. | H | H | The 13-point checklist; the owner listens (OI-01, OI-02, OI-18, OI-22, OI-30: the 606-style kit and MOTM FULL). | open: owner | OWNER |
| R-15 | **An agent is cut off by a rate limit**, mid-task. | M | M | It occurred: two agents were interrupted; the work resumed with other models from the notes files and the repository. The hand-over notes made that possible (`playbook/sprint-plan.md`). | occurred, mitigated | INTEGRATOR |
| R-16 | **Release hygiene slips**: no `LICENSE`, no tag, SPDX gaps, CI never run, flash check outside the gate. | H | M | T5.4.2.1.b, .d, .e; T0.3.3.1.f (OI-16, OI-26). | open | INTEGRATOR |

## Appendix A. Requirement catalogue

All functional requirements by domain. The Status column is the status of the requirement's story. Non-functional requirements are in section 8, constraints in section 9.

### REQ-ART

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-ART-001 | The mascot shall be an original opossum with its mouth wide open, drawn on the PLAY page and driven by the sound level. | functional | Must | demo | S2.4.1.1 | B06, B16 | in progress |
| REQ-ART-002 | The mascot's animation shall be calm (no flashing) and shall be switchable to a still pose (MOTION CALM, REQ-UI-025). | accessibility | Should | inspection | S2.4.1.1 | B06, B16 | in progress |
| REQ-ART-003 | The firmware shall ship an original `icon.png` (16 : 9, 960 x 540, at most 1 MB). | compliance | Must | inspection | S5.4.1.1 | B06 | done |
| REQ-ART-004 | The mascot shall be a true-to-life, gritty drawing of a Virginia opossum hissing in three-quarter view, authored at 32 and 88 px and drawn large in the icon. | usability | Must | demo | S2.4.2.1 | B06 | done |
| REQ-ART-005 | The mascot shall be authored as data under `data/art/`, rasterised at build time into a generated table, drawn by a blitter with no picture in it, and guarded in the test gate. | maintainability | Must | unit test | S2.4.2.2 | B06 | done |
| REQ-ART-006 | At no mood shall the mascot cover the text beside it; its silhouette shall read on RPC_PANEL and RPC_BG. | accessibility | Must | scripted wasmtest | S2.4.2.1 | B06, B16 | in progress |
| REQ-ART-007 | The mascot shall be seen from a raised three-quarter (isometric) camera, the snout to the lower left, and its open mouth shall be pale flesh pink with no dark mass, reading as open at 32 px on both grounds. | usability | Must | demo | S2.4.2.3, S2.4.2.4 | B06 | deferred |
| REQ-ART-008 | The space between the open jaws shall be see-through and grow monotonically with the mood; the inside of the mouth shall be drawn on the jaws; the lower jaw shall be a separate outlined shape that reads on both grounds at 32 and 88 px. | usability | Must | demo | S2.4.2.4, S2.4.2.5 | B06 | in progress |
| REQ-ART-009 | The mascot shall be the first accepted drawing (side view facing left) with only the mouth changed: no dark red, a see-through gap, small teeth with a canine and a pink gum on each jaw, the tongue on the lower jaw. | usability | Must | demo | S2.4.2.5 | B06 | in progress |

### REQ-DOCS

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-DOCS-001 | The project shall have an SRS organised as Milestone > Epic > Feature > Story > Task, classified by a written taxonomy. | compliance | Must | inspection | S0.4.1.1 | B07 | done |
| REQ-DOCS-002 | Every line of the owner's brief shall trace to requirement IDs and a verification method. | compliance | Must | inspection | S0.4.1.1 | B07 | done |
| REQ-DOCS-003 | The project shall apply the ISE Engineering Fundamentals Playbook and record which practices are adopted, adapted or skipped. | compliance | Must | inspection | S0.4.2.1 | B08, B15 | done |
| REQ-DOCS-004 | Significant design decisions shall be recorded as ADRs in `docs/adr/`. | compliance | Should | inspection | S0.4.2.1 | B08, B15 | done |
| REQ-DOCS-005 | Agents shall work without the owner and raise only brief, actionable approval requests when blocked. | usability | Must | inspection | S0.4.3.1 | B15 | done |
| REQ-DOCS-006 | Each agent shall edit only the files it owns and hand over through `notes/<module>.md`. | constraint | Must | inspection | S0.4.3.1 | B15 | done |
| REQ-DOCS-007 | An operator manual shall be delivered as `docs/OPERATOR-MANUAL.md`, covering every page, the sequencer, the matrix, the keyboard mode, the effects and play without pads. | functional | Must | inspection | S5.3.1.1 | B11, B16 | in progress |
| REQ-DOCS-008 | The manual's parameter reference shall be generated from, or checked against, `RP_PARAM[]` and `RP_FX_PARAM[]`. | usability | Should | inspection | S5.3.1.1 | B11, B16 | in progress |
| REQ-DOCS-009 | Each agent shall leave `notes/<module>.md`; SDK feedback shall be collected in `docs/playbook/engineering-feedback.md`. | compliance | Should | inspection | S5.3.2.1 | B08, B15 | done |
| REQ-DOCS-010 | A 60-second video shall show start, first sound, sequencer, one performance trick and play without pads. | usability | Should | demo | S5.4.4.1 | B01 | ready |
| REQ-DOCS-011 | A ranked list of candidate modules shall be kept in `docs/FUTURE-MODULES.md`; none is in scope unless the owner says so. | functional | Should | inspection | S6.1.1.1 | B14 | done |
| REQ-DOCS-012 | The manual shall give verified steps to play MOTM FULL (changed 17 Dec 2026, ADR 0024: LANTERN removed), how to get a fresh project, what F5 END does, and each kit voice's known miss. | usability | Should | inspection | S5.3.1.2 | B11, B16, B17, B18 | done |
| REQ-DOCS-013 | Factory content counts shall agree in every document, and the links and image paths in `docs/` shall resolve (checked by script). | compliance | Should | inspection | S5.3.1.2 | B11 | done |
| REQ-DOCS-014 | The manual shall have sections 6.9 and 6.10 for the noise and the function generator (controls, ranges, three recipes, what was left out, why own depths), with the reference, signal flow, glossary, DAW list and counts in step; QUICKSTART shall have a kick recipe; ADR 0023 shall record the decision. | usability | Should | inspection | S1.6.11.3 | B19 | done |
| REQ-DOCS-015 | FUTURE-MODULES, SUBMISSION and the README shall mark the noise source and the second envelope as done, keep the remaining candidates and claim nothing unverified. | compliance | Should | inspection | S1.6.11.3 | B19 | done |

### REQ-FX

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-FX-001 | The spring reverb shall have decay (RT60 0.5 - 6 s), tone, drip (dispersion and drive) and mix controls. | functional | Must | unit test | S4.1.1.1 | B09 | done |
| REQ-FX-002 | The spring shall take the mono send bus and add a stereo wet signal to the mix. | functional | Must | unit test | S4.1.1.1 | B09 | done |
| REQ-FX-003 | Each track shall have a send level to the spring (`RP_SEND`). | functional | Must | unit test | S4.1.2.1 | B09 | done |
| REQ-FX-004 | The levelling amplifier shall have PEAK REDUCTION, GAIN (make-up), COMPRESS (about 3 : 1) and LIMIT modes, with a programme-dependent optical release. | functional | Must | unit test | S4.2.1.1 | B09 | done |
| REQ-FX-005 | The levelling amplifier shall be stereo-linked and report its gain reduction in dB. | functional | Must | unit test | S4.2.1.1 | B09 | done |
| REQ-FX-006 | The levelling amplifier shall have a click-free on / off switch. | functional | Must | unit test | S4.2.2.1 | B09 | done |
| REQ-FX-007 | The firmware shall contain exactly two effects: a spring reverb and an LA-2A style levelling amplifier. | constraint | Must | inspection | S4.2.3.1 | B09 | done |
| REQ-FX-008 | Each track shall have level and pan; pan is also a matrix destination. | functional | Must | unit test | S4.3.1.1 | B09 | done |

### REQ-KEYS

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-KEYS-001 | The keyboard shall have an arpeggiator with 5 modes, 8 rates (1/4 - 1/64 including triplets), 1 - 4 octaves and a gate length of 5 - 100 %. | functional | Must | unit test | S2.2.1.1 | B12 | done |
| REQ-KEYS-002 | The keyboard shall have hold (latch), octave (-4..+4), transpose (-12..+12), portamento (0 - 2 s) and legato. | functional | Must | unit test | S2.2.2.1 | B12 | done |
| REQ-KEYS-003 | The keyboard shall offer four preset voltages per track, selectable while playing, as matrix source PRESET. | functional | Must | unit test | S2.2.3.1 | B12 | done |
| REQ-KEYS-004 | Pressure (aftertouch, mod wheel or expression) shall be matrix source PRESSURE, smoothed. | functional | Should | unit test | S2.2.4.1 | B12 | done |
| REQ-KEYS-005 | The key's pitch shall be matrix source KEY (0 = middle C, 1 = +4 octaves). | functional | Should | unit test | S2.2.4.1 | B12 | done |

### REQ-LPG

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-LPG-001 | The gate shall respond to a strike with a fast attack (90 % within 5 ms) and a slow, smooth vactrol decay. | functional | Must | unit test | S1.4.1.1 | B03 | done |
| REQ-LPG-002 | The decay time (T60) shall rise monotonically with `RP_LPG_DECAY`, from tight to a long ringing tail. | functional | Must | unit test | S1.4.1.1 | B03 | done |
| REQ-LPG-003 | The gate shall report its lamp level 0..1 for the display and pad lights (`rp_lpg_glow`). | functional | Must | unit test | S1.4.1.1 | B03 | done |
| REQ-LPG-004 | A closed gate shall attenuate by at least 70 dB. | functional | Must | unit test | S1.4.1.2 | B03 | done |
| REQ-LPG-005 | The gate shall offer three modes: LOWPASS, COMBO and GATE (`RP_LPG_MODE`). | functional | Must | unit test | S1.4.2.1 | B03 | done |
| REQ-LPG-006 | The gate shall have resonance (`RP_LPG_RESO`) that stays stable and bounded at every setting. | functional | Should | unit test | S1.4.2.1 | B03 | done |
| REQ-LPG-007 | Velocity shall scale the strike by `RP_LPG_VEL`. | functional | Should | unit test | S1.4.2.1 | B03 | done |
| REQ-LPG-008 | The gate's behaviour shall match the owner's reference recording as closely as possible, with a slow vactrol; acceptance is by the owner's listening test. | functional | Must | listening test | S1.4.3.1 | B03 | in progress |
| REQ-LPG-009 | The supplied reference recording shall be analysed and kept as a table of 19 scored targets with tolerances. | functional | Should | inspection | S1.6.4.1 | B03 | done |
| REQ-LPG-010 | In LOWPASS the level shall stay flat as the cutoff moves up to RESO about 0.72, with an extra pole for the roll-off. | functional | Must | unit test | S1.6.4.3 | B03 | done |
| REQ-LPG-011 | The cutoff attack shall creep as the reference does (rms 0.08 oct against 0.2 allowed) and the release shall be fast, then slower. | functional | Should | unit test | S1.6.4.3 | B03 | done |
| REQ-LPG-012 | In the dark setting the gate shall close 20 dB or more between steps and the ON steps shall swell as in the reference. Met 17 Dec 2026: 23.2 dB. | functional | Should | unit test | S1.6.4.3, S1.6.6.1 | B03 | done |
| REQ-LPG-013 | The reference-matched cell of the gate shall act only in LOWPASS between RESO 0.6 and 0.9; below RESO 0.6, and in COMBO and GATE, the output shall be bit-identical to before the pass. | functional | Must | unit test | S1.6.6.1 | B03 | done |
| REQ-LPG-014 | The reference's whole synth segment shall be analysed bar by bar (cutoff, the bass's way of playing, the drums) and kept in `notes/motm-full.md`. | functional | Should | inspection | S1.6.7.1 | B03, B18 | done |
| REQ-LPG-015 | The bass of the chain shall carry the hand sweep in its velocities (LPG VEL 1.0, ENV -> LPG 72, amount = v x 72 / 127), fitted in a closed loop: since the refit of 18 Dec 2026, 0.027 oct rms and 0.11 oct at most per step over the 526 readable steps (the earlier 0.036 oct rms / 0.25 oct per bar no longer held with the current engine). | functional | Should | unit test | S1.6.7.2 | B03, B18 | done |

### REQ-MOD

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-MOD-001 | Each track shall have an attack / sustain / decay envelope with TRANSIENT, SUSTAINED and SELF-CYCLING modes. | functional | Must | unit test | S1.5.1.1 | B12 | done |
| REQ-MOD-002 | The envelope shall be triggered by KEY (notes and sequencer trigs), by the PULSER, or by BOTH (`RP_ENV_TRIG`). | functional | Must | unit test | S1.5.1.1 | B12 | done |
| REQ-MOD-003 | Each track shall have a pulser with OFF, FREE (0.1 - 40 Hz) and SYNC (1/1 - 1/32 including triplets) modes. | functional | Must | unit test | S1.5.2.1 | B12 | done |
| REQ-MOD-004 | Each track shall have a random source with rate (0.05 - 50 Hz) and a stepped-to-smooth control; a note also draws a new value. | functional | Must | unit test | S1.5.3.1 | B12 | done |
| REQ-MOD-005 | Each track shall have a sequential voltage source with 3, 4 or 5 stages, clocked by KEY or by the PULSER. | functional | Must | unit test | S1.5.4.1 | B12 | done |
| REQ-MOD-006 | Each track shall have a matrix of 8 sources (ENV, MOD, RANDOM, PULSER, PRESS, KEY, SVS, PRESET) by 8 destinations (PITCH, SCAN, WIDTH, FOLD, FM, LPG, M.RATE, PAN). | functional | Must | unit test | S2.1.1.1 | B10 | done |
| REQ-MOD-007 | Each route shall be ON or OFF and have a bipolar amount of -100..+100; an OFF route contributes nothing. | functional | Must | unit test | S2.1.1.1 | B10 | done |
| REQ-MOD-008 | The envelope shall reach the low pass gate only through the matrix route ENV -> LPG (no hard-wired path). | functional | Must | unit test | S2.1.1.2 | B10, B03 | done |
| REQ-MOD-009 | Stretch modules shall be started only after M5 is complete and with the owner's approval. | constraint | Could | inspection | S6.1.2.1 | B14, B15 | deferred |
| REQ-MOD-010 | Each track shall have a noise source (NOISE, N.COLOR) mixed into the gate's input, with a repeatable per-track generator separate from RANDOM. | functional | Should | unit test | S1.6.9.1 | B19 | done |
| REQ-MOD-011 | The noise colours shall be -3, 0 and +3 dB per octave within 0.5 dB from 50 Hz to 15 kHz, at the same RMS, independent between tracks. | performance | Should | unit test | S1.6.9.1 | B19 | done |
| REQ-MOD-012 | Each track shall have a function generator (F.ATK, F.DEC 1 ms to 10 s, F.MODE TRANSIENT / SUSTAINED / CYCLE) started by RP_ENV_TRIG's events, with ST.fg. | functional | Should | unit test | S1.6.10.1 | B19 | done |
| REQ-MOD-013 | The function generator shall act through lockable depths F>PITCH (plus or minus 48 st), F>GATE and F>NOISE; the matrix shall stay 8 x 8. | functional | Should | unit test | S1.6.10.2 | B19 | done |

### REQ-OSC

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-OSC-001 | The oscillator shall produce harmonics 1 - 8 of the principal pitch, each with its own level (`RP_H1` .. `RP_H8`). | functional | Must | unit test | S1.1.1.1 | B02 | done |
| REQ-OSC-002 | The oscillator output shall stay at a nominal peak of +/-1 and contain no NaN or infinity for any parameter values. | functional | Must | unit test | S1.1.1.1 | B02 | done |
| REQ-OSC-003 | Harmonics at or above the Nyquist frequency shall be faded out, at any supported sample rate. | functional | Should | unit test | S1.1.1.2 | B02 | done |
| REQ-OSC-004 | The oscillator shall have a scan window over the harmonics with centre, width, tilt and a mix against the sliders (`RP_SCAN_*`). | functional | Must | unit test | S1.1.2.1 | B02 | done |
| REQ-OSC-005 | The oscillator shall report the harmonic levels in force for the display (`rp_osc_harm`). | functional | Must | unit test | S1.1.2.1 | B02 | done |
| REQ-OSC-006 | The oscillator shall track notes at 1 V/oct equivalent with TUNE (+/-24 semitones) and FINE (+/-100 cents). | functional | Must | unit test | S1.1.3.1 | B02 | done |
| REQ-OSC-007 | A modulation oscillator shall frequency-modulate (`RP_FM`) and ring-modulate (`RP_AM`) the principal oscillator. | functional | Must | unit test | S1.2.1.1 | B02 | done |
| REQ-OSC-008 | The modulation oscillator shall have a LOW range (0.05 - 50 Hz) and a HIGH range (ratio 0.25 - 16 of the principal pitch) and a shape morph sine - triangle - saw - square. | functional | Must | unit test | S1.2.1.1 | B02 | done |
| REQ-OSC-009 | The modulation oscillator's value shall be available as matrix source MOD (`rp_osc_mod_value`). | functional | Must | unit test | S1.2.1.1 | B02 | done |
| REQ-OSC-010 | A wavefolder shall add harmonics with depth (`RP_FOLD`) and symmetry (`RP_SYM`); at depth 0 it shall be transparent. | functional | Must | unit test | S1.3.1.1 | B02, B13 | done |
| REQ-OSC-011 | A 'wood' stage (resonant body plus soft asymmetric saturation) shall add woody harmonics with amount (`RP_WOOD`) and size (`RP_WOOD_TONE`); at amount 0 it shall be transparent. | functional | Must | unit test | S1.3.2.1 | B13 | in progress |
| REQ-OSC-012 | The voice as a whole shall maximise rich, woody harmonics, as judged by the owner in a listening test. | functional | Must | listening test | S1.3.2.1 | B13 | in progress |
| REQ-OSC-013 | The instrument shall have eight tracks; each track is one monophonic voice: oscillator, wavefolder, wood, low pass gate, level, pan, send. | functional | Must | unit test | S1.6.1.1 | B01, B02, B03 | done |
| REQ-OSC-014 | The firmware shall ship a pool of factory sounds that show the harmonic oscillator, the folder, the wood body and the gate. | functional | Should | demo | S1.6.3.1 | B01, B13 | done |
| REQ-OSC-015 | The factory kit and the demo A01 shall be voiced against measured targets and then judged by the owner's ears. | functional | Should | listening test | S1.6.3.2 | B02, B13 | done |
| REQ-OSC-016 | `RP_SERIES` shall add sine partials 9 to 512 continuing the 1/k series, band-limited and following TILT; at 0 the output is bit-identical. | functional | Must | unit test | S1.6.4.2 | B02, B03 | done |
| REQ-OSC-017 | The factory pool shall be appended with sounds 20 - 23 (ACID 292, ACID COMBO, ACID SLOW, MOTM ACID) and patterns A03 and A04. | functional | Should | unit test | S1.6.4.4 | B01, B03 | done |
| REQ-OSC-018 | Deferred: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song. The factory pool shall be appended with sounds 24 - 30 (ROOT, PEDAL, BLOOM, GLASS, HOLLOW, AIR, FULL SAW) and patterns B01 - B07, with song rows 1 - 7 (END on row 7); sounds 1 - 23 and A01 - A04 shall stay bit-identical. | functional | Should | unit test | S1.6.5.1 | B17 | deferred |
| REQ-OSC-019 | Deferred: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song. LANTERN shall stop at its END after 228.9 s, peak -4.0 dBFS before the clipper, loudest rows -17.4 / -17.2 dBFS RMS, no gap, silence after the END. | performance | Should | scripted wasmtest | S1.6.5.2 | B17 | deferred |
| REQ-OSC-020 | The factory project shall hold C01 - C16 and D01 - D03 (MOTM FULL, 74 bars at 95.9 bpm) on song rows 1 - 19 with one END, on row 19, and the drums on their own tracks (changed 17 Dec 2026, ADR 0024; was rows 8 - 26). | functional | Should | unit test | S1.6.7.3 | B18 | done |
| REQ-OSC-021 | MOTM FULL, from a fresh project's SONG + PLAY (row 1; changed 17 Dec 2026, ADR 0024: was row 8 with BPM/PAT pressed), shall stop at its END after 185.2 s, peak -1.44 dBFS before the clipper, RMS -19.7 dBFS, drums 370 / 370 track-bars right, silence after the END. | performance | Should | scripted wasmtest | S1.6.7.3 | B18 | done |
| REQ-OSC-022 | The factory pool shall be appended with sounds 31 - 36 (606 KICK, SNARE, HAT, OPENHAT, CYMBAL, TOM), made only from existing modules, in GATE mode, with no sample (the first kit also had no noise source; rebuilt with NOISE and the function generator: REQ-OSC-024). | functional | Should | unit test | S1.6.8.1 | B18 | done |
| REQ-OSC-023 | Each kit voice shall be scored against the reference and its biggest miss written down in the notes and the manual. | usability | Should | inspection | S1.6.8.2 | B18 | done |
| REQ-OSC-024 | The kit's kick, snare, hat, cymbal and tom shall be rebuilt with NOISE and the function generator; the open hat shall be unchanged; no samples. | functional | Should | unit test | S1.6.12.1 | B19 | done |
| REQ-OSC-025 | Each rebuilt voice shall be scored with the reference's measures and its before and after values written down (kick 228 Hz start, snare 1 - 2 kHz at -9.4 to -9.7 dB, hat cost 0.767, cymbal cost 0.943). | performance | Should | unit test | S1.6.12.1 | B19 | done |

### REQ-PLATFORM

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-PLATFORM-001 | The project shall build to one `.wasm` and one `.zip` with a single command. | constraint | Must | inspection | S0.1.1.1 | B01 | done |
| REQ-PLATFORM-002 | All shared types, state and module APIs shall be declared in `rp.h`, tagged with the flow allowed to call them. | constraint | Must | inspection | S0.2.1.1 | B15 | done |
| REQ-PLATFORM-003 | Track parameters shall be stored normalised 0..1 and described by one descriptor table (`RP_PARAM[]`); their order is append-only. | constraint | Must | inspection | S0.2.1.1 | B15 | done |
| REQ-PLATFORM-004 | Only the control flow shall write `RP`; only the audio flow shall write `ST`; every field shared across flows shall be at most 32 bits. | constraint | Must | inspection | S0.2.3.1 | B15 | in progress |
| REQ-PLATFORM-005 | Control-to-audio requests shall travel through a single-writer / single-reader ring that refuses ordinary requests (and reports it) when nearly full; critical requests are never dropped (REQ-PLATFORM-020). | functional | Must | unit test | S0.2.3.1 | B15 | in progress |
| REQ-PLATFORM-006 | The voice shall fill the status fields the display needs (`ST.glow`, `ST.harm`, `ST.src`, `ST.gate`, `ST.note`). | functional | Must | unit test | S1.6.1.1 | B01, B02, B03 | done |
| REQ-PLATFORM-007 | Every parameter shall have a permanent id, a name, an abbreviation of at most 7 characters, a default and a natural-unit formatter. | usability | Must | unit test | S1.6.2.1 | B16 | done |
| REQ-PLATFORM-008 | The firmware shall play at once after start: a factory kit of 8 distinct sounds, and PLAY shall play the demo song MOTM FULL from row 1 (changed 17 Dec 2026, ADR 0025: was a demo pattern in A01). | usability | Must | scripted wasmtest | S1.6.3.1, S1.6.13.1 | B01, B13, B20 | in progress |
| REQ-PLATFORM-009 | The master chain shall be: dry + spring, levelling amplifier, master level, soft clip; the output shall always stay within +/-1. | functional | Must | scripted wasmtest | S4.3.2.1 | B09 | done |
| REQ-PLATFORM-010 | The firmware shall implement the four SDK callbacks with `VIBE_PARALLEL_AUDIO` and work in one flow and in two. | compliance | Must | vibe-check | S5.1.1.1 | B01 | done |
| REQ-PLATFORM-011 | Audio shall be rendered in chunks of at most 32 frames (the control rate), split at event boundaries. | constraint | Must | unit test | S5.1.1.1 | B01 | done |
| REQ-PLATFORM-012 | Notes from the device's keys shall play the selected track; MIDI and DAW notes shall play the selected track (OMNI, the default) or the track of their channel (MULTI) (ADR 0020); bend and pressure are passed on. | functional | Must | scripted wasmtest | S5.1.1.1 | B01 | done |
| REQ-PLATFORM-013 | The project shall be saved automatically a short time after the last edit and loaded at start. | functional | Must | scripted wasmtest | S5.1.2.1 | B01 | done |
| REQ-PLATFORM-014 | The stored format shall carry a version and a size check; an unreadable file falls back to the factory project. | functional | Must | unit test | S5.1.2.1 | B01 | done |
| REQ-PLATFORM-015 | The firmware shall expose per-track DAW parameters with permanent ids, the SDK mixer ids for 8 tracks, and Editor groups. | functional | Should | vibe-check | S5.1.3.1 | B01 | done |
| REQ-PLATFORM-016 | The firmware shall contain no controller-specific code. | compliance | Must | inspection | S5.1.3.1 | B01 | done |
| REQ-PLATFORM-017 | The release shall be one `.zip` with a correct `firmware.json`; sources carry SPDX `GPL-3.0-or-later` lines. | compliance | Must | inspection | S5.4.2.1 | B01 | in progress |
| REQ-PLATFORM-018 | The release shall be submitted to the hub by the owner before the challenge deadline; the swarm prepares everything but the submission itself. | compliance | Must | demo | S5.4.3.1 | B01, B15 | ready |
| REQ-PLATFORM-019 | MIDI shall be OMNI by default with a MULTI mode in which channels 1 - 8 play tracks 1 - 8; the mode is stored. | functional | Should | scripted wasmtest | S5.1.1.2 | B01, B16 | done |
| REQ-PLATFORM-020 | The command ring shall never drop a critical command (note off, all off, stop, pedal up) and shall coalesce bend and pressure. | functional | Must | unit test | S0.2.3.2 | B01, B15 | done |
| REQ-PLATFORM-021 | The sustain pedal (CC 64 and the pedal switch) shall hold notes; pedal up shall release them. | functional | Should | unit test | S5.1.1.2 | B01, B12 | done |
| REQ-PLATFORM-022 | The saved project shall also hold the place on the screen, the MIDI mode and MOTION. | functional | Should | scripted wasmtest | S5.1.2.1 | B01, B16 | done |
| REQ-PLATFORM-023 | Parameters 49 to 56 shall be appended (57 in all); older project files shall load with them at their defaults; the DAW map shall list 18 per track within 256. | compliance | Must | unit test | S1.6.10.3 | B19 | done |
| REQ-PLATFORM-024 | Factory content and a fresh project's settings shall be text in `data/factory/`, written by `rp_store.c`'s writer into the `.wasm` and loaded by the loader of a saved project; no C code builds content. | maintainability | Must | unit test | S5.1.4.1 | B21 | done |
| REQ-PLATFORM-025 | The embedded files shall load and save to the same bytes; text, built, written back and built again shall give the same bytes. | maintainability | Must | unit test | S5.1.4.1 | B21 | done |
| REQ-PLATFORM-026 | A guard in `tools/test.sh` shall fail when content returns to C, a generated file is tracked, the data does not rebuild to the same bytes, or another test reads the factory data. | maintainability | Must | unit test | S5.1.4.1 | B21 | done |
| REQ-PLATFORM-027 | A project saved by the firmware shall export to the `data/factory` text format and build back to the saved files, byte for byte. | functional | Should | scripted wasmtest | S5.1.4.2 | B21 | done |
| REQ-PLATFORM-028 | A slot shall hold the working project's own files and loader; a save shall complete before the old copy goes, so a full store, a failed write or a damaged / newer slot never changes the working project or the slot's old copy, and says so. | reliability | Must | unit test | S3.3.3.1 | B22 | in progress |
| REQ-PLATFORM-029 | The working project shall keep its slot, name and UNSAVED state across a restart (the head's META block); a lasting UNSAVED chip shall show while its slot does not hold its changes. | usability | Must | unit test | S3.3.3.1 | B22 | in progress |

### REQ-QA

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-QA-001 | Each module shall be checkable for the wasm target on its own, without linking the whole firmware. | constraint | Must | inspection | S0.1.2.1 | B15 | done |
| REQ-QA-002 | Every module shall have native unit tests that run with ASan / UBSan against the SDK's own `vd_*` maths and exit non-zero on failure. | constraint | Must | unit test | S0.3.1.1 | B08 | done |
| REQ-QA-003 | The linked firmware shall have scripted `wasmtest` performances covering each page and the main play paths. | functional | Should | scripted wasmtest | S0.3.2.1 | B08 | done |
| REQ-QA-004 | A change shall be committed to main only after the quality gate is green: wasmcheck, native tests, build, `vibe-check`, smoke script. | compliance | Must | vibe-check | S0.3.3.1 | B08 | in progress |
| REQ-QA-005 | `vibe-check` shall end with PASSED on the release build. | compliance | Must | vibe-check | S5.2.1.1 | B01 | done |
| REQ-QA-006 | The CPU cost of 8 voices plus both effects shall be measured and kept within the budget in NFR-PERF-001. | performance | Must | vibe-check | S5.2.2.1 | B01 | done |
| REQ-QA-007 | The audio engine shall be reviewed by a separate agent and every finding shall get a resolution. | compliance | Should | inspection | S5.2.3.1 | B08, B15 | done |
| REQ-QA-008 | The user interface shall be reviewed by a separate agent against the UI guide and NFR-A11Y; every finding is fixed or listed. | compliance | Should | inspection | S5.2.3.2 | B08, B16 | done |
| REQ-QA-009 | A script shall measure the flash rate of the animated parts: at most 2 cycles in any second in MOTION FULL and 1 in the run in CALM. | accessibility | Must | scripted wasmtest | S0.3.4.1 | B06, B16 | done |
| REQ-QA-010 | The build shall render A/B listening files of the reference against ours (open, tail, dark), a sweep and A04, for the owner to judge. | usability | Should | listening test | S1.6.4.6 | B03 | in progress |
| REQ-QA-011 | Deferred: removed at the owner's request on 2026-12-17; MOTM FULL is the single demo song. The build shall render listening files of LANTERN and a 12-point checklist; the owner shall judge them. | usability | Should | listening test | S1.6.5.3 | B17 | deferred |
| REQ-QA-012 | The build shall render `motm-full.wav`, `motm-full-fx.wav` and `motm-ab-drums.wav` and an 11-question checklist; the owner shall judge them. | usability | Should | listening test | S1.6.7.4 | B18 | in progress |
| REQ-QA-013 | The build shall render `606-kit.wav`; the owner shall judge the kit. | usability | Should | listening test | S1.6.8.3 | B18 | in progress |
| REQ-QA-014 | Sounds 1 - 30, A01 - A04 and B01 - B07 shall render bit-identically before and after the noise and the function generator (105 renders). | compliance | Must | unit test | S1.6.10.3 | B19 | done |
| REQ-QA-015 | With the rebuilt kit MOTM FULL's drums shall sit 1.9 - 2.3 dB under the bass, 370 of 370 drum bars right, onsets within 2.2 ms. | performance | Should | unit test | S1.6.12.2 | B19 | done |
| REQ-QA-016 | The build shall provide the noise, kit and MOTM listening files and the owner's checklist; the owner shall judge them. | usability | Should | listening test | S1.6.12.3 | B19 | in progress |
| REQ-QA-017 | Tests that need busy multi-track patterns shall load them from fixture files under `tests/fixtures/`, not from the factory content; coverage of the removed demo patterns shall not shrink. | compliance | Must | unit test | S1.6.13.1 | B20 | done |

### REQ-SEQ

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-SEQ-001 | The voice shall apply per-step parameter locks that override the sound's values until the next trig. | functional | Must | unit test | S1.6.1.2 | B04 | done |
| REQ-SEQ-002 | Sequencer events shall fire within +/-1 sample of their ideal time, without drift, at any supported sample rate and block size. | performance | Must | unit test | S3.1.1.1 | B04 | done |
| REQ-SEQ-003 | The sequencer resolution shall be 24 ticks per step. | functional | Must | unit test | S3.1.1.1 | B04 | done |
| REQ-SEQ-004 | The sequencer shall follow the host transport (play, stop, tempo, position) when there is one, and its own tempo (30 - 300 BPM) when there is none. | functional | Must | scripted wasmtest | S3.1.1.2 | B04 | done |
| REQ-SEQ-005 | Tempo shall be global or per pattern (`RP.tempo_per_pattern`). | functional | Should | unit test | S3.1.1.2 | B04 | done |
| REQ-SEQ-006 | Each track shall have up to 64 steps; a note trig has note, velocity, length (0.25 - 63.5 steps or INF), slide and accent. | functional | Must | unit test | S3.1.2.1 | B04 | done |
| REQ-SEQ-007 | Any of the 57 track parameters shall be lockable per step, on up to 8 lock lanes per track per pattern. | functional | Must | unit test | S3.1.2.2 | B04 | done |
| REQ-SEQ-008 | A lock on a step without a note trig shall form a trigless trig that applies locks without striking. | functional | Must | unit test | S3.1.2.2 | B04 | done |
| REQ-SEQ-009 | Trigs shall support the conditions FILL, PRE, NEI, 1ST (each with its inverse), 21 probability values from 1 % to 99 %, and the 35 A:B ratios with B = 2..8. | functional | Must | unit test | S3.1.3.1 | B04 | done |
| REQ-SEQ-010 | Each trig shall have micro timing of -23..+23 in 1/24 steps. | functional | Should | unit test | S3.1.3.2 | B04 | done |
| REQ-SEQ-011 | Each trig shall have a retrig setting (off or one of 8 rates) that repeats the strike across the step's length. | functional | Should | unit test | S3.1.3.2 | B04 | done |
| REQ-SEQ-012 | Pattern length shall be 1 - 64 steps with 7 speeds (1/8x - 2x), either for the whole pattern or per track, with a master length. | functional | Must | unit test | S3.1.4.1 | B04 | done |
| REQ-SEQ-013 | Each pattern shall have swing of 50 - 80 %. | functional | Should | unit test | S3.1.4.1 | B04 | done |
| REQ-SEQ-014 | There shall be 64 patterns in 4 banks (A - D) of 16; a pattern can be cued for the end of the current one or switched at once. | functional | Must | unit test | S3.2.1.1 | B04 | done |
| REQ-SEQ-015 | Each pattern shall hold its own kit of 8 sounds; a never-used pattern inherits the kit of the pattern left. | functional | Must | unit test | S3.2.1.1 | B04 | done |
| REQ-SEQ-016 | Tracks shall have mute and solo; mute stops the sequencer's trigs but not live playing. | functional | Must | unit test | S3.2.2.1 | B04 | done |
| REQ-SEQ-017 | A FILL control shall enable FILL-conditioned trigs while held. | functional | Must | unit test | S3.2.2.1 | B04 | done |
| REQ-SEQ-018 | Live recording shall write played notes to the playing step, keeping micro timing. | functional | Should | unit test | S3.2.3.1 | B04 | done |
| REQ-SEQ-019 | Song mode shall play up to 64 rows; each row has a pattern, 1 - 64 repeats, per-row track mutes and an END flag; the song can loop. | functional | Must | unit test | S3.3.1.1 | B04 | done |
| REQ-SEQ-020 | The player shall be able to jump the song to a row; the jump lands at the end of the pattern, or at once when stopped. | functional | Should | unit test | S3.3.1.1 | B04 | done |
| REQ-SEQ-021 | Steps, tracks and patterns shall have copy, paste and clear; tracks can be shifted left and right. | functional | Should | unit test | S3.4.4.1 | B04, B16 | done |
| REQ-SEQ-022 | When the host loops, the sequencer shall wrap on the exact frame of the loop point. | functional | Should | unit test | S3.1.1.3 | B04 | done |
| REQ-SEQ-023 | The metronome shall click on the quarter notes of the sequencer clock at every pattern scale. | functional | Should | unit test | S3.2.4.1 | B04 | done |
| REQ-SEQ-024 | A negative micro timing on step 1 shall play at the end of the previous round, once. | functional | Should | unit test | S3.1.3.3 | B04 | done |
| REQ-SEQ-025 | A PROJECT section shall offer SAVE, SAVE AS (slot + name by encoders, DATA, pads, touch), LOAD (a slot or the factory demo) and UNDO. | functional | Must | unit test | S3.3.3.1 | B22 | in progress |
| REQ-SEQ-026 | The number of slots shall be a named constant derived from the tightest store (`RP_SLOTS` = 7). | functional | Must | unit test | S3.3.3.1 | B22 | in progress |
| REQ-SEQ-027 | NEW shall load the blank project from data (`new-project.txt`): INIT everywhere, no notes, no song, its effects, keyboard and tempo; it keeps only MOTION, the MIDI mode and the slots; UNDO brings the old one back. | functional | Must | unit test | S3.3.3.2 | B22 | in progress |
| REQ-SEQ-028 | CLEAR ALL PATTERNS shall erase every trig, lock and lane in all 64 patterns and the song rows, and keep kits, lengths, tempos, effects, mutes and slots. | functional | Should | unit test | S3.3.3.3 | B22 | in progress |
| REQ-SEQ-029 | CLEAR ALL TRACKS shall set every track's sound in all 64 patterns to the blank kit, and keep every trig, lock, the song, tempos, effects and slots. | functional | Should | unit test | S3.3.3.3 | B22 | in progress |
| REQ-SEQ-030 | The library shall hold INIT (data, last), the plain init sound; the empty pattern's kit is INIT x 8; a note on it is audible, below full scale, without DC. | functional | Must | unit test | S3.3.3.5 | B22, B23 | in progress |

### REQ-UI

| ID | Requirement | Type | Priority | Verification | Story | Brief | Status |
|---|---|---|---|---|---|---|---|
| REQ-UI-001 | All pages shall use the shared palette, layout constants, widgets and page interface of `rp_ui.h`. | constraint | Must | inspection | S0.2.2.1 | B05, B16 | done |
| REQ-UI-002 | On the MATRIX page the 16 pads shall toggle routes on and off; they show a movable 4 x 4 window of the 8 x 8 matrix. | functional | Must | scripted wasmtest | S2.1.2.1 | B10 | done |
| REQ-UI-003 | The MATRIX page shall show all 64 routes, their state and the pad window on the display. | functional | Must | scripted wasmtest | S2.1.2.1 | B10 | done |
| REQ-UI-004 | The amount of the selected route shall be editable with an encoder, shown as a signed number. | functional | Must | scripted wasmtest | S2.1.2.1 | B10 | done |
| REQ-UI-005 | Every route shall be selectable and toggleable without pads: with encoders and buttons, with FOCUS, and by touch. | accessibility | Must | scripted wasmtest | S2.1.3.1 | B10, B16 | done |
| REQ-UI-006 | A KEYS page (K4) shall give access to every keyboard setting. | functional | Must | scripted wasmtest | S2.2.5.1 | B12 | done |
| REQ-UI-007 | The UI shall have seven pages in the house layout: PLAY (start page, RETURN), SOUND (K1), GATE (K2), MATRIX (K3), KEYS (K4), FX (K5), SEQ (K6). | functional | Must | scripted wasmtest | S2.3.1.1 | B05, B16 | done |
| REQ-UI-008 | Encoder A shall choose the track, B the sound, DATA the pattern, on every page. | usability | Must | scripted wasmtest | S2.3.1.1 | B05, B16 | done |
| REQ-UI-009 | The PLAY page shall show the sound's name in large type and the four values of encoders 1 - 4. | usability | Must | scripted wasmtest | S2.3.1.1 | B05, B16 | done |
| REQ-UI-010 | The screen shall be styled as a Buchla-inspired panel: red panel, cream silk-screen lettering, colour-coded slider caps and banana jacks. | usability | Must | demo | S2.3.2.1 | B05 | done |
| REQ-UI-011 | Every control shown on the display shall be registered with FOCUS (`vf_*`) on every page; FOCUS also reaches the header and the tabs. | accessibility | Must | scripted wasmtest | S2.3.3.1 | B16 | done |
| REQ-UI-012 | HOME tapped shall show the controls of the open page (`vg_controls`); HOME again or RETURN closes it. | compliance | Must | vibe-check | S2.3.3.2 | B16 | in progress |
| REQ-UI-013 | Tabs, track selectors, steps and matrix jacks shall answer a tap; value columns a drag; encoder positions are reported with `vibe_led_ring`. | usability | Should | vibe-check | S2.3.3.3 | B16 | done |
| REQ-UI-014 | State shall never be shown by colour alone; a second cue (shape, text, position or brightness) is always present. | accessibility | Must | inspection | S2.3.4.1 | B16 | done |
| REQ-UI-015 | Lettering shall keep a contrast ratio of at least 4.5 : 1; `RPC_DIM` shall not be used for lettering on the red panel colours. | accessibility | Must | inspection | S2.3.4.1 | B16 | done |
| REQ-UI-016 | No element shall blink faster than 2 Hz; blinking is limited to small cells. | accessibility | Must | inspection | S2.3.4.1 | B16 | done |
| REQ-UI-017 | A SONG tab shall list the rows and allow insert, delete and edit of pattern, repeats, mutes and END, plus the song mode and loop switches. | functional | Must | scripted wasmtest | S3.3.2.1 | B04 | done |
| REQ-UI-018 | A GRID tab shall show the selected track's steps in pages of 16 on the pads and the display; a pad toggles its step. | functional | Must | scripted wasmtest | S3.4.1.1 | B04 | done |
| REQ-UI-019 | While a step is held or chosen, the four values shall edit that step's parameter locks; a STEP tab edits note, velocity, length, micro timing, condition and retrig. | functional | Must | scripted wasmtest | S3.4.2.1 | B04 | done |
| REQ-UI-020 | A locked value shall be marked by a lock mark as well as by the lock colour. | accessibility | Must | inspection | S3.4.2.1 | B04 | done |
| REQ-UI-021 | The sequencer shall be fully usable without pads and keys: A chooses the step, B its note, DATA push toggles it, encoders 1 - 4 edit its values. | accessibility | Must | scripted wasmtest | S3.4.3.1 | B04, B16 | done |
| REQ-UI-022 | Every hold-and-turn gesture shall have a latched equivalent that needs no held control. | accessibility | Must | scripted wasmtest | S3.4.3.1 | B04, B16 | done |
| REQ-UI-023 | Destructive actions shall need a deliberate second gesture and shall name what they did. | accessibility | Should | scripted wasmtest | S3.4.4.1 | B04, B16 | done |
| REQ-UI-024 | The FX page (K5) shall have SPRING, LEVELER and MIXER tabs. | functional | Must | scripted wasmtest | S4.3.1.1 | B09 | done |
| REQ-UI-025 | The PLAY page shall have a MOTION switch (FULL / CALM) driven by a time-based smoother; CALM shows a still pose; the choice is stored. | accessibility | Must | scripted wasmtest | S2.3.4.2 | B06, B16 | done |
| REQ-UI-026 | A legend strip shall name and show the control in use, show toasts for 2.2 s and chips for lasting state. | usability | Should | scripted wasmtest | S2.3.4.3 | B05, B16 | done |
| REQ-UI-027 | SHIFT shall latch, with a chip, so that no two buttons are held. | accessibility | Must | scripted wasmtest | S2.3.4.4 | B16 | done |
| REQ-UI-028 | The KEYS page shall show a touch keyboard that plays notes. | accessibility | Should | scripted wasmtest | S2.3.3.4 | B12, B16 | done |
| REQ-UI-029 | Destructive actions shall ask SURE? within 3 s, and one UNDO shall restore the state before the last one. | accessibility | Should | scripted wasmtest | S3.4.4.2 | B04, B16 | done |
| REQ-UI-030 | SOUND · SCAN shall offer SERIES on F2 by encoder and touch alone, state it in words and in %, and list it in HOME. | accessibility | Should | scripted wasmtest | S1.6.4.5 | B02, B16 | done |
| REQ-UI-031 | SOUND shall have a NOISE tab (NOISE, N.COLOR, F>NOISE) reachable without pads or keys, stating its state in words, with a still chart. | accessibility | Should | scripted wasmtest | S1.6.11.1 | B16, B19 | done |
| REQ-UI-032 | GATE shall have a FUNCTION tab (F1 TIMES, F2 DEPTHS) with bipolar depths from the centre, step names, depths in words and a lamp that obeys the smoothing helper. | accessibility | Should | scripted wasmtest | S1.6.11.2 | B16, B19 | done |
| REQ-UI-033 | The SOUND and GATE overviews shall stay at 11 rows with no row cut. | accessibility | Should | scripted wasmtest | S1.6.11.2 | B16, B19 | done |
| REQ-UI-034 | Every project-wide destructive action shall open one warning (name, three plain lines, CANCEL first, a state line) and need the wide key F2 - F6 or pad 16 held 1.5 s of audio time; an early release does nothing; it runs once; anything else closes it. | accessibility | Must | unit test | S3.3.3.4 | B16, B22 | in progress |
| REQ-UI-035 | The confirm shall also work without a hold: DATA right 12 detents, then one press (FOCUS, NFR-A11Y-011); MOTION CALM shows a stepped bar; nothing blinks. | accessibility | Must | unit test | S3.3.3.4 | B16, B22 | in progress |
| REQ-UI-036 | The vibe-check random mix shall never complete a confirm; the action stops the sequencer through the ring with no click. | reliability | Must | unit test | S3.3.3.4 | B22 | in progress |
| REQ-UI-037 | SOUND F6 INIT puts INIT on the selected track, with SURE? and UNDO; B browses to INIT. | functional | Should | unit test | S3.3.3.5 | B23 | in progress |
| REQ-UI-038 | PROJECT is a section of its own, opened from every page by a chip always in one place, SHIFT + REC and MENU; a described list; BACK returns. | usability | Must | unit test | S3.3.3.6 | B23 | in progress |

