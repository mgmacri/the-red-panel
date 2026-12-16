# DOCS – notes

> **Summary**
>
> - **State (16 Dec 2026, close-out pass).** The SRS, taxonomy, ADRs, playbook and future-modules list were checked against the repository and the gate, and rewritten where the build had moved.
> - **Counts (SRS 0.2).** 7 milestones, 26 epics, 76 features, 96 stories, 285 tasks; 143 functional requirements (107 `Must`), 28 non-functional, 15 constraints; 21 ADRs; 23 open issues (6 closed); 16 risks.
> - **Status.** Stories: 85 done, 8 in progress, 2 ready, 1 deferred. Tasks: 261 done, 1 in progress, 16 ready, 7 deferred. The rest waits for the owner or is a small, named task.
> - **Gate.** `sh tools/test.sh`: ALL PASSED (26 checks). `sh tests/a11y/flash-check.sh`: PASSED.
> - **Most important open items for the owner.** Listen (OI-01, OI-02, OI-18, OI-22), approve the look and mascot (OI-03), confirm the deadline (OI-06), push to GitHub for CI (OI-16), submit and record the video (OI-04, OI-05).

## 1. Files

| File | What |
|---|---|
| `docs/SRS.md` | Version 0.2. Statuses from evidence; an Evidence line in every story; section 10 with evidence and status; section 11 open and closed issues; section 12 risks with status; Appendix A with a Status column |
| `docs/TAXONOMY.md` | Status rule amended (deferred, owner-only criteria, derived feature / epic / milestone status); glossary: chip, badge, latch, MOTION, SURE? / UNDO, Evidence |
| `docs/adr/` | 0016 to 0021 added; 0013 accepted; 0015 superseded by 0020; 0003 and 0014 amended; README index and open list |
| `docs/playbook/` | `sprint-plan.md` section 4 (what happened); `test-strategy.md` and `engineering-fundamentals-checklist.md` match the real gate; `engineering-feedback.md` sections 2.1 and 2.2; new `retrospective.md` |
| `docs/FUTURE-MODULES.md` | Checked against `rp.h`: matrix sources and destinations named, 48 parameters, the 256-parameter host limit, no reserve byte in `rp_keys_cfg`, measured CPU numbers, KRELL BLIP exists |

Not mine and not touched: `docs/OPERATOR-MANUAL.md`, `docs/QUICKSTART.md`, `docs/img/`, `docs/manual-shots/`.

## 2. What changed in the SRS

| Change | Detail |
|---|---|
| Statuses | A task is `done` only with a named test, script, screenshot or note. Every story has an **Evidence (16 Dec 2026)** line. The old "Reported so far" text is kept as "Reported at hand-over (before the fix waves)" |
| Criteria changed (marked **Changed 16 Dec 2026**) | S0.2.3.1 (224 ordinary commands, not 256); S1.1.3.1 (3 cents with drift); S1.3.1.1 (flat-shouldered folder, tolerance monotony); S1.4.2.1 (GATE not flat); S2.1.3.1 (no ENTER, two-tap jack); S2.3.1.1 (legend strip, y 217 - 278); S2.3.3.1 (DATA held, FOCUS reaches header and tabs); S2.4.1.1 (MOTION CALM); S3.4.3.1 (F1 LOCK); S3.4.4.1 (SURE? / UNDO); S5.1.1.1 (`VIBE_NOTES \| VIBE_NOTES_OWN_OCTAVE`, OMNI); S5.1.2.1 (view, MIDI mode, MOTION stored) |
| New features | F0.3.4 accessibility checks; F3.2.4 metronome; F5.2.3 independent reviews and fix waves |
| New stories (14) | S0.2.3.2, S0.3.4.1, S1.6.3.2, S2.3.3.4, S2.3.4.2, S2.3.4.3, S2.3.4.4, S3.1.1.3, S3.1.3.3, S3.2.4.1, S3.4.4.2, S5.1.1.2, S5.2.3.1, S5.2.3.2 |
| New requirements (16) | REQ-PLATFORM-019 to -022, REQ-QA-007 to -009, REQ-OSC-015, REQ-SEQ-022 to -024, REQ-UI-025 to -029 |
| New tasks outside new stories | T0.3.3.1.f (flash check into the gate and CI), T5.4.2.1.e (SPDX in 9 helpers), T1.6.3.1.d |
| Section 8 | 8.2 contrast after the review fixes; NFR-A11Y-009, -010, -011 text; NFR-PERF-001 with measured numbers |
| Roll-up (7.2) | Counted by script from the tables |

## 3. Final counts

| Level | proposed | ready | in progress | done | deferred | Total |
|---|---|---|---|---|---|---|
| Milestones | 0 | 0 | 4 | 3 | 0 | 7 |
| Epics | 0 | 0 | 8 | 18 | 0 | 26 |
| Features | 0 | 2 | 8 | 65 | 1 | 76 |
| Stories | 0 | 2 | 8 | 85 | 1 | 96 |
| Tasks | 0 | 16 | 1 | 261 | 7 | 285 |

