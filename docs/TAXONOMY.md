# THE RED PANEL – Taxonomy

> **Summary**
>
> - **What this is.** The classification scheme used by [`SRS.md`](SRS.md) and by every other project document.
> - **Part 1** defines the five levels of work: Milestone > Epic > Feature > Story > Task, with an ID grammar.
> - **Part 2** defines the facets (labels) put on each item, each with a fixed list of allowed values.
> - **Part 3** defines the ID schemes for requirements, decisions, risks and open issues.
> - **Part 4** is the glossary. Any word that is not everyday English is explained there.

## 1. The work hierarchy

Work is split into five levels. Each level answers one question.

| Level | Question it answers | Size | ID grammar | Example |
|---|---|---|---|---|
| **Milestone** | *When* are we at a safe stopping point? | Hours to a day | `M<n>` | `M2` |
| **Epic** | *Which large capability* are we building? | One module or one area | `E<m>.<n>` | `E2.3` |
| **Feature** | *What can the product do* when this is finished? | One visible ability | `F<m>.<e>.<n>` | `F2.3.1` |
| **Story** | *Who needs what, and why?* | One need, testable | `S<m>.<e>.<f>.<n>` | `S2.3.1.1` |
| **Task** | *What does one agent do next?* | Half a day or less | `T<m>.<e>.<f>.<s>.<letter>` | `T2.3.1.1.a` |

Rules for IDs:

- The numbers of the parents are part of the ID. `T2.3.1.1.a` is the first task of story `S2.3.1.1`, in feature `F2.3.1`, in epic `E2.3`, in milestone `M2`.
- Milestones count from 0. Everything else counts from 1. Tasks use lower-case letters.
- **IDs are never reused.** An item that is dropped keeps its ID and gets the status `deferred`.
- In text, write the ID first and then the title: "S1.4.1.1 · Pluck it and it rings".

### 1.1 Milestone

| | |
|---|---|
| **Definition** | A stage of the hackathon with a goal and exit criteria that can be checked. |
| **Is** | A point where the product could be shown. A gate: the next milestone builds on it. Ordered in time. |
| **Is not** | A calendar date only. A module. A team. A list of tasks without exit criteria. |
| **Must have** | A goal in one sentence. Exit criteria. One or more epics. |

### 1.2 Epic

| | |
|---|---|
| **Definition** | A large capability of the product, usually matching one module or one area of the UI. |
| **Is** | Something a player would name: "the low pass gate", "song mode". A group of features with one main owner role. |
| **Is not** | A milestone (an epic has no date). A single screen control. A technical layer with no user value, except in M0. |
| **Must have** | A title. One or more features. It lives in exactly one milestone. |

### 1.3 Feature

| | |
|---|---|
| **Definition** | One ability of the product that can be demonstrated on its own. |
| **Is** | Demonstrable in under a minute. Described by what the product does, not by how. |
| **Is not** | A user's reason (that is a story). A code change (that is a task). A quality such as "fast" (that is a non-functional requirement). |
| **Must have** | A title. One or more stories. |

### 1.4 Story

| | |
|---|---|
| **Definition** | One need of one kind of user, in the form "As a ..., I want ..., so that ...", with acceptance criteria. |
| **Is** | Testable: its acceptance criteria are Given / When / Then steps with numbers where numbers exist. Independent enough to be verified alone. The level at which "done" is decided. |
| **Is not** | A design. A list of functions. A wish with no test. Larger than one owner role can finish in a day. |
| **Must have** | All six facets. At least one requirement ID. Acceptance criteria. One or more tasks. |

### 1.5 Task

| | |
|---|---|
| **Definition** | One piece of work for one agent (or the owner), half a day or less. |
| **Is** | Concrete: it names a file, a function, a test or a script. Owned by exactly one role. Verifiable by one method. |
| **Is not** | A requirement. Shared between two owners. Open-ended ("improve the sound"). |
| **Must have** | A description, an owner role, a verification method, a status. It inherits domain, priority and risk from its story. |

## 2. Classification facets

