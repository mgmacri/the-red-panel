# Engineering fundamentals checklist

> **Summary**
>
> - **What this is.** The ISE playbook's engineering fundamentals checklist, filled in for THE RED PANEL.
> - **How to read it.** `Yes` = in place now. `Planned` = defined, to be done by the named role. `Adapted` = done in another form. `No` = consciously skipped.
> - **Status date.** 16 Dec 2026, during the build. The integrator re-checks it at release (DoD-R).

## Source control

| Check | State | How |
|---|---|---|
| The main branch is always shippable | Planned | Only gate-green commits (WA-21) |
| Branch and merge strategy is agreed | Adapted | File ownership instead of branches – [`branching-and-commits.md`](branching-and-commits.md) |
| Commit messages follow a convention | Planned | Prefix + SRS ID |
| Secrets are never committed | Yes | There are none. `.gitignore` covers `build/`, `sdk`, outputs |
| Third-party code is separated and licensed | Yes | `sdk/` is a link, never edited, git-ignored. The generated test shim carries the SDK notice |
| The repository has a README, a licence and contribution rules | Planned | `ARCHITECTURE.md` exists; a `README.md` exists; `LICENSE` is a release task (T5.4.2.1.a) |

## Work-item tracking

| Check | State | How |
|---|---|---|
| All work is in a backlog | Yes | [`../SRS.md`](../SRS.md) section 7 |
| Items have acceptance criteria | Yes | Gherkin per story |
| Items are small | Yes | Tasks of half a day or less |
| Commits link to items | Planned | IDs in commit messages |
| Status is kept current | Planned | Integrator, from notes files (WA-22) |

## Testing

| Check | State | How |
|---|---|---|
| Unit tests exist for the code | Planned | One `test_<module>.c` per module (WA-4) |
| Unit tests run on the developer's machine | Yes | `tests/native/run.sh` – but see EF-30: the sanitizer runtime was missing on the build host |
| Integration tests | Planned | Stubs; then the linked build |
| End-to-end tests | Planned | `tests/scripts/*.json` with `wasmtest` |
| Performance is measured | Planned | `vibe-check` CPU line; `stress.json` |
| Tests run before merge | Yes | The quality gate, `tools/test.sh` (WA-21) |
| The test strategy is written | Yes | [`test-strategy.md`](test-strategy.md) |

## CI/CD

| Check | State | How |
|---|---|---|
| A build runs on every change | Yes | Per-module `wasmcheck` by each agent; full build by the integrator; `.github/workflows/ci.yml` on push (written, not yet run) |
| The pipeline runs the tests | Yes | `tools/test.sh`: native tests, warning check, build, `vibe-check`, every script |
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
| Failures are visible | Planned | A dropped command (`rp_cmd_push` returns 0) and a refused lock show a toast and keep the state visible |

## Security

| Check | State | How |
|---|---|---|
| Threat model | Adapted | Sandbox (WebAssembly), no network, no secrets, no user accounts. Inputs: MIDI, host events, one stored file |
| Input validation | Planned | The stored file: magic, version, size check, fall-back (REQ in S5.1.2.1). Host values are clamped. `rp_pat()` clamps the pattern index |
| Memory safety | Planned | All static memory; ASan and UBSan in tests; chunk size bounded (`RP_MAX_CHUNK`) |
| Dependencies | Yes | Only the SDK |
| Licence compliance | Planned | GPL-3.0-or-later with SPDX lines; SDK Apache-2.0 unmodified (ADR 0010) |

## Documentation

| Check | State | How |
|---|---|---|
| Project overview | Yes | `ARCHITECTURE.md` |
| Requirements | Yes | SRS |
| Decisions | Yes | ADRs |
| User documentation | Planned | Operator manual (S5.3.1.1) |
| Code is commented where it matters | Planned | File header: what it models and how. Comments say why |

## Accessibility

| Check | State | How |
|---|---|---|
| Accessibility requirements exist | Yes | NFR-A11Y-001 to -013; NFR-DOC-001 to -003 |
| They are tested | Planned | Greyscale audit, contrast table (SRS 8.1), flash-rate helper, FOCUS walk, `nopads.json` |
| Documents are accessible | Yes | Summary boxes, plain language, tables, IDs, glossary, text diagrams |
| An expert reviews | Planned | The owner works in this field: OI-03, OI-13 |

## Developer experience

| Check | State | How |
|---|---|---|
| One command to build | Yes | `sh tools/build.sh` |
| One command to test a module | Yes | `sh tests/native/run.sh ...` |
| A fast inner loop that does not need the whole system | Yes | `wasmcheck.sh`, stubs, `private-build.sh` |
| Onboarding takes minutes | Yes | Read `ARCHITECTURE.md` and `rp.h` |
| The same maths in test and on the device | Yes | `mkshim.sh` extracts the SDK's `vd_*` |

## Retrospectives and feedback

| Check | State | How |
|---|---|---|
| A retrospective is held | Planned | [`retrospective-template.md`](retrospective-template.md) |
| Feedback to the platform is collected | Yes | [`engineering-feedback.md`](engineering-feedback.md) |
