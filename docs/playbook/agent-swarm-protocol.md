# Agent swarm protocol

> **Summary**
>
> - **What this is.** How one person directs about ten AI agents to build one firmware in two days, without losing the engineering fundamentals. It maps each ISE playbook practice onto agents.
> - **Five ideas.** (1) The contract comes first. (2) Every file has one owner. (3) Notes files are the hand-overs. (4) One integrator links, checks and commits. (5) The human is asked rarely, briefly, and always with a default.
> - **Why it works.** Agents are fast and literal. They do not meet, do not remember each other and do not negotiate. So everything a team normally settles by talking must be settled **in writing, before they start**.
> - **Status.** This is the method used for THE RED PANEL. Section 9 lists what it does not solve.

## 1. The problem this solves

A human team shares context through talk: stand-ups, reviews, a question across the desk. Agents in a swarm have none of that.

| A human team has | An agent has | So we need |
|---|---|---|
| Shared memory of yesterday | Only what is in its brief and in the files | Everything written down in the repository |
| The chance to ask a colleague | No channel to other agents | A contract that answers the questions in advance |
| Judgement about whose code it is | A literal reading of its instructions | Explicit file ownership |
| A sense of "almost done" | A final message, then it is gone | A hand-over file with a fixed shape |
| Fear of breaking the build | A wish to make *its* check pass | Checks that are private to each agent, and one public gate |
| Meetings to decide | Speed | One role that decides: the integrator |

## 2. The five rules

### Rule 1 – Contract first

