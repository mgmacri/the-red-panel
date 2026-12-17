# Engineering fundamentals checklist

> **Summary**
>
> - **What this is.** The ISE playbook's engineering fundamentals checklist, filled in for THE RED PANEL.
> - **How to read it.** `Yes` = in place now. `Planned` = defined, to be done by the named role. `Adapted` = done in another form. `No` = consciously skipped.
> - **Status date.** 16 Dec 2026, after the first build, two reviews and two fix waves. Checked against `tools/test.sh` (26 checks, all passed), `.github/workflows/ci.yml` (never run) and `tests/a11y`.

## Source control

| Check | State | How |
|---|---|---|
| The main branch is always shippable | Adapted | Only gate-green commits (WA-21). Five commits on 16 Dec; the gate result is not written in the messages (T0.3.3.1.e) |
| Branch and merge strategy is agreed | Adapted | File ownership instead of branches – [`branching-and-commits.md`](branching-and-commits.md) |
| Commit messages follow a convention | No | Prefix + SRS ID. Messages are free text; they name the work, not the SRS ID |
| Secrets are never committed | Yes | There are none. `.gitignore` covers `build/`, `sdk`, outputs |
| Third-party code is separated and licensed | Yes | `sdk/` is a link, never edited, git-ignored. The generated test shim carries the SDK notice |
| The repository has a README, a licence and contribution rules | Adapted | `ARCHITECTURE.md` exists; a `README.md` exists; `LICENSE` is a release task (T5.4.2.1.a). On 16 Dec: `README.md` and `ARCHITECTURE.md` exist; **`LICENSE` does not yet** (T5.4.2.1.b, OI-26) |

## Work-item tracking

| Check | State | How |
|---|---|---|
| All work is in a backlog | Yes | [`../SRS.md`](../SRS.md) section 7 |
| Items have acceptance criteria | Yes | Gherkin per story |
| Items are small | Yes | Tasks of half a day or less |
| Commits link to items | No | IDs in commit messages. Commit messages do not carry IDs; the SRS Evidence lines carry the proof instead |
| Status is kept current | Yes | Integrator, from notes files (WA-22). The SRS was brought level with the repository on 16 Dec 2026 and the roll-up is counted by script |

## Testing

| Check | State | How |
|---|---|---|
| Unit tests exist for the code | Yes | One `test_<module>.c` per module (WA-4). 14 native tests pass (16 Dec) |
| Unit tests run on the developer's machine | Yes | `tests/native/run.sh` – but see EF-30: the sanitizer runtime was missing on the build host |
| Integration tests | Yes | Stubs; then the linked build. `test_voice`, `test_factory`, `test_uiseq` and `test_main` run real modules together |
| End-to-end tests | Yes | `tests/scripts/*.json` with `wasmtest`. 10 scripts pass in the gate |
| Performance is measured | Yes | `vibe-check` CPU line; `stress.json`. `vibe-check` CPU line: mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %, peak 24 - 89 % (build machine). No `stress.json`: `torture.json` instead |
| Tests run before merge | Yes | The quality gate, `tools/test.sh` (WA-21) |
| The test strategy is written | Yes | [`test-strategy.md`](test-strategy.md) |

## CI/CD

| Check | State | How |
|---|---|---|
| A build runs on every change | Yes | Per-module `wasmcheck` by each agent; full build by the integrator; `.github/workflows/ci.yml` on push (written; **never run**, OI-16) |
| The pipeline runs the tests | Adapted | `tools/test.sh`: native tests (incl. `tests/stubs_*`), warning check, build, `vibe-check`, every script. **The flash check (`tests/a11y/flash-check.sh`) is not in it** |
| The build is reproducible | Yes | Pinned Zig 0.13.0; the SDK pinned to a commit in CI; one script |
| Deployment is automated | Adapted | The zip is built automatically; submission is manual (owner) |

## Code reviews

| Check | State | How |
|---|---|---|
| Every change is reviewed | Adapted | Integrator reviews at hand-over with the checklist |
| There is a review checklist | Yes | [`code-review-checklist.md`](code-review-checklist.md) |
| Linters or warnings-as-errors | Yes | `-Wall -Wextra`, forbidden-symbol scan, ASan, UBSan |

## Design reviews

| Check | State | How |
|---|---|---|
| Design is reviewed before coding | Yes | The contract headers were written and committed first |
| Decisions are recorded | Yes | [`../adr/`](../adr/README.md) |
| There is a process to change the design | Yes | [`design-review.md`](design-review.md) |

## Observability

| Check | State | How |
|---|---|---|
| The system reports its health | Adapted | `ST`: meters, gain reduction, glow, step positions – all on screen |
| Logging | No (by rule) | Forbidden in the audio path; not needed in the control path |
| Performance metrics | Adapted | `vibe-check` (CPU), `wasmtest` (`draw_max_ms`) |
| Failures are visible | Yes | A dropped command (`rp_cmd_push` returns 0) and a refused lock show a toast and keep the state visible. Critical commands are never dropped (ADR 0017); SURE? and UNDO (ADR 0019) |

## Security

