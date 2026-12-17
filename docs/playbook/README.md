# Playbook – how we engineer THE RED PANEL

> **Summary**
>
> - **What this is.** The Microsoft ISE (Industry Solutions Engineering) *Engineering Fundamentals Playbook*, applied to a two-day hackathon with **one human and about ten AI agents**.
> - **The idea.** Keep every practice that protects quality. Shrink or replace every practice that assumes days of calendar time or a team of people in meetings.
> - **Start here.** The table below says what we adopted, adapted or skipped, and why. Each row links to a one-page document.
> - **The new part.** [`agent-swarm-protocol.md`](agent-swarm-protocol.md) maps the playbook's team practices onto agents.

## 1. Practices: adopted, adapted, skipped

**Adopted** = used as the playbook describes. **Adapted** = same aim, different form. **Skipped** = consciously not done, with the risk named.

| Playbook area | Practice | Decision | What we do here | Why |
|---|---|---|---|---|
| Agile | Working agreement | Adopted | [`working-agreement.md`](working-agreement.md); the short form is in `ARCHITECTURE.md` | Agents follow written rules exactly. A written agreement is the strongest tool we have |
| Agile | Definition of ready | Adapted | [`definition-of-ready.md`](definition-of-ready.md): "ready" = the contract covers it and the files are owned | Agents cannot ask clarifying questions in a refinement meeting. The contract must answer them first |
| Agile | Definition of done | Adopted | [`definition-of-done.md`](definition-of-done.md): task, story, feature, milestone, release | Without it, ten agents report ten meanings of "done" |
| Agile | Backlog: epics, features, stories, tasks | Adopted | [`../SRS.md`](../SRS.md) section 7, with the [`../TAXONOMY.md`](../TAXONOMY.md) | Asked for by the owner |
| Agile | Sprint planning, sprint goal | Adapted | [`sprint-plan.md`](sprint-plan.md): milestones as hour-boxes; the integrator plans, not a meeting | Two days. One planning pass |
| Agile | Daily stand-up | Adapted | Replaced by `notes/<module>.md` hand-overs read by the integrator | Agents run at the same time and do not meet. A notes file is an asynchronous stand-up |
| Agile | Estimation (story points) | Skipped | Tasks are capped at half a day instead | No velocity history exists; the cap gives the same safety |
| Agile | Sprint demo | Adapted | Scripted `wasmtest` runs give WAV and screenshots for the owner | The owner is not watching live |
| Agile | Retrospective | Adopted | [`retrospective-template.md`](retrospective-template.md), filled once at the end | Cheap, and the swarm method is new: we need the lessons |
| Source control | One repository, main always shippable | Adopted | [`branching-and-commits.md`](branching-and-commits.md) | Standard |
| Source control | Feature branches and pull requests | Adapted | **File ownership replaces branches.** Agents work in the same tree on different files; only the integrator commits | Merge conflicts cannot happen when no two agents own the same file. It removes the merge step from a two-day schedule |
| Source control | Commit message convention | Adopted | Conventional prefix plus the SRS IDs | Traceability from commit to story |
| Work-item tracking | Tracked items linked to commits | Adapted | The SRS is the tracker. IDs go in commit messages and notes | Agents read and write files, not boards. Markdown in the repository is always in reach |
| Testing | Unit tests | Adopted | Native tests with sanitizers and the SDK's own maths | See [`test-strategy.md`](test-strategy.md) |
| Testing | Integration tests | Adopted | Module tests with stubs; then the linked build | |
| Testing | End-to-end tests | Adopted | Scripted `wasmtest` performances | |
| Testing | Performance tests | Adapted | The `vibe-check` CPU line and a stress script | No device and no published device budget |
| Testing | Test-driven development | Adapted | Tests are written by the same agent in the same task, not strictly first | The acceptance criteria exist first (in the SRS); that is the part of TDD that matters most here |
| Testing | Fault injection, load, chaos | Skipped | `vibe-check` already feeds random input and pulls a media source | No service, no network |
| Testing | UI automation | Adapted | Screenshots from scripts, inspected against a checklist | No pixel-diff tool in two days |
| CI/CD | Continuous integration on every change | Adopted | One gate script, `tools/test.sh`, run by the integrator before each commit and by a GitHub Actions workflow (`.github/workflows/ci.yml`) on push | The workflow is written but could not run in the build environment; the local gate is what protects main during the hackathon |
| CI/CD | Continuous delivery | Adapted | The build produces the release zip. A person submits it | The hub needs the owner's account |
| Code reviews | Every change reviewed | Adapted | [`code-review-checklist.md`](code-review-checklist.md). The integrator reviews each module at hand-over; a reviewer agent may be added | There is no second human. The checklist makes the review repeatable |
| Design reviews | Design before code; decision log | Adapted | The contract headers **are** the design review. Decisions are in [`../adr/`](../adr/README.md). Process: [`design-review.md`](design-review.md) | A header compiles; a design document does not |
| Design reviews | Trade studies, spikes | Skipped | Short "alternatives" in each ADR instead | No time for spikes; DSP choices are reversible inside one file |
| Observability | Logging, metrics, tracing, dashboards | Adapted | Not allowed in the audio path. The status struct `ST`, the meters and `vibe-check`'s report are our telemetry | Real-time audio: a log call in the audio path is a defect |
| Security | Threat model, secrets, dependency scan | Adapted | A short review: no network, no secrets, no third-party code except the SDK; file names for storage are fixed strings | A firmware in a sandbox has a small attack surface. See the checklist |
| Documentation | README, design docs, how-to | Adopted | `ARCHITECTURE.md`, SRS, ADRs, operator manual, notes | |
| Accessibility | Accessibility as a requirement | Adopted, strengthened | First-class non-functional requirements (NFR-A11Y-001 to -013, NFR-DOC-001 to -003) with checks | The owner's field; and the VIBE Box has no pads or keys |
| Maintainability | Configuration through external files, not hard-coded values | Adopted (17 Dec 2026, after a breach) | Factory content and default settings are text in `data/factory/`, built by the firmware's own writer into the `.wasm` and loaded like a saved project; `tools/factory/guard.sh` keeps them out of C. [`engineering-fundamentals-checklist.md`](engineering-fundamentals-checklist.md#maintainability-configuration-and-content-in-data-added-17-dec-2026-adr-0026), ADR 0026, [`../CONTENT.md`](../CONTENT.md) | `CLAUDE.md` rule 1. Before this, content was C code (SRS OI-40) |
| Testing | Parameterize everything | Adopted (17 Dec 2026) | Tests start from their own data, `tests/fixtures/factory` and `tests/fixtures/project`; only the tests of the content read `data/factory` | `CLAUDE.md` rule 1: tests never depend on factory content |
| Developer experience | One-command build and test; fast inner loop | Adopted | `tools/build.sh`, `tests/native/run.sh`, `wasmcheck.sh`, `private-build.sh` | An agent's inner loop must not depend on other agents' unfinished files |
| Engineering feedback | Feedback to platform owners | Adopted | [`engineering-feedback.md`](engineering-feedback.md) | We are early users of the SDK |
| Team | Pair / mob programming | Skipped | Contract-first parallel work instead | Agents gain nothing from pairing on one file; they gain a lot from not blocking each other |
| Team | Onboarding guide | Adapted | `ARCHITECTURE.md` is the onboarding: an agent reads it and the contract, then starts | An agent is "onboarded" at the start of every task |