Before any module is written, the integrator writes the **contract**: `rp.h` (types, shared state, every module's functions) and `rp_ui.h` (palette, layout, widgets, page interface). It is committed, and then frozen.

- The contract is code, so it is checked by the compiler, not by opinion.
- Each function is tagged with the flow that may call it: [A] audio, [C] control, [I] init. This carries the hardest rule of the platform (two flows) into every agent's work without a meeting.
- The contract also states meaning, not only types: ranges, units, who writes each field, what "0" means.
- **A design review of the contract is the design review of the product** ([`design-review.md`](design-review.md)).

Playbook practice replaced: design reviews, interface agreements, API documentation.

### Rule 2 – One owner per file

`ARCHITECTURE.md` lists every file and its owner role. An agent edits **only** its files.

- No two agents can conflict, so no merge is ever needed.
- When something breaks, there is no doubt who fixes it.
- An agent that needs another module to compile writes a **stub** in its own test folder. It never "just fixes" the other module.

Playbook practice replaced: branching strategy, merge and conflict handling, code ownership.

### Rule 3 – Notes files are the hand-overs

Each agent ends by writing `notes/<module>.md`. Contract problems go in `notes/<module>-contract.md`. Both have a fixed shape.

| `notes/<module>.md` must contain | Read by |
|---|---|
| **What was built**: files, functions | Integrator |
| **Decisions and why** | Integrator; ADR author |
| **Measured results**: the numbers from the tests | SRS (replaces † targets); manual |
| **Known gaps**: what is not done, not tested, or guessed | Integrator (plans the remaining time) |
| **CPU notes**: cost per voice per sample, tables, memory | Integrator (budget) |
| **Advice for neighbours**: how to call this module well | The agents that depend on it |

| `notes/<module>-contract.md` must contain | |
|---|---|
| The problem, with the line of the contract | |
| The work-around used inside the agent's own files | |
| A proposed change | |

A contract problem **never blocks** an agent. Write it down, work around it, carry on (WA-2).

Playbook practice replaced: stand-ups, status reports, pull-request descriptions, design-change requests.

### Rule 4 – One integrator

One agent has a different job from all others. It:

1. Writes and owns the contract.
2. Writes the briefs for the module agents (section 4).
3. Reads all notes. Decides all contract issues **together**, once per integration point.
4. Links the firmware. Only the integrator runs the full build.
5. Runs the quality gate. Only the integrator commits.
6. Returns failed work to its owner with the evidence. It does not silently rewrite modules.
7. Keeps the SRS statuses, open issues and risks true.
8. Talks to the owner.

Playbook practice replaced: tech lead, build master, CI, release manager, scrum master.

### Rule 5 – Human approval gates

The owner said: *push forward without me; notify with brief actionable approvals only when stuck.*

So there are only a few points where a person is needed. They are known in advance.

| Gate | Why a person | Form |
|---|---|---|
| **Taste**: sound of the gate, "woody", look, mascot | No agent can hear the reference or judge the owner's taste | A/B WAV or screenshot + one question |
| **Scope**: anything beyond the brief (a third effect, a stretch module) | The owner's product | Go / no-go with the top options |
| **Outside world**: hub submission, publishing a video | Needs the owner's account and identity | A prepared checklist |
| **Facts only the owner has**: the real deadline | Cannot be found in the repository | One question |

Everything else, the swarm decides and records.

**The shape of an approval request** (all of it fits on a phone screen):

```
APPROVAL NEEDED (OI-01) – low pass gate character
Decision: does the gate match your reference?
Listen:   build/out/lpg-ab/audio.wav (40 s)
Options:  A) accept   B) slower tail   C) darker tail   D) other: say what
Default:  A, if no answer by 18 Dec 12:00 CET
If B/C:   one constant changes; 20 minutes
```

Rules for requests:

- One decision per request. Options are lettered. There is always a default and a time.
- The request says what it costs to change later.
- Requests are bundled. The owner gets a list, not a stream.
- A request is never used to hand back ordinary engineering judgement.

## 3. The life of the swarm

```
 OWNER ── brief ──► INTEGRATOR
                      │ 1 writes contract + ARCHITECTURE.md + tools, commits (scaffold)
                      │ 2 writes one brief per role
                      ▼
      ┌───────┬───────┬───────┬───────┬──────────┬─────────┬────────┬───────┬───────┐
     OSC     LPG     FX    VOICE    SEQ     PLATFORM   UI-CORE  UI-SEQ   ART    DOCS      3 work in parallel,
      │       │       │       │       │          │         │        │       │       │       each in its own files,
      └───────┴───────┴───────┴───────┴──────────┴─────────┴────────┴───────┴───────┘       private checks only
                      │ 4 each hands over: files + tests + notes/<module>.md
                      ▼
                  INTEGRATOR
                      │ 5 reads notes, settles contract issues once, links, runs the gate
                      │ 6 returns failures to owners (short fix rounds, again in parallel)
                      │ 7 commits; updates SRS statuses, open issues, risks
                      ▼
                  MANUAL agent (needs the final captions)  ──►  INTEGRATOR: release gate
                      │
                      ▼
                    OWNER: approvals, listening tests, submission, video
```

## 4. Writing a brief

The brief is the only thing an agent knows. A good brief has these parts, in this order:

| Part | Content |
|---|---|
| Role and ownership | "You are the X agent. You own these files. Nothing else." |
| Read first | The exact files to read before writing anything |
| The product in two lines | So that local choices fit the whole |
| What to build | Behaviour, not implementation. Musical intent in plain words |
| What to test | Numbers and tolerances. These become the acceptance criteria |
| Hard rules | Platform rules that will fail the build |
| What to hand back | The notes file and its shape; the length of the final message |
| What to do when stuck | "Write it to the contract notes, work around it, carry on" |

Two tests of a brief: could the agent finish **without asking anything**? Could a second agent, given the same brief, produce work that fits the same contract?

## 5. Checks: private and public

| Check | Scope | Who runs it | Can it be broken by another agent's unfinished work? |
|---|---|---|---|
| `wasmcheck.sh <my files>` | Compile for the target, forbidden symbols | Each agent | No |
| `run.sh test_<me>.c <my files> <stubs>` | Unit tests with sanitizers | Each agent | No |
| `private-build.sh <id> <my files> <stubs>` | A private `.wasm` for `wasmtest` and `vibe-check` | Each agent | No |
| `tools/build.sh`, the quality gate | Everything | **Integrator only** | Yes – that is its purpose |

An agent's definition of done uses only private checks, so it is fully in the agent's own hands. The public gate belongs to the integrator. This split is what lets ten agents work at once without ten false alarms.

## 6. How the ISE practices map onto the swarm

| ISE practice | In a human team | In the swarm |
|---|---|---|
| Working agreement | A page the team signs | The same page, quoted in every brief |
| Definition of ready | Refinement meeting | The contract covers the task; files are owned; the brief passes section 4 |
| Definition of done | Team checklist | Private checks + notes file per agent; gate for the integrator |
| Backlog | Board | The SRS; IDs in notes and commits |
| Stand-up | Daily meeting | Notes files; the integrator's reading of them |
| Design review | Meeting on a design document | Review of the contract headers; ADRs |
| Code review | Pull request, two people | Self-review with the checklist; integrator review at hand-over; optional reviewer agent |
| Branching | Feature branches | File ownership |
| CI | Server on every push | Private checks per agent; the gate before each commit |
| Pairing | Two people, one keyboard | Not used. Parallelism is the gain |
| Unit tests | Written by the developer | Written by the same agent in the same task; numbers given in the brief |
| Observability | Logs and dashboards | Evidence in notes: commands and their output |
| Retrospective | Team meeting | The integrator fills the template from the notes; the owner adds a view |
| Engineering feedback | Collected for the platform team | Contract notes and "awkward" findings flow into `engineering-feedback.md` |
| Sprint demo | Live | Scripted performances: WAV and screenshots |

## 7. What can be parallel, and what cannot

| Parallel from the start | Why |
|---|---|
| DSP modules (OSC, LPG, FX) | Pure functions of their inputs; each fully testable alone |
| Voice glue, sequencer, platform, UI | Each codes against the contract and stubs the others |
| Art, documents | Depend on the contract only |

| Must be serial | Why |
|---|---|
| The contract, before everything | It is what makes the rest parallel |
| The first link, after the modules | Only then do mismatches in meaning show |
| Contract changes | One writer; batched |
| The operator manual, after the UI | It must quote the final captions |
| Approvals | One owner |

Rule of thumb: **anything two agents would both need to edit must be decided before they start, or by one of them only.**

## 8. Failure modes and guards

| Failure | How it shows | Guard |
|---|---|---|
| An agent edits a file it does not own | A second agent's work vanishes or stops compiling | Ownership list in every brief; integrator checks the changed-file list per agent |
| The contract is ambiguous | Two modules compile but disagree (units, who resets what, who advances time) | Meaning in the contract comments; module-integration tests; contract notes |
| An agent reports "done" without proof | Failure at link time | Evidence rule (WA-11): command + output |
| An agent runs the full build | False failures; wasted time; a panic "fix" outside its files | WA-3; private builds |
| Duplicate helpers | Two modules each write the same function | Shared helpers belong in the contract; found at review; fixed at integration |
| Hidden cross-flow state | Works in the emulator, races on the device | [A] / [C] tags; review checklist section 4 |
| The human becomes the bottleneck | Agents idle | Defaults on every question; bundle requests |
| Statuses drift from reality | The SRS says "done" for unlinked code | Only the integrator sets `done`, with evidence |
| Over-building | A module grows features nobody asked for | Brief says what **not** to build; MoSCoW in the SRS |
| A shared environment problem | Every agent hits the same tool failure and works around it differently | Report it in notes; the integrator fixes the tool once (see EF-30) |

## 9. Limits of this method

- **The contract carries all the risk.** A wrong contract is found late, at the first link. Mitigation: link early, even with half-finished modules.
- **No agent hears the instrument.** Objective proxies (decay times, spectra) stand in for ears. The owner's listening tests remain essential.
- **Review depth is limited** by having one integrator. A dedicated reviewer agent per module would be the next step.
- **Knowledge is lost between agents.** What is not in a notes file is gone. The notes shape (section 2, rule 3) is therefore not optional.
- **It suits a short build.** For longer work, return to branches, pull requests and CI ([`branching-and-commits.md`](branching-and-commits.md), section 5).
