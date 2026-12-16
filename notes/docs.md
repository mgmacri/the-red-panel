# DOCS – notes

> **Summary**
>
> - **Built:** the SRS, the taxonomy, the future-modules list, 13 playbook pages and 15 ADRs (plus an index and a template).
> - **Counts (SRS):** 7 milestones, 26 epics, 73 features, 82 stories, 245 tasks; 127 functional requirements, 28 non-functional requirements, 15 constraints; 19 open issues; 12 risks.
> - **Most important finding:** parameter locks cannot be written on a VIBE Box (the latch is on ENTER; the Box has no ENTER) – SRS OI-19.
> - **For the owner:** eight questions, section 5.

## 1. Files

| File | What |
|---|---|
| `docs/SRS.md` | Requirements: purpose, scope, stakeholders, platform, assumptions, the hierarchy M0 – M6, non-functional requirements, constraints, traceability, open issues, risks, requirement catalogue |
| `docs/TAXONOMY.md` | The five levels with ID grammar and "is / is not"; six facets with fixed values; ID schemes; glossary |
| `docs/FUTURE-MODULES.md` | 13 ranked candidates (FM-01 – FM-13), 5 marked out of scope by the two-effects rule (FM-14 – FM-18), how to grow the matrix |
| `docs/playbook/README.md` | ISE practices: adopted / adapted / skipped, with reasons |
| `docs/playbook/*.md` | working agreement, definition of ready, definition of done, engineering fundamentals checklist, test strategy, code review checklist, design review + ADR template, branching and commits, agent swarm protocol, sprint plan, retrospective template, engineering feedback |
| `docs/adr/0001` – `0015` | Decision records; `README.md` is the index; `0000-template.md` |
| `notes/docs.md` | This file |

Nothing outside `docs/` and `notes/docs.md` was touched.

## 2. How the SRS is made (for whoever updates it)

`docs/SRS.md` was generated from a small data file by a script, so that IDs, counts, the traceability matrix, the status roll-up and the requirement catalogue cannot drift apart. The script lived in a scratch folder and is **not** in the repository (it is outside my file list). The Markdown is the source of truth from now on. When editing by hand:

- A status changes in the task row **and** in the roll-up table (section 7.2).
- A new requirement goes in its story **and** in Appendix A; a new brief link also in section 10.
- IDs are never reused (taxonomy, section 1).

If the integrator would rather keep the generator, say so and I will add it under `tools/`.

## 3. Decisions

| Decision | Why |
|---|---|
| Functional requirements live inside stories (`REQ-<DOMAIN>-nnn`), with a catalogue in Appendix A | One place to read a need, its requirement, its test and its tasks |
| Non-functional requirements have their own IDs (`NFR-<GROUP>-nnn`) and list the stories that check them | They cut across modules |
| † marks numbers set by the SRS, not by the contract or the brief | Honest about what is a target; module notes replace them |
| A **task** is `done` when its owner's notes file reports it built with its checks passing. A **story** stays `in progress` until the integrator sees it pass in the linked firmware | Matches the two levels of the definition of done; nothing about the instrument is claimed as finished |
| "Reported so far" lines quote the notes files | Measured numbers next to the targets, with their source |
| Accessibility got 13 instrument requirements and 3 document requirements, all testable | First-class, as the owner asked |
| ADRs 0012 – 0015 were added from the notes (storage format; nested chunk loop; accessibility rules in the UI core; MIDI channels) | They are decisions that are costly to change later |

## 4. Findings for the integrator

Things seen while reading the contract, the SDK and the other agents' notes.