| Check | State | How |
|---|---|---|
| Threat model | Adapted | Sandbox (WebAssembly), no network, no secrets, no user accounts. Inputs: MIDI, host events, one stored file |
| Input validation | Yes | The stored file: magic, version, size check, fall-back (REQ in S5.1.2.1). Host values are clamped. `rp_pat()` clamps the pattern index. `test_store`: truncated and corrupt files, 1000-case fuzz |
| Memory safety | Yes | All static memory; ASan and UBSan in tests; chunk size bounded (`RP_MAX_CHUNK`). ASan and UBSan on 14 tests; no heap; the audio review (A1 - A13) found and fixed ring and recovery faults |
| Dependencies | Yes | Only the SDK |
| Licence compliance | Adapted | GPL-3.0-or-later with SPDX lines; SDK Apache-2.0 unmodified (ADR 0010). SPDX lines are in every firmware source; **9 helper scripts lack one and there is no `LICENSE` file** (OI-26) |

## Documentation

| Check | State | How |
|---|---|---|
| Project overview | Yes | `ARCHITECTURE.md` |
| Requirements | Yes | SRS |
| Decisions | Yes | ADRs |
| User documentation | Adapted | Operator manual (S5.3.1.1). `docs/OPERATOR-MANUAL.md` exists (836 lines); not yet checked against the captions |
| Code is commented where it matters | Yes | File header: what it models and how. Comments say why. Header comments in every source file (checked on 16 Dec) |

## Accessibility

| Check | State | How |
|---|---|---|
| Accessibility requirements exist | Yes | NFR-A11Y-001 to -013; NFR-DOC-001 to -003 |
| They are tested | Yes | Greyscale audit, contrast table (SRS 8.1, 8.2), flash-rate helper, FOCUS walk, `nopads.json`. `tests/a11y/flash-check.sh` PASSED; contrast tables 8.1 and 8.2; `nopads.json`; FOCUS walk in `ui-tour.json`. The flash check is not yet in `tools/test.sh` or CI (T0.3.3.1.f) |
| Documents are accessible | Yes | Summary boxes, plain language, tables, IDs, glossary, text diagrams |
| An expert reviews | Adapted | The owner works in this field: OI-03, OI-13. The UI review (R01 - R24) was an agent expert; the owner's own review is open (OI-03, OI-13) |

## Developer experience

| Check | State | How |
|---|---|---|
| One command to build | Yes | `sh tools/build.sh` |
| One command to test a module | Yes | `sh tests/native/run.sh ...` |
| A fast inner loop that does not need the whole system | Yes | `wasmcheck.sh`, stubs, `private-build.sh` |
| Onboarding takes minutes | Yes | Read `ARCHITECTURE.md` and `rp.h` |
| The same maths in test and on the device | Yes | `mkshim.sh` extracts the SDK's `vd_*` |

## Maintainability: configuration and content in data (added 17 Dec 2026, ADR 0026)

The playbook's non-functional requirements, maintainability: "Configurability: the software allows configuration through external files or settings rather than hard-coded values". Its automated testing guidance: "Parameterize everything". Until 17 Dec 2026 the project broke both: `rp_factory.c` built every factory sound, pattern and the song in C, and `rp_core.c` / `rp_edit.c` set the defaults in code (SRS OI-40). The owner's rule is now `CLAUDE.md` rule 1.

| Check | State | How |
|---|---|---|
| Content lives in data, not in code | Yes | `data/factory/*.txt` (sounds, empty pattern, patterns, song, fresh-project settings). `rp_factory.c` only loads ([`../CONTENT.md`](../CONTENT.md)) |
| Default configuration lives in data | Yes | Tempo, BPM/PAT, song mode, effects, keyboard, view, the empty pattern: `project.txt`, `blank.txt`. `rp_core_init` sets none |
| One loader for factory and saved projects | Yes | `rp_store_load_files()` is the loader of `rp_store_load()`; the bytes come from the firmware's own writer (`tools/factory/rpfac`) |
| A platform limit that forces an exception is written down first | Yes | ADR 0026: a package cannot ship data files, so the data travels inside the `.wasm` as generated bytes (`build/gen/`, never committed) |
| Content cannot creep back into code | Yes | `tools/factory/guard.sh` in `tools/test.sh` |
| Tests are parameterized by their own data | Yes | Native tests start from `tests/fixtures/factory`, scripts from `tests/fixtures/project`; only the tests of the content read `data/factory` (the guard checks it) |
| The change was proven to change nothing | Yes | Fresh project, library, 58 sound renders, the MOTM loop and the whole song bit-identical to git `8ccd626`; `test_content` keeps the pin |
| Remaining stubs that build test content in C | No | `tests/stubs/stub_factory.c`, `tests/stubs_uiseq/stub_factory.c`, `tests/stubs_ui/stub_engine.c`, `tests/native/stub_voice_for_seq.c`, `stub_seq_for_voice.c` stand in for modules in private builds and module tests. Open: SRS OI-41 |

## Retrospectives and feedback

| Check | State | How |
|---|---|---|
| A retrospective is held | Yes | [`retrospective-template.md`](retrospective-template.md). [`retrospective.md`](retrospective.md), written 16 Dec 2026 from the notes |
| Feedback to the platform is collected | Yes | [`engineering-feedback.md`](engineering-feedback.md) |