Each story carries all six facets. Each requirement carries type, priority and verification. Each task carries domain, owner, verification and status. Only the values listed here are allowed.

### 2.1 Domain

| Value | Covers | Requirement prefix |
|---|---|---|
| `DSP-OSC` | Harmonic oscillator, modulation oscillator, wavefolder, wood body, the voice as a whole | `REQ-OSC` |
| `DSP-LPG` | Low pass gate and its vactrol model | `REQ-LPG` |
| `DSP-FX` | Spring reverb, levelling amplifier, mixer | `REQ-FX` |
| `MOD` | Modulation sources and the matrix routing engine | `REQ-MOD` |
| `SEQ` | Sequencer engine, editing, patterns, song mode | `REQ-SEQ` |
| `KEYS` | Keyboard mode: arpeggiator, hold, portamento, preset voltages, pressure | `REQ-KEYS` |
| `UI` | Display, pages, widgets, controls, lights, touch | `REQ-UI` |
| `PLATFORM` | Callbacks, the two flows, storage, DAW, build, contract | `REQ-PLATFORM` |
| `QA` | Tests, the quality gate, compliance checks, performance measurement | `REQ-QA` |
| `DOCS` | SRS, taxonomy, playbook, ADRs, manual, video | `REQ-DOCS` |
| `ART` | Mascot, icon | `REQ-ART` |

### 2.2 Requirement type

| Value | Meaning | Example |
|---|---|---|
| `functional` | Something the product does | "The gate shall offer three modes." |
| `performance` | A measurable speed, timing or resource limit | "Events fire within +/-1 sample." |
| `usability` | How easy it is to learn and use | "It plays at once." |
| `accessibility` | Usable by people with different senses, bodies and minds, and on devices with fewer controls | "State is never shown by colour alone." |
| `compliance` | A rule from the platform, the hub, a licence or the owner's process | "`vibe-check` ends with PASSED." |
| `maintainability` | How easily the product is changed: content and configuration in data, one format authority, tests on their own data (added 17 Dec 2026, ADR 0026) | "Factory content is text, loaded like a saved project." |
| `constraint` | A limit on how we may build it | "No heap, no libc." |

### 2.3 Priority (MoSCoW)

| Value | Meaning | In this project |
|---|---|---|
| `Must` | The release fails without it | All of the brief's named items |
| `Should` | Important; left out only with a note | Retrigs, live recording, DAW Editor |
| `Could` | Nice if time allows | M6 stretch |
| `Won't` | Agreed as out, this time | A third effect |

### 2.4 Risk

Risk here means: how likely is it to go wrong, and how much would that hurt?

| Value | Meaning |
|---|---|
| `H` | Likely to cause trouble, or very costly if it does. Review early. Test first. |
| `M` | Could cause trouble. Normal care. |
| `L` | Well understood. |

### 2.5 Verification method

| Value | Short | Meaning | Run by |
|---|---|---|---|
| `unit test` | UT | A native test in `tests/native/` that prints PASS / FAIL | The module's agent; the gate |
| `scripted wasmtest` | WT | A scripted performance in `tests/scripts/`, giving WAV and PNG | The integrator; the gate |
| `vibe-check` | VC | The SDK's compliance tool ends with `PASSED` | The integrator; the gate |
| `inspection` | INSP | A person or agent reads the code, document or screenshot against a checklist | Reviewer |
| `listening test` | LT | The owner listens and decides | The owner |
| `demo` | DEMO | Shown working in the emulator, plugin or video | The integrator or the owner |

Prefer the method highest in this table that can prove the point. A listening test is used only where taste or an unreachable reference decides.

### 2.6 Status

| Value | Meaning | Who sets it |
|---|---|---|
| `proposed` | Written down, not yet agreed or not yet possible | Author |
| `ready` | Meets the [definition of ready](playbook/definition-of-ready.md); nobody has started | Integrator |
| `in progress` | An agent is working on it | The agent |
| `done` | Meets the [definition of done](playbook/definition-of-done.md), **with evidence** (a notes file, a test run, a commit) | Integrator |
| `deferred` | Consciously not done in this release | Integrator or owner |

