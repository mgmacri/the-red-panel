# Sprint plan

> **Summary**
>
> - **What this is.** The two days of the hackathon (16 to 18 December 2026), boxed in hours against the SRS milestones M0 to M6.
> - **One sprint.** The sprint goal: *a West Coast firmware that passes `vibe-check`, sounds like a low pass gate should, and is in the owner's hands with time to submit.*
> - **The shape.** A short serial start (the contract), a wide parallel middle (ten agents), a serial end (link, gate, manual, owner).
> - **Actuals.** Section 4 records what really happened: the waves, the rate-limit interruption, and the review and fix waves.

## 1. Fixed points

| Fixed point | When | Source |
|---|---|---|
| Start | 16 Dec 2026 | Owner |
| Challenge deadline | 27 Dec 2026 (owner, from the contest page; the brief said 18 Dec, the SDK README 15 Dec – OI-06 closed) | Owner |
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

## 4. What actually happened

Times are from commit and file timestamps in the build environment (UTC, 16 Dec 2026). Everything below happened on day 1; the plan's H+0 to H+12 took about two and a half hours of wall-clock time.

### 4.1 The waves

| Wave | Time | What ran | In parallel? | Result |
|---|---|---|---|---|
| 0 Scaffold | 17:42 - 17:48 | Contract (`rp.h`, `rp_ui.h`), core, tools | No (integrator) | Commit `2a22961` |
| 1 First wave | about 17:50 - 18:15 | Ten roles: OSC, LPG, FX, VOICE, SEQ, PLATFORM, UI-CORE, UI-SEQ, ART, DOCS | Yes, all ten at once | Hand-overs in `notes/*.md`: ART 18:00, LPG 18:04, PLATFORM 18:05 - 18:06 (a private link of all modules already passed `vibe-check`), then SEQ, VOICE, FX, UI-SEQ by 18:15 |
| 2 First link | 18:15 - 18:39 | Integrator: contract issues, first full build, gate | No | Commit `be07c94`: full build passes `vibe-check` |
| 3 Integration pass | 18:39 - 19:07 | Contract comments, metronome, MIDI mode, saved view, `tools/test.sh` picks up `tests/stubs_*` | Partly (two read-only reviews started) | Commit `a6ff18a` |
| 4 Reviews | about 18:40 - 19:10 | Audio review (13 findings) and UI review (24 findings), each by an agent that had not written the code | Yes, both at once, read-only | `notes/review-audio.md`, `notes/review-ui.md` |
| 5 Fix wave 1 | 19:10 - 19:23 | Audio: A1 - A9, A13 (A12 already fixed); UI blockers (F1 LOCK latch, flash limit), early step 1, DAW loop, oscillator fold and click | Yes (audio and UI agents on separate files) | Commit `0d79d10` |
| 6 Fix wave 2 and sound QA | 19:23 - 20:07 | UI fixes R01 - R24 (all fixed), the flash-rate gate, the sound-QA pass and re-voicing of the kit, the demo song, the operator manual, and this documentation pass | Yes, five agents at once | Commit `946ebd1` (UI fixes, manual, final factory content and song) |

### 4.2 The rate-limit interruption

Two agents were cut off in the middle of their work by a model rate limit. Their files stayed on disk, half finished. The roles are not named in the notes; the owner reported the interruption.

- **What saved the work.** Each role writes its hand-over into `notes/<module>.md` as it goes, and its files are its own (ADR 0008). A new agent could read the notes and the files and carry on.
- **What was done.** The remaining work was handed to agents on other models, with the notes file, the list of owned files and the failing check as the brief. The old and the new agent never worked on the same file at the same time.
- **What it cost.** The stopped work was rebuilt from the repository, not from memory: the new agents re-ran the gate first, then fixed what was red.
- **What to change.** Ask every agent for a short "state of play" note at each natural pause, and keep the gate command in the brief. See [`retrospective.md`](retrospective.md).

### 4.3 Review, then fix

The review-then-fix pattern worked: a reader who did not write the code found 13 audio faults and 24 interface faults that the authors' own tests had missed, including a Box player being unable to write parameter locks (OI-19) and a mascot flashing faster than the house limit. Every finding got a resolution. Two audio findings were deferred on purpose (OI-20, OI-21).

### 4.4 Plan against actual

| Plan | Actual |
|---|---|
| Integration 1 at H+4 to H+6 | Done at H+0:50 after the scaffold, because modules were already linked privately |
| A fix round of four hours | Two waves of about 15 and 45 minutes |
| Approval gate 1 at H+12 with one bundled list | Section 11 of the SRS is the list; it was not yet sent to the owner |
| Manual after the final captions | Written in wave 6, while the captions were still moving; it needs a check |
| Release gate at H+18 | Not run: no `LICENSE`, no tag, CI never ran (OI-16, OI-26) |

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
