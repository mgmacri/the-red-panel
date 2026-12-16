# Definition of done

> **Summary**
>
> - **What this is.** What "done" means at five levels: task, story, feature, milestone (our sprint) and release.
> - **The rule.** "Done" always comes with evidence: a command and its result, a file, or a screenshot.
> - **Partly done is not done.** Say `in progress` and list what is missing.

## 1. Task

| # | Check | Evidence |
|---|---|---|
| DoD-T1 | The files compile warning-free for the target | `sh tests/native/wasmcheck.sh <files>` prints `ok` for each |
| DoD-T2 | Unit tests for the new behaviour exist and pass | `sh tests/native/run.sh ...` ends with PASS, exit code 0 |
| DoD-T3 | No file outside the owner's list was touched | The list of changed files |
| DoD-T4 | The code follows the style and the two-flow tags | [`code-review-checklist.md`](code-review-checklist.md), self-review |
| DoD-T5 | `notes/<module>.md` is written or updated | The file |
| DoD-T6 | Contract issues are in `notes/<module>-contract.md` | The file, or "none" in the notes |

For a document task: the document has a summary box, follows NFR-DOC-001 to -003, and its links work.

## 2. Story

| # | Check | Evidence |
|---|---|---|
| DoD-S1 | All its tasks are done | Task statuses |
| DoD-S2 | Every acceptance criterion passes | The test name or script that covers each "Then" |
| DoD-S3 | † numbers are replaced by measured ones, or confirmed | The notes file |
| DoD-S4 | It works in the linked firmware, not only with stubs | A `wasmtest` run |
| DoD-S5 | Accessibility checks for anything drawn, named or lit | Screenshot inspected against NFR-A11Y-001, -002, -003, -006 |
| DoD-S6 | It works without pads and keys, if it is a UI story | `nopads.json` or a FOCUS walk |
| DoD-S7 | The SRS status is updated by the integrator | SRS |

## 3. Feature

| # | Check | Evidence |
|---|---|---|
| DoD-F1 | All its stories are done | Story statuses |
| DoD-F2 | It can be demonstrated in under a minute in the emulator or by a script | Script name, WAV, screenshots |
| DoD-F3 | The HOME help of each page it touches describes it | Screenshot of the help |
| DoD-F4 | The manual writer has what is needed | Notes file names the controls and their exact captions |

## 4. Milestone (our "sprint")

| # | Check | Evidence |
|---|---|---|
| DoD-M1 | The milestone's exit criteria in the SRS are met | SRS section 7 |
| DoD-M2 | The quality gate is green | Gate output in the commit message |
| DoD-M3 | The work is committed by the integrator | Commit hash |
| DoD-M4 | Open issues and risks are updated | SRS sections 11 and 12 |
| DoD-M5 | `Must` stories not done are listed with a plan or a decision to defer | Integration notes |

## 5. Release

| # | Check | Evidence |
|---|---|---|
| DoD-R1 | `vibe-check` ends with `PASSED` on the release build | Its report in `notes/integration.md` |
| DoD-R2 | All native tests pass; all scripts run | Gate output |
| DoD-R3 | Every `Must` requirement is `done`, or deferred **by the owner** | SRS Appendix A |
| DoD-R4 | The CPU line is recorded and within NFR-PERF-001 | `notes/integration.md` |
| DoD-R5 | The project survives a restart (storage) | `store.json` screenshots |
| DoD-R6 | The accessibility audit is done: greyscale, contrast, flash rate, FOCUS walk, no-pads script | Audit notes |
| DoD-R7 | `icon.png`, `firmware.json`, licence text and SPDX lines are in place | Files |
| DoD-R8 | The text scan finds product names only as inspirations | Scan output |
| DoD-R9 | The operator manual matches the screen captions | Manual review |
| DoD-R10 | The traceability matrix has no empty row | SRS section 10 |
| DoD-R11 | The owner has the submission checklist and the list of open approvals | The message to the owner |
| DoD-R12 | The retrospective is filled in | [`retrospective-template.md`](retrospective-template.md) |