A story is `done` only when all its tasks are `done` or `deferred` (with a reason), none is open, and its acceptance criteria pass. A story whose only open criterion is an owner listening test or approval stays `in progress` and its evidence says "awaiting owner". A feature, epic or milestone has no status cell: it is `done` when all its stories are `done` or `deferred`, `in progress` when some are `done` or `in progress`, and `ready` when none has started. A task marked `deferred` says to when, or why. When an acceptance criterion is changed because the build showed a better number, the story says **Changed** and the date (amended 16 Dec 2026).

### 2.7 Owner role

The roles are the agent roles in [`ARCHITECTURE.md`](../ARCHITECTURE.md): `INTEGRATOR`, `OSC`, `LPG`, `FX`, `VOICE`, `SEQ`, `PLATFORM`, `UI-CORE`, `UI-SEQ`, `ART`, `DOCS`, `MANUAL`, plus `OWNER` for the human. The files each role owns are listed in SRS section 6.3.

## 3. Other ID schemes

| Kind | Grammar | Example | Where defined |
|---|---|---|---|
| Functional requirement | `REQ-<DOMAIN>-<nnn>` | `REQ-OSC-001` | SRS section 7 and Appendix A |
| Non-functional requirement | `NFR-<GROUP>-<nnn>`, group = `PERF`, `RT`, `A11Y`, `DOC`, `USE`, `COMP`, `MAINT` | `NFR-A11Y-004` | SRS section 8 |
| Constraint | `CON-<nnn>` | `CON-001` | SRS section 9 |
| Brief line | `B<nn>` | `B03` | SRS section 10 |
| Stakeholder | `STK-<n>` | `STK-3` | SRS section 3 |
| Assumption | `A-<n>` | `A-4` | SRS section 5 |
| Open issue | `OI-<nn>` | `OI-01` | SRS section 11 |
| Risk | `R-<nn>` | `R-02` | SRS section 12 |
| Decision record | `ADR <nnnn>` | `ADR 0005` | [`adr/`](adr/README.md) |
| Engineering feedback | `EF-<nn>` | `EF-03` | [`playbook/engineering-feedback.md`](playbook/engineering-feedback.md) |
| Future module | `FM-<nn>` | `FM-01` | [`FUTURE-MODULES.md`](FUTURE-MODULES.md) |

Rules:

- `<DOMAIN>` in a requirement ID is the domain without the `DSP-` prefix: `OSC`, `LPG`, `FX`, `MOD`, `SEQ`, `KEYS`, `UI`, `PLATFORM`, `QA`, `DOCS`, `ART`.
- Numbers have three digits, start at 001 and are never reused.
- Requirements use "shall". One requirement says one thing.
- `A11Y` is the usual short form of "accessibility" (a, 11 letters, y).

## 4. Glossary

### 4.1 West Coast synthesis