| # | Finding | Where tracked |
|---|---|---|
| 1 | **The step latch for parameter locks is on ENTER only** (`rp_ui_seq.c`, `case VB_ENTER`). The VIBE Box has no ENTER and no pads, so a Box player cannot write parameter locks. Breaks NFR-A11Y-005 (Must) | OI-19, T3.4.3.1.c, EF-44 |
| 2 | FOCUS on the Box is fine: the SDK accepts **DATA held 0.6 s** as well as ENTER (`vibe_sdk.c`). But `rp_ui.c` and probably the HOME help say "ENTER held" | OI-08, EF-12 |
| 3 | Palette contrast (SRS 8.1): on the red panel only cream and white pass 4.5 : 1. `RPC_DIM`, `RPC_BLUE`, `RPC_VIOLET`, `RPC_GREEN`, `RPC_ORANGE` must not be lettering on red. Blue and violet marks on red (about 1.3 : 1) need a cream outline. UI-CORE says it already letters in cream / black only; the SEQ and MATRIX pages are not audited yet | NFR-A11Y-002, T2.3.4.1.b / .c |
| 4 | Track identity is by colour (`RPC_TRACK[]`): blue, violet and red sit close in luminance. Always show the number as well | NFR-A11Y-001 |
| 5 | MATRIX pad lights encode the source by colour and the amount by brightness. That is colour-only **on the pads**; the screen carries the same facts as shapes, which satisfies the rule only if the screen is in view. Acceptable; say so in the manual | NFR-A11Y-001 |
| 6 | No setting for a still screen / reduced motion: `RP` has no field for preferences | OI-07, EF-37 |
| 7 | The spring costs 521 instructions per sample – above the design target; the oscillator's cost was not reported when I finished | R-01 |
| 8 | The LPG and the leveller can exceed ±1 (1.85 and 1.75). Only the master soft clip in `main.c` keeps the output legal: do not remove or bypass it | S4.3.2.1 |
| 9 | LPG's GATE mode is not spectrally flat (by design). The SRS's † target of 1 dB in S1.4.2.1 is wrong; relax or delete it | S1.4.2.1 |
| 10 | `rp.h` says 36 A:B conditions; there are 35. VOICE's demo assumes the order 1:2, 2:2, 1:3 …; `rp_seq.c` must agree | OI-11, EF-34 |
| 11 | Self-cycling and pulser-fired envelopes stop when the gate goes low – a deliberate deviation from the Easel | OI-15 |
| 12 | MIDI channels 1 – 8 are hard-wired to tracks 1 – 8; a keyboard on channel 1 cannot follow the selected track | OI-14, ADR 0015 |
| 13 | Tests and stubs are spread over `tests/native`, `tests/stubs`, `tests/stubs_ui`, `tests/stubs_uiseq`, `tests/stubs_art`; UI-SEQ's 324 checks and ART's test are not in `tests/native`. Check that `tools/test.sh` runs them | EF-36 |
| 14 | Known defects named by agents: double strike after live recording; metronome right only at 1x; selected track not saved; pulser / arpeggiator not phase-locked to the sequencer | OI-17 |
| 15 | The SDK README says the challenge ends 15 December; the brief says 18 December | OI-06 |
| 16 | `ARCHITECTURE.md` still names `rp_mascot.h` (the file is `rp_mascot.c`), lists no ART role, and its "Where things are" lacks `rp_map.h`, `tools/test.sh`, `.github/` | EF-35 |
| 17 | No `LICENSE` file yet | T5.4.2.1.b |
| 18 | No OSC notes file existed when I finished: every OSC task is still `in progress` in the SRS, and S1.1 – S1.3 have no "Reported so far" lines | SRS 7.2 |

## 5. Open questions for the owner

Each has a default in SRS section 11, so nothing waits.

| # | Question | SRS |
|---|---|---|
| 1 | Does the low pass gate match your reference recording? (A/B WAV to come; five constants ready to tune) | OI-01 |
| 2 | Are the factory sounds "rich and woody" enough? They, the spring and the leveller were tuned by measurement, never heard | OI-02, OI-18 |
| 3 | Do you approve the look and the opossum? Is small lettering in the icon fine? | OI-03, OI-12 |
| 4 | Is the deadline 18 Dec 23:59 CET? (The SDK README says 15 December.) | OI-06 |
| 5 | MIDI: keep "channels 1 – 8 = tracks 1 – 8", or let channel 1 follow the selected track? | OI-14 |
| 6 | Is it right that self-cycling envelopes stop when no key is held (unlike an Easel)? | OI-15 |
| 7 | Should there be a "still mascot / reduced motion" setting, and should the mascot react to sound at all on pages where you work? | OI-07, OI-13 |
| 8 | Hub submission, the 60-second video and one CI run need your account. A checklist will be prepared | OI-04, OI-05, OI-16 |

## 6. Known gaps in the documents

- The ISE playbook could not be opened from the build environment. The mapping in `docs/playbook/README.md` is from knowledge of its structure; section names are paraphrases.
- The reference video could not be opened (OI-01).
- † numbers remain where no notes file gave a measurement (all of the oscillator, some UI targets).
- The contrast table covers the palette in `rp_ui.h`. Colours defined locally in modules (the mascot's six, the FOCUS frame's cyan) are not in it.
- The sprint plan's "actuals" stop at the first hand-overs.
- `docs/OPERATOR-MANUAL.md` is specified (S5.3.1.1) but not written: it belongs to a later agent. The control scheme in `notes/ui-seq.md` and the dispatch order in `notes/ui-core.md` are its best sources.

## 7. CPU

None: documents only.
