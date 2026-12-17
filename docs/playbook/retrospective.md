# Retrospective – THE RED PANEL

> **Summary**
>
> - **What this is.** The one retrospective of the hackathon, written on 16 Dec 2026 from the notes files, the commits and the gate output. It fills in [`retrospective-template.md`](retrospective-template.md).
> - **Went well.** The contract came first and held. File ownership held. Notes files made hand-overs, reviews and a rate-limit restart possible. Independent reviews found what the authors missed.
> - **Did not go well.** Shared test files were edited by two agents at once. Tests were written against modules that were still moving. Sound was designed by measurement only; nobody has listened. The release tail (licence, tag, CI) is not done.
> - **To change.** Actions A-1 to A-8 in section 6, each with an owner and a place where it lives.
> - **Not yet filled.** Section 7 (the owner's view) is for the owner.

## 1. Facts

| Question | Answer |
|---|---|
| Dates and wall-clock time of the build | 16 Dec 2026. Scaffold 17:46, first full build 18:39, last commit seen 20:07 UTC (about two and a half hours) |
| Number of agents; roles | About ten roles in wave 1 (OSC, LPG, FX, VOICE, SEQ, PLATFORM, UI-CORE, UI-SEQ, ART, DOCS), then two reviewers, fix agents, a sound-QA agent, a manual agent and this documentation agent. One integrator. Two agents were cut off by a rate limit and replaced |
| Commits; lines of firmware code; lines of test code | 5 commits; 9265 lines in 21 `.c` files and the headers; about 6800 lines of native tests, stubs and accessibility scripts |
| Native tests: count, pass / fail | 14 programs, all pass (ASan / UBSan). `test_factory` 3571 checks; `test_uiseq` 537 checks |
| Scripts: count, pass / fail | 10, all pass. The flash check passes (not in the gate) |
| `vibe-check`: result; CPU line | PASSED. Mean 3.0 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % of a 128-frame block (Node / V8). Longest block 9 % |
| `draw_max_ms` | 2.7 - 4.8 ms over three runs (highest: `torture.json`); limit 5 ms |
| SRS: stories done / total | See `notes/docs.md` for the final counts (the SRS roll-up is counted by script) |
| Contract issues raised; accepted; rejected; deferred | Four contract notes (`*-contract.md`) plus `platform.md`: about 45 items; most were folded into `rp.h` in the integration pass; EF-33 and EF-41 are still open |
| Approval requests sent to the owner | None during the build: the swarm pushed on and kept one list (SRS section 11) |
| Fix rounds after the first link | Two waves after two independent reviews (13 audio and 24 UI findings) |

## 2. Milestones: plan against actual

| Milestone | Planned box | Actual | What moved it |
|---|---|---|---|
| M0 Foundations | H+0 to H+1 | 17:42 - 17:48 | The integrator wrote the contract alone, as planned |
| M1 The Voice | H+1 to H+4 | Hand-overs by 18:15 | Parallel modules behind a frozen header; native tests need nothing else |
| M2 The Player | H+1 to H+4 | By 18:15; re-worked in the UI fix waves | The UI review found a layout, motion and no-pads gap (R01 - R24) |
| M3 The Sequencer | H+1 to H+4 | By 18:15; fixes: early step 1, host loop, metronome | Time-keeping was the hardest part; ADR 0013 and 0021 |
| M4 Effects and Mix | H+1 to H+4 | By 18:15 | Pure modules; no surprises except the NaN-recovery rule (OI-21) |
| M5 Ship | H+12 to H+24 | Platform done; manual in progress; release tail open | No `LICENSE`, no tag, CI never run, no submission (owner) |
| M6 Stretch | only if time | Deferred | CON-015 |

## 3. What went well (keep)

| # | What | Evidence | Why it worked |
|---|---|---|---|
| K-1 | **Contract first** | `rp.h` and `rp_ui.h` frozen at 17:48; ten modules linked in 50 minutes; the first full build passed `vibe-check` | The compiler checks a contract. Function tags [A] / [C] / [I] carried the two-flow rule into every module |
| K-2 | **One owner per file** | No merge conflict at any time; stubs instead of edits (`stub_voice_for_seq.c` and others) | Nobody had to negotiate |
| K-3 | **Notes files as hand-overs** | `notes/*.md` fed the integration pass, the SRS, the manual and the restart after the rate limit | A fixed shape: built, decided, measured, gaps, advice |
| K-4 | **Native tests with the SDK's own maths** | 14 tests under ASan / UBSan; `mkshim.sh` extracts `vd_*` | Same numbers as on the device; fast |
| K-5 | **Independent read-only reviews, then fix waves** | 13 + 24 findings; all given a resolution; a Box player could not write locks until review R06 and the F1 LOCK latch | A reader who did not write the code sees different faults |
| K-6 | **Accessibility as a requirement with a measuring tool** | `tests/a11y/flash-check.sh`; `nopads.json`; contrast tables | A number in a script ends the argument |
| K-7 | **Scripted wasmtest with `expect` blocks** | 10 scripts; screenshots for review | UI work without a browser |
| K-8 | **The "Evidence" habit** | Each story now names a test or a note | "Done" means shown, not claimed |
| K-9 | **Measure a supplied reference, then score renders against it** | The owner's recording was analysed into 19 scored targets (`notes/reference-analysis.md`); each tuning change was kept or dropped by its effect on the score (`notes/acid-tuning.md`) | A number beats an opinion, and it shows when a fix moves something else (the regression run) |

## 4. What did not go well (change)

| # | What | Evidence | Root cause |
|---|---|---|---|
| C-1 | **Concurrent edits to shared files** | `rp_factory.c`, `test_voice.c`, `test_factory.c`, `rp_fx_params.c` were edited by two agents at once; the gate was red for minutes at a time (R-12) | Ownership was per file, but a test file belongs to two modules, and a default value belongs to two agents (FX owns `rp_fx_params.c`; VOICE's `test_voice.c` checks it, OI-18) |
| C-2 | **Tests written against moving modules** | `test_osc` (folder replaced), `test_factory` (kit re-voiced) went red when the module changed (R-13) | A test written before the design settled; no rule to change module and test in one wave |
| C-3 | **Measurement-only sound design** | Folder, gate, kit and effects are correct on paper; nobody has listened; the LPG reference video was unreachable (R-14, OI-01, OI-02, OI-22) | Agents cannot hear; the owner is not in the loop until the end |
| C-4 | **The release tail was left to the end** | No `LICENSE`, no tag, 9 helper files without SPDX, CI never run, flash check outside the gate (R-16, OI-26) | Release tasks had no agent and no date |
| C-5 | **Two agents cut off by a rate limit** | Half-finished files; resumed on other models (R-15) | No "state of play" note at each pause |
| C-6 | **Specified work that was never specified** | The reviews, the flash gate, the sound QA, MOTION, the legend strip, SHIFT latch, SURE? / UNDO had no SRS story until 16 Dec | The SRS was written before the build and not kept level with it |
| C-7 | **A design debt hidden in a fix** | UNDO writes `RP.pat` from the UI flow (OI-23) | A fix wave under time pressure; the clean API was a later task |
| C-8 | **Stale dates** | `notes/review-audio.md` dates its resolution "17 Dec"; the commit is 16 Dec | Written from memory, not from the clock |

Answers to the template's prompts:

- *Where did modules disagree at the first link?* Mostly in meaning, not in types: how the sequencer and the keyboard keep time (EF-32), who resets the effects (EF-33), the number of conditions (35, not 36).
- *Which † numbers were wrong?* Pitch (1 cent became 3 with drift; measured 0.61), folder monotony (strict became tolerance), GATE flatness (not flat), the ring (224, not 256), value-cell y positions.
- *Which test would have caught the worst defect earlier?* A no-pads script: the Box lock gap (OI-19) was only found by review.
- *Did anyone stop and wait?* The rate-limited agents; the owner was never asked during the build.

## 5. The swarm method itself

| Question | Answer |
|---|---|
| Was the contract enough? | Mostly. Missing: the time-keeping rule (now ADR 0013), the reset of the effects, the mascot's box |
| Were the briefs enough? | Yes for modules. The UI briefs did not say "no ENTER on the Box", which cost one blocker |
| Were the notes files enough for integration and the manual? | Yes. The manual agent worked from `notes/ui-fixes.md` (it lists the control scheme "for the manual") |
| How much was truly parallel? | All ten roles at once in wave 1; reviews at once; fix waves at once. Serial: the contract, the first link, every contract change |
| Was one integrator enough? | For linking, yes. For releasing, documenting and gating at the same time as fixing, no |
| What to parallelise next time | The release tail (licence, tag, CI) and a "listening prep" agent that renders the A/B WAVs from the start |
| What to do serially next time | Edits to files that two modules share, and any default value that a test pins |

## 6. Actions

| # | Action | Owner | Lives in | Due |
|---|---|---|---|---|
| A-1 | Add `tests/a11y/flash-check.sh` to `tools/test.sh` and `ci.yml` | PLATFORM | SRS T0.3.3.1.f | Before submission |
| A-2 | Add `LICENSE`, the SPDX lines, `fmhub.json`; set the tag | Integrator | SRS T5.4.2.1.b, .d, .e; T5.4.3.1.a | Before submission |
| A-3 | Put the gate result in every integration commit message | Integrator | SRS T0.3.3.1.e | Next commit |
| A-4 | Rule: a module and the test that pins it change in the same wave, by one agent; a default value has one owner | Integrator | `agent-swarm-protocol.md` | Next sprint |
| A-5 | Ask every agent for a "state of play" note at each pause; keep the gate command in the brief | Integrator | `agent-swarm-protocol.md` | Next sprint |
| A-6 | Render the A/B WAV for the gate and prepare the listening list | Integrator | SRS T1.4.3.1.b, OI-01 | Before the owner's review |
| A-7 | Fix the two deferred audio findings and the UNDO debt | SEQ, FX | SRS OI-20, OI-21, OI-23 | Next sprint |
| A-8 | Push the repository and run CI once | Owner | SRS OI-16 | Before submission |

## 7. The owner's view

| Question | Answer |
|---|---|
| Does it sound like what you asked for? | For the owner to fill in (OI-01, OI-02) |
| Does it look like what you asked for? | For the owner to fill in (OI-03) |
| Were you interrupted too much, too little, about right? | For the owner to fill in |
| Were the approval requests clear and short enough? | For the owner to fill in (SRS section 11) |
| Are the documents readable for you and for your users? | For the owner to fill in |
| One thing to do differently next time | For the owner to fill in |

## 8. Addendum, 17 Dec 2026: two agents, one file, one after the other

Two agents had to change `firmware/red-panel/rp_factory.c`: first the agent that wrote LANTERN, then the agent that added MOTM FULL and the 606-style kit. This time they did not edit it at the same time (compare C-1 and R-12). The second agent waited for the first agent's hand-off note (`notes/demo-song.md`) and then started.

**What worked.**
- **The note came first.** `notes/demo-song.md` said which sounds, patterns and song rows were the first agent's (sounds 24 - 30, B01 - B07, rows 1 - 7) and how they were checked.
- **Hashes, not trust.** `test_factory` keeps hashes of the old data. The second agent could prove that LANTERN was bit-identical after its own work (`notes/motm-full.md` 5).
- **Marked blocks.** The second agent's data sits between `MF-DATA` markers that a script rewrites. Nobody edits it by hand.
- **Each agent kept to its own files.** The first agent wrote in its note that the documents were stale and that it may not edit `docs/`. That gave the documentation agent a clear list.

**What to do differently.**
1. **Waiting costs clock time.** The second agent stood still until the note arrived. If the work is split in two files from the start (for example one file per piece of factory content), two agents can run at once. Sequencing is the fallback when the split is not there.
2. **Check hand-off advice against the code.** The second note says that pressing F5 END again on row 7 and on row 26 restores the two ENDs. The code (`rp_ui_seq.c`) keeps one END at most, so it cannot. Now an open issue (SRS OI-34). A hand-off note should say "read from the code" or "read from the notes" for each claim.
3. **Name the owner of the stale documents.** The first note said the manual was stale, but nobody was asked to fix it, so it stayed wrong until this pass. A hand-off note should end with a line for each file it leaves behind: who updates it, and by when.
4. **Count what was added.** Totals in the SRS and the counts in the manual and the README drifted again. One script that greps the counts (36 sounds, 26 rows, 49 parameters) would have caught it. This pass used one.

**Later, 17 Dec 2026.** LANTERN was removed at the owner's request (ADR 0024). It was quick because no saved file stores a sound's place in the pool, and because the old renders could be compared with the new ones bit for bit.

**Later still, 17 Dec 2026.** A demo nobody had listened to was shipped as the default: PLAY on a fresh project played A01 "POSSUM STRUT". The owner's first listen removed it (ADR 0025). Listen first for defaults: nothing a user meets by default is done until the owner has heard it and accepted it (`CLAUDE.md` rule 3).