| Term | Meaning |
|---|---|
| **West Coast** | A style of synthesiser design that began in California in the 1960s. It builds rich tones by adding and folding harmonics and shapes them with low pass gates, instead of filtering a bright wave ("East Coast"). |
| **Harmonic** | A part of a tone at a whole multiple of its pitch. The 1st harmonic is the fundamental; the 3rd is at three times its frequency. |
| **Harmonic oscillator** | An oscillator that gives separate control of the level of each harmonic. Here: 8 harmonics with 8 sliders. |
| **Harmonic scan** | A window that moves across the harmonics. **Centre** says where it sits, **width** how many harmonics it covers, **tilt** whether it leans to low or high harmonics. |
| **Principal oscillator** | The main, audible oscillator of a voice. |
| **Modulation oscillator** | A second oscillator that changes the principal one. It can run slow (as an LFO) or at audio rate. |
| **FM** | Frequency modulation. The modulation oscillator moves the pitch of the principal oscillator very fast. This adds new partials (sidebands). |
| **AM / ring (balanced) modulation** | Amplitude modulation. The two oscillators are multiplied. This gives sum and difference tones. |
| **Wavefolder** | A circuit that folds the peaks of a wave back on themselves. More depth gives more and higher harmonics. Often labelled **timbre**. |
| **Symmetry** | A wavefolder control that makes the fold uneven. It adds even harmonics. |
| **Wood (body)** | This project's own stage: a small set of resonances, like a wooden body, plus soft saturation. It makes tones "woody". |
| **Low pass gate (LPG)** | A circuit that is a filter and an amplifier at once. As it closes, the sound gets quieter **and** darker, like a real struck object. |
| **Vactrol** | A lamp and a light-sensitive resistor in one sealed part. It controls a low pass gate. It reacts fast when lit and fades slowly, which gives the typical soft, ringing decay. |
| **Strike** | A short impulse into the vactrol at the start of a note. It makes the "pluck". |
| **Combo / lowpass / gate** | The three modes of the low pass gate: both together, filter only, amplifier only. |
| **Glow** | In this project: the vactrol's lamp level (0 to 1), shown on the screen and the pad lights. |
| **Envelope (attack / sustain / decay)** | A control signal that rises (attack), stays for a set time (sustain) and falls (decay). In **transient** mode it runs once; **sustained** holds while a key is down; **self-cycling** repeats by itself. |
| **Pulser** | A source of repeating pulses, free-running or in time with the tempo. |
| **Random voltage / source of uncertainty** | A source of random values, either stepped (it jumps) or smooth (it wanders). |
| **Sequential voltage source (SVS)** | A tiny sequencer of 3 to 5 stored values. Each clock moves it to the next value. |
| **Preset voltage** | One of four stored values that the player can select while playing. |
| **Pressure** | How hard a key is pressed (aftertouch), or a mod wheel or expression pedal standing in for it. |
| **Matrix router** | A grid that connects modulation sources (rows) to destinations (columns). Each crossing is a **route** that is on or off and has an **amount**. It replaces patch cables. |
| **Banana jack** | The single-pin socket used on Buchla-style instruments. Its colour shows the kind of signal. Drawn on the MATRIX page. |
| **Spring reverb** | An echo effect made by sending sound through metal springs. It has a typical splashy "drip". |
| **Dispersion / drip** | In a spring, high and low frequencies travel at different speeds. A click becomes a short chirp: the "drip". |
| **Levelling amplifier** | A gentle compressor. It uses a light cell to turn loud passages down. Two main controls: **peak reduction** and **gain**. |
| **Krell patch** | A classic self-playing patch: random events with random pitch and length, named after a film soundtrack. |

### 4.2 Sequencer

| Term | Meaning |
|---|---|
| **Track** | One of the 8 parts. Each track has one voice and one row of steps. |
| **Step** | One slot in time in a pattern. A pattern has up to 64 steps, shown 16 at a time. |
| **Trig** | An event on a step. A **note trig** plays a note. A **lock trig** (trigless trig) changes parameters without playing a new note. |
| **Parameter lock** | A parameter value stored on one step. That step plays with that value; the others do not. |
| **Lock lane** | Storage for one locked parameter across a track's steps. There are 8 lanes per track per pattern. |
| **Trig condition** | A rule that decides whether a trig plays this time: a probability, "only on the first loop", "1 time in 4" (`1:4`), "only while FILL is held", and so on. |
| **FILL** | A button that, while held, lets FILL-conditioned trigs play. |
| **PRE / NEI** | Conditions that follow the result of the previous condition on the same track (PRE) or on the neighbouring track (NEI). |
| **Micro timing** | A small shift of a trig earlier or later than its step, in 1/24 of a step. |
| **Retrig** | Fast repeats of a trig within its step. A roll. |
| **Slide** | A trig that glides into its note without a new strike. |
| **Pattern** | Up to 64 steps for all 8 tracks, plus the kit. There are 64 patterns in 4 banks (A to D). |
| **Kit** | The 8 sounds of a pattern, one per track. Here the kit is stored inside the pattern. |
| **Cue** | To choose the next pattern while one is playing. It takes over when the current one ends. |
| **Scale (speed)** | How fast a track or pattern runs against the tempo: from 1/8x to 2x. |
| **Swing** | A delay of every second step, for a shuffled feel. |
| **Song mode / row** | A list of rows. Each row plays one pattern a number of times, with chosen tracks muted. |
| **Tick** | The sequencer's smallest time unit: 1/24 of a step. |

