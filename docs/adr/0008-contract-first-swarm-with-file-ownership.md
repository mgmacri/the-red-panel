# ADR 0008 – Contract-first swarm development with file ownership

> **Summary.** The integrator writes the contract headers first and freezes them. Then about ten agents build in parallel, each owning its own files. Only the integrator changes the contract and commits.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator; Owner (product decision) |
| Relates to | `ARCHITECTURE.md`; `playbook/agent-swarm-protocol.md`; CON-013; REQ-DOCS-006; R-03; R-12 |

## Context

The owner wants agent swarms that push forward without him. Agents cannot talk to each other and work fast and literally. Without structure, parallel agents edit the same files, invent incompatible interfaces and report 'done' against private ideas of done.

## Decision

We will: (1) write `rp.h` and `rp_ui.h` before any module; (2) give every file exactly one owner role; (3) forbid agents to edit the contract – problems go to `notes/<module>-contract.md` with a work-around; (4) forbid agents to run the full build – they use per-file and private builds; (5) require `notes/<module>.md` as the hand-over; (6) let only the integrator link, run the gate and commit.

## Consequences

| Good | Bad or costly |
|---|---|
| All roles started at the same moment after the scaffold commit | The contract carries the risk: a mistake in it is found at the first link |
| No merge conflicts by construction | Contract issues wait for an integration point; agents carry work-arounds meanwhile |
| Clear responsibility for every defect | Shared helpers get duplicated or declared locally until the contract catches up (seen with the `rpui_*` helpers) |
| The owner is interrupted only at known gates | One integrator is a bottleneck and a single point of review |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Sequential development by one agent | Too slow for two days; no parallel gain |
| Free-for-all in one tree | Conflicts and overwritten work |
| Git branches per agent with merges | Merge work and conflict resolution with nobody to negotiate; file ownership avoids the need |
| Agents may edit the contract | Ten writers of one header while ten modules depend on it |