Requirements (Appendix A, by the status of their story): 128 done, 12 in progress, 2 ready, 1 deferred, of 143. `Must`: 96 done, 10 in progress, 1 ready, of 107.

Stories not done: S0.2.3.1 (ring unit test), S0.3.3.1 (CI run, commit messages, flash check in the gate), S1.3.2.1, S1.4.3.1 and S2.4.1.1 (owner listening or approval), S2.3.3.2 (help-text wording against the manual), S5.3.1.1 (manual readability pass), S5.4.2.1 (`LICENSE`, tag, SPDX), S5.4.3.1 and S5.4.4.1 (submission and video: owner), S6.1.2.1 (deferred, M6).

## 4. Gate result (final run, 16 Dec 2026)

| Check | Result |
|---|---|
| `sh tools/test.sh` | ALL PASSED (26 checks): 14 native tests, wasm32 warning check (21 files), build + `vibe-check` PASSED (stage 1), 10 scripts |
| `vibe-check` CPU line | mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % of a 128-frame block (Node / V8; range over three runs on 16 Dec, the numbers vary from run to run); longest block 11 %; 992 KB; restart with 34 files ok |
| Draw time | 2.7 - 4.8 ms over three runs (highest: `torture.json`); limit 5 ms |
| `sh tests/a11y/flash-check.sh` | PASSED. FULL: mouth 0.62 per second, lamp 1.25 per second, worst second 2; CALM: 0 |
| Test sizes | `test_factory` 3571 checks, `test_uiseq` 537 checks, `test_osc` 47 PASS lines |
| Earlier runs the same day | While other agents edited files, a run was not clean (`notes/sound-qa.md` records a `test_uiseq` hang that passed on re-run). The final run above is green |

## 5. Findings for the integrator and other roles

| # | Finding | Where |
|---|---|---|
| 1 | `ci.yml` has never run; the flash check is in neither `tools/test.sh` nor `ci.yml` | OI-16, T0.3.3.1.f |
| 2 | No `LICENSE`, no tag, no `fmhub.json`; 9 helper scripts have no SPDX line | OI-26 |
| 3 | `vibe-check` is stage 1: block sizes and sample rates are "to follow"; WABT is missing, so extensions are not checked | `build/test-logs/build.log` |
| 4 | No stand-alone unit test of the command ring; `test_store` has no check for `motion`; OMNI routing has no direct test | T0.2.3.1.b, T2.3.4.2.c, T5.1.1.2.c |
| 5 | `notes/review-audio.md` dates its resolution "17 Dec"; the commit is 16 Dec 19:23 | – |
| 6 | `notes/fx.md` lines 101 - 102 are stale (PEAK 0.35, master 0.8; the code has 0.44 and 0.88); the `rp_fx_params.c` comment says the MASTER default is -1.1 dB, the screen shows -2.2 dB | `notes/manual.md` items 3, 4 |
| 7 | Items from `notes/manual.md` that need a decision: B changes the sound with no SURE? (OI-27); PLAY encoder 1 is silent on 5 of 8 sounds (OI-28); encoder pushes on the Box (OI-29) | SRS section 11 |
| 8 | The rate-limit interruption is described from the owner's account; the notes do not name the two agents | `playbook/sprint-plan.md` 4.2 |

## 6. Open questions for the owner

The full list is SRS section 11.1 (23 open issues). The ones that only the owner can close:

| ID | Question |
|---|---|
| OI-01 | Listen to the gate against the reference video (unreachable from the build environment). |
| OI-02, OI-22 | Listen to the kit; keep the new folder or restore the 259 curve. |
| OI-03, OI-12, OI-13 | Approve the look, the mascot, the icon text; the header possum on every page. |
| OI-06 | Is the deadline 18 Dec or 15 Dec? |
| OI-04, OI-05 | Submit; record the 60-second video. |
| OI-16 | Push the repository and run CI once. |
| OI-18 | Spring and leveller defaults, after listening. |
| OI-20, OI-24, OI-27, OI-28 | Four design decisions: DAW kit addressing, pitch-bend range, SURE? on sound change, PLAY encoder 1. |
| OI-25 | Compare the playbook pages with the official ISE playbook (it could not be opened). |

## 7. Known gaps in the documents

- The mapping to the ISE playbook is from knowledge, not from the source (OI-25).
- The Evidence lines name test files and test functions; where a test function was not read, the line names the file only.
- Section 12 R-15 and `sprint-plan.md` 4.2 describe the rate-limit interruption from the owner's brief, not from a notes file.
- The operator manual has not been checked against NFR-DOC (T5.3.1.1.f) and `notes/manual.md` lists 17 inconsistencies; TAXONOMY now has the three missing terms.
- Epics, features and milestones have no status cell; their status is derived by the rule in 7.2.

## 8. How the roll-up was made

A script read every story and task row of the SRS (status is the last cell), applied the status decisions above, inserted the new stories at fixed anchors, counted tasks per milestone, derived feature, epic and milestone status from their stories, and wrote section 7.2, the milestone status rows, the header counts, section 10 (requirements and stories per brief line from Appendix A) and the Status column of Appendix A. IDs, links and table columns were checked afterwards: no unknown ID, no broken link, no row with a wrong number of columns.