### 4.3 Platform and engineering

| Term | Meaning |
|---|---|
| **Vibe / firmware** | An instrument for the VIBE FM platform: C code compiled to one WebAssembly file. |
| **VIBE Box** | The hardware unit of the challenge. It has encoders, buttons and a touch screen, but no keys, no pads and no ENTER button. |
| **Two flows** | The platform runs the sound (audio flow) and everything else (control flow) at the same time. They must share data by strict rules. |
| **`RP` / `ST`** | The project (all the player's data; written by the control flow) and the status (what is happening now; written by the audio flow). |
| **Command ring** | A small queue that carries requests from the control flow to the audio flow. |
| **Chunk** | A slice of audio of at most 32 frames. Parameters are updated once per chunk. |
| **Frame / sample** | One instant of audio: one value per output channel. |
| **Control rate** | How often control signals are updated. Here: once per chunk. |
| **Normalised parameter** | A parameter stored as a number from 0 to 1, whatever its real unit is. |
| **Descriptor table** | The one table (`RP_PARAM[]`) that names and describes every parameter. |
| **House layout** | The platform's standard screen layout: header, tabs, four values, six soft keys. |
| **Soft key** | One of the six buttons F1 to F6 under the display. Its caption is drawn on the screen. |
| **FOCUS** | The platform's way to reach every on-screen control with one knob (DATA) and one button. |
| **Toast** | A short message shown for 2.2 seconds in the legend strip. Never the only place a fact appears. |
| **Chip** | A small label on the screen that shows a lasting state, for example `OCT +1`, `FILL ON` or `MIDI OMNI`. |
| **Badge** | A small mark on a control or a step, for example the lock flag. |
| **Latch** | A button that stays on after you let go, so that you do not have to hold two controls at once (the SHIFT latch, the F1 LOCK latch). |
| **MOTION** | The PLAY page switch (F3) between FULL animation and CALM, a still pose. |
| **SURE? / UNDO** | The two-press confirmation before a destructive action, and the one-level take-back after it. |
| **Evidence** | The test, script, screenshot or note that shows a story's acceptance criteria. Every story in the SRS has an Evidence line. |
| **`vibe-check`** | The platform's compliance tool. A firmware must pass it. |
| **`wasmtest`** | The platform's tool that plays a scripted performance and saves the sound and screenshots. |
| **`wasmcheck`** | This project's compile-only check of single files for the real target. |
| **Contract** | The header files `rp.h` and `rp_ui.h`. Every agent codes against them; only the integrator changes them. |
| **Integrator** | The agent that owns the contract, links the modules, runs the quality gate and commits. |
| **Notes file** | `notes/<module>.md`. An agent's hand-over: what was built, decisions, gaps, CPU cost. |
| **Quality gate** | The ordered list of checks that must pass before a commit. |
| **ADR** | Architecture decision record. A short note: context, decision, consequences, alternatives. |
| **MoSCoW** | A priority scale: Must, Should, Could, Won't. |
| **Gherkin** | A plain-text format for acceptance criteria: Given, When, Then. |
| **T60 / RT60** | The time a sound takes to fall by 60 dB. Used for decay and reverb times. |
| **dB / dBFS** | Decibel: a measure of level. dBFS is relative to the loudest possible digital level. |
| **NaN** | "Not a number": an invalid result of a calculation. One NaN in audio can silence or destroy the output. |
| **Denormal** | A number so close to zero that processors handle it very slowly. Must be avoided in feedback loops. |
| **Aliasing** | False tones that appear when a digital signal contains frequencies above half the sample rate (the **Nyquist** frequency). |
| **ASan / UBSan** | Compiler tools that catch memory errors and undefined behaviour in tests. |
| **ISE playbook** | Microsoft's Industry Solutions Engineering "Engineering Fundamentals Playbook": a public set of engineering practices and checklists. |
| **Swarm** | Several AI agents working at the same time on one project, each with its own files. |
