# Sprint plan

> **Summary**
>
> - **What this is.** The two days of the hackathon (16 to 18 December 2026), boxed in hours against the SRS milestones M0 to M6.
> - **One sprint.** The sprint goal: *a West Coast firmware that passes `vibe-check`, sounds like a low pass gate should, and is in the owner's hands with time to submit.*
> - **The shape.** A short serial start (the contract), a wide parallel middle (ten agents), a serial end (link, gate, manual, owner).
> - **Actuals.** Section 4 records what really happened so far. The integrator completes it.

## 1. Fixed points

| Fixed point | When | Source |
|---|---|---|
| Start | 16 Dec 2026 | Owner |
| Challenge deadline | 18 Dec 2026 23:59 CET (to be confirmed: the SDK README says 15 December – OI-06) | Owner's brief |
| Internal "ready to submit" | 18 Dec 2026 12:00 CET | This plan: half a day of margin for the owner |
| Owner's time | A few short approval moments, not continuous | Owner's brief |

## 2. The plan, in boxes

Hours are counted from the start of the build (H+0). Boxes are upper limits. Agent work is far faster than human work, so the plan is limited by the **serial** steps and by the owner's availability, not by coding time.

| Box | Milestone | Work | Who | Parallel? | Exit |
|---|---|---|---|---|---|
| H+0 to H+1 | **M0 Foundations** | Read the SDK. Write the contract (`rp.h`, `rp_ui.h`), `rp_core.c`, `ARCHITECTURE.md`, build and test tools. Commit the scaffold | Integrator | Serial | Headers compile; tools run |
| H+1 | | Write and send one brief per role | Integrator | Serial | 10 briefs out |
| H+1 to H+4 | **M1 The Voice** | Oscillator + folder + wood; low pass gate; modulation sources; voice glue; parameter table; factory kit | OSC, LPG, VOICE | Parallel | Unit tests pass per module |
| H+1 to H+4 | **M2 The Player** | UI core, widgets, PLAY / SOUND / GATE / KEYS / FX pages; MATRIX page; keyboard mode; mascot and icon | UI-CORE, UI-SEQ, VOICE, ART | Parallel | Private builds draw every page |
| H+1 to H+4 | **M3 The Sequencer** | Engine, editing, song mode; SEQ page with GRID / STEP / PATTERN / SONG | SEQ, UI-SEQ | Parallel | Timing tests pass |
| H+1 to H+4 | **M4 Effects and Mix** | Spring; levelling amplifier; fx parameter table | FX | Parallel | Unit tests pass |
| H+1 to H+4 | **M5 (early parts)** | Four callbacks, storage, DAW parameters, test runner, CI file; SRS, taxonomy, playbook, ADRs | PLATFORM, DOCS | Parallel | Skeleton passes `vibe-check` |
| H+4 to H+6 | **Integration 1** | Read all notes. Settle contract issues once. First full link. Run the gate. Return failures to owners | Integrator | Serial | Linked `.wasm`; `vibe-check` result known |
| H+6 to H+10 | **Fix round** | Each owner fixes what the link and the gate found | All module agents | Parallel | Gate green |
| H+10 to H+12 | **Integration 2** | CPU measurement; accessibility audit (greyscale, contrast, FOCUS walk, no-pads script); A/B WAV for the gate; screenshots for the owner | Integrator | Serial | Evidence pack for the owner |
| H+12 | **Approval gate 1** | Send the owner one bundled list: OI-01 (gate), OI-02 (wood), OI-03 (look, mascot), OI-06 (deadline) | Integrator → Owner | – | Answers, or defaults apply |
| H+12 to H+18 | **M5 Ship** | Operator manual (needs the final captions); tuning from the owner's answers; SRS statuses; README, licence | MANUAL, LPG, OSC, Integrator | Parallel | Manual complete; gate green |
| H+18 to H+20 | **Release gate** | Definition of done, release level (DoD-R1 to R12). Tag. Submission checklist | Integrator | Serial | Release zip; checklist to the owner |
| H+20 to H+24 | **Owner** | Listen, approve, record the video, submit | Owner | – | Submitted |
| Only if time is left | **M6 Stretch** | The top-ranked future module, with the owner's go (FM-01 first) | One agent + Integrator | – | Gate green again |
| End | | Retrospective | Integrator + Owner | – | Template filled |

Day view: **Day 1** covers H+0 to H+12 (everything built, linked and audited). **Day 2** covers the manual, the tuning, the release and the owner's part. The half-day before the deadline is margin.

## 3. What is parallel, and why it can be

| Parallel group | Agents | What makes it safe |
|---|---|---|
| DSP | OSC, LPG, FX | Each is a pure module behind `rp.h`; native tests need no other module |
| Engine | VOICE, SEQ | Each stubs the other (`stub_voice_for_seq.c`, `stub_seq_for_voice.c`) |
| Platform | PLATFORM | Builds a **skeleton** firmware with stubs for every module; passes `vibe-check` before real modules exist |
| Display | UI-CORE, UI-SEQ | Split by page; share only `rp_ui.h`; private builds with a toy engine |
| Art and documents | ART, DOCS | Depend on the contract only |

Serial by nature: the contract; the first link; contract changes; the manual (after the UI); approvals. See [`agent-swarm-protocol.md`](agent-swarm-protocol.md), section 7.

## 4. Actuals (so far)

Times are from file and commit timestamps in the build environment (UTC, 16 Dec 2026). The integrator completes this table.

| Time | Event | Evidence |
|---|---|---|
| 17:42 | Project folder created | Directory timestamps |
| 17:46 – 17:48 | Scaffold committed: contract, core, tools | Commit `2a22961` |
| about 17:50 | Swarm started: OSC, LPG, FX, VOICE, SEQ, PLATFORM, UI-CORE, UI-SEQ, ART, DOCS | Briefs |
| 18:00 | ART hands over: mascot, icon, previews, tests | `notes/art.md` |
| 18:04 | LPG hands over: module, 44 checks, measured table | `notes/lpg.md` |
| 18:05 | PLATFORM: a private link of **all** modules as they stood passes `vibe-check` and four scripts | `notes/platform.md` |
| 18:06 | PLATFORM and UI-CORE hand over | `notes/platform.md`, `notes/ui-core.md` |
| about 18:08 – 18:15 | SEQ, VOICE, FX and UI-SEQ hand over | `notes/seq.md`, `notes/voice.md`, `notes/fx.md`, `notes/ui-seq.md` |
| – | OSC hand-over: no notes file yet when this page was written | – |
| … | Integration 1; fix round; audit; approvals; manual; release | To be filled by the integrator |

What was actually parallelised: **all ten roles ran at the same time from the scaffold commit**. The parallel middle that the plan boxes at three hours took well under one hour of wall-clock time for the first hand-overs. The plan's later boxes (integration, audit, approvals) are therefore the real schedule.

## 5. If we run late: what goes first

Cut from the bottom of this list upwards. `Must` items are never cut without the owner.

| Order | Cut | Priority in SRS |
|---|---|---|
| 1 | M6 Stretch | Could |
| 2 | Editor cards, extra factory sounds | Should |
| 3 | Live recording, retrigs, swing | Should |
| 4 | Touch extras beyond tabs | Should |
| 5 | The video (hand the owner a script and WAV instead) | Should |
| – | Not cut: voice, gate, matrix, sequencer core, song mode, two effects, storage, FOCUS and no-pads operation, `vibe-check`, manual | Must |
