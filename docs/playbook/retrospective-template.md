# Retrospective template

> **Summary**
>
> - **What this is.** The template for the one retrospective of the hackathon. The integrator fills it at the end, from the notes files. The owner adds a view.
> - **Time.** Fifteen minutes to fill. Facts first, opinions second, actions last.
> - **Rule.** Every action has an owner and a place where it will live (an SRS item, an ADR, an engineering-feedback entry, or the next brief).

## 1. Facts

| Question | Answer |
|---|---|
| Dates and wall-clock time of the build | |
| Number of agents; roles | |
| Commits; lines of firmware code; lines of test code | |
| Native tests: count, pass / fail | |
| Scripts: count, pass / fail | |
| `vibe-check`: result; CPU line (mean, 99.9th percentile, peak) | |
| `draw_max_ms` | |
| SRS: stories done / total; `Must` requirements done / total | |
| Contract issues raised; accepted; rejected; deferred | |
| Approval requests sent to the owner; answered; time to answer | |
| Fix rounds after the first link | |

## 2. Milestones: plan against actual

| Milestone | Planned box | Actual | What moved it |
|---|---|---|---|
| M0 Foundations | | | |
| M1 The Voice | | | |
| M2 The Player | | | |
| M3 The Sequencer | | | |
| M4 Effects and Mix | | | |
| M5 Ship | | | |
| M6 Stretch | | | |

## 3. What went well (keep)

| # | What | Evidence | Why it worked |
|---|---|---|---|
| K-1 | | | |

## 4. What did not go well (change)

| # | What | Evidence | Root cause |
|---|---|---|---|
| C-1 | | | |

Prompts, if the list is short:

- Where did two modules disagree at the first link? Was the contract unclear, or unread?
- Which † numbers in the SRS were wrong, and by how much?
- Which test would have caught the worst defect earlier?
- Did any agent touch a file it did not own? Why did the brief allow it?
- Did any agent stop and wait? For what?
- What did the owner have to do that an agent could have done?
- What did agents do that the owner would have wanted to decide?
- Which accessibility check found something? Which found nothing?

## 5. The swarm method itself

| Question | Answer |
|---|---|
| Was the contract enough to work without questions? What was missing? | |
| Were the briefs enough? Which brief needed the most rework? | |
| Were the notes files enough for integration and for the manual? | |
| How much of the work was truly parallel? What forced a wait? | |
| Was one integrator enough? | |
| What would we parallelise next time that we did not? | |
| What would we do serially next time that we did in parallel? | |

## 6. Actions

| # | Action | Owner | Lives in | Due |
|---|---|---|---|---|
| A-1 | | | | |

## 7. The owner's view

| Question | Answer |
|---|---|
| Does it sound like what you asked for? | |
| Does it look like what you asked for? | |
| Were you interrupted too much, too little, about right? | |
| Were the approval requests clear and short enough? | |
| Are the documents readable for you and for your users? | |
| One thing to do differently next time | |