## 2. The pages

| Page | Use it when |
|---|---|
| [`working-agreement.md`](working-agreement.md) | You start any task |
| [`definition-of-ready.md`](definition-of-ready.md) | You hand out a task |
| [`definition-of-done.md`](definition-of-done.md) | You report a task, close a story or cut a release |
| [`engineering-fundamentals-checklist.md`](engineering-fundamentals-checklist.md) | You audit the project |
| [`test-strategy.md`](test-strategy.md) | You write or run tests |
| [`code-review-checklist.md`](code-review-checklist.md) | You review a module |
| [`design-review.md`](design-review.md) | You want to change the contract or record a decision |
| [`branching-and-commits.md`](branching-and-commits.md) | You commit (integrator only) |
| [`agent-swarm-protocol.md`](agent-swarm-protocol.md) | You direct or join the swarm |
| [`sprint-plan.md`](sprint-plan.md) | You need to know what happens when |
| [`retrospective-template.md`](retrospective-template.md) | The build is over |
| [`engineering-feedback.md`](engineering-feedback.md) | Something in the SDK got in the way |

## 3. Source

The ISE Engineering Fundamentals Playbook is published by Microsoft at <https://microsoft.github.io/code-with-engineering-playbook/>. This folder applies its ideas; it does not copy its text. The playbook was not reachable for a line-by-line check during the build, so the mapping above is from knowledge of its structure. Treat section names as paraphrases.
