# Design review process and ADR template

> **Summary**
>
> - **What this is.** How design decisions are made, reviewed and recorded in a two-day swarm build.
> - **The design is the contract.** `rp.h` and `rp_ui.h` are written first, by the integrator. Reviewing them is the design review.
> - **Changes go through notes.** An agent never edits the contract. It writes `notes/<module>-contract.md`. The integrator decides.
> - **Decisions that matter get an ADR** in [`../adr/`](../adr/README.md), using the template in section 4.

## 1. The three kinds of decision

| Kind | Example | Who decides | Where recorded |
|---|---|---|---|
| **Inside one module** | Which filter topology models the vactrol | The module's agent | `notes/<module>.md`, "decisions" |
| **Across modules** (the contract) | The envelope reaches the gate only through the matrix | The integrator | An ADR + the contract header |
| **Product** | Only two effects; the mascot | The owner | The brief; SRS; an ADR if it shapes the design |

## 2. The process

| Step | Who | What | Output |
|---|---|---|---|
| 1 Draft | Integrator | Write the contract headers from the owner's brief | `rp.h`, `rp_ui.h`, `ARCHITECTURE.md` |
| 2 Self-review | Integrator | Check the draft against the review questions in section 3 | Fixed headers |
| 3 Freeze | Integrator | Commit. From now on the headers change only by step 6 | The scaffold commit |
| 4 Build against it | All agents | Code to the contract. Do not edit it | Modules |
| 5 Raise issues | Any agent | Write the problem, the work-around used, and a proposed change | `notes/<module>-contract.md` |
| 6 Decide | Integrator | Read **all** contract notes together. Accept, reject or defer each. Change the header once | Updated header; ADR if significant; note of who must adapt |
| 7 Escalate | Integrator | Only if the change alters what the owner asked for | One entry in SRS section 11, with a default |

Step 5 keeps agents moving. Step 6 is batched on purpose: one contract change at an integration point costs far less than ten changes while ten agents are mid-task.

## 3. Review questions for a contract or an ADR

| # | Question |
|---|---|
| DR-1 | Does every line of the brief have a place in the design? |
| DR-2 | Can each module be written and tested with only this header and stubs? |
| DR-3 | For each shared field: which flow writes it? Is it 32 bits or less? |
| DR-4 | For each function: which flow may call it? Is that written down? |
| DR-5 | What is stored? Can it grow without breaking saved projects (append-only)? |
| DR-6 | Where is the CPU spent? Is there a control rate? |
| DR-7 | Can every function of the instrument be reached without pads and keys? |
| DR-8 | Does anything depend on colour, speed or a held gesture? |
| DR-9 | What is deliberately left out, and is that written down? |
| DR-10 | What would be expensive to change later? Those points need an ADR. |

## 4. When to write an ADR

Write one when a decision:

- changes or fixes the contract, **or**
- is hard to undo after release (stored formats, parameter ids, licence), **or**
- was chosen over a reasonable alternative that someone will ask about later.

Do not write one for a choice inside a single file that can be changed freely. That goes in the notes file.

## 5. ADR template

Copy this into `docs/adr/NNNN-short-title.md`. Keep it to one screen.

```markdown
# ADR NNNN – Title in plain words

> **Summary.** One or two sentences: the decision and the main reason.

| | |
|---|---|
| Status | proposed / accepted / superseded by ADR NNNN |
| Date | 2026-12-16 |
| Deciders | Integrator (and Owner, if a product decision) |
| Relates to | SRS IDs; contract lines; other ADRs |

## Context

What forces are at work? What does the brief, the platform or the schedule demand? Facts only.

## Decision

We will ... (one clear statement, then the details that follow from it).

## Consequences

| Good | Bad or costly |
|---|---|
| ... | ... |

## Alternatives considered

| Alternative | Why not |
|---|---|
| ... | ... |
```

ADR statuses: `proposed` (written, not yet confirmed), `accepted` (in force), `superseded` (replaced; the file stays). An accepted ADR is not edited in substance. A change of mind is a new ADR.
