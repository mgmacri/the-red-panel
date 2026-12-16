# Branching and commits

> **Summary**
>
> - **One branch.** `main`. It is always shippable.
> - **No feature branches during the swarm build.** File ownership does the job of branches: no two agents edit the same file, so nothing ever needs merging.
> - **One committer.** Only the integrator commits, and only when the quality gate is green.
> - **Commit messages** carry a type, a scope and SRS IDs.

## 1. Why not branches and pull requests?

The ISE playbook recommends short-lived branches and reviewed pull requests. Their aims are: isolate unfinished work, review every change, keep main healthy. Here the same aims are met another way.

| Aim | Usual way | Our way |
|---|---|---|
| Isolate unfinished work | A branch per feature | A file (or files) per agent. Unfinished files do not break others, because agents do not run the full build (WA-3) |
| Avoid conflicts | Merge or rebase | Conflicts cannot occur: one owner per file (CON-013) |
| Review every change | Pull request | Review at hand-over with [`code-review-checklist.md`](code-review-checklist.md) |
| Keep main healthy | CI on the pull request | The quality gate before each commit (WA-21) |
| A clear history | Squash-merge | One integration commit per module or milestone |

Cost of our way: the working tree between commits contains unreviewed work. That is acceptable for two days. It is **not** how the project should run after the hackathon – see section 5.

## 2. Who may do what

| Action | Agents | Integrator | Owner |
|---|---|---|---|
| Edit own files | Yes | Yes | – |
| Edit the contract | No | Yes | – |
| Run `wasmcheck`, native tests, private builds | Yes | Yes | – |
| Run the full build and `vibe-check` | No | Yes | Yes |
| `git commit` | **No** | Yes | Yes |
| Tag a release | No | Yes | Yes |
| Push / publish / submit | No | No (prepares) | Yes |

## 3. When the integrator commits

| Commit point | Contains | Gate |
|---|---|---|
| Scaffold | Contract, core, tools | Headers compile |
| Module hand-over | One module + its tests + its notes | G1, G2 for that module |
| First link | `main.c` and contract fixes | G1 - G3 |
| Milestone | Everything for the milestone | G1 - G4 (`sh tools/test.sh`) |
| Release | Version bump, icon, licence, manual | G1 - G5 |

## 4. Commit messages

```
<type>(<scope>): <what changed, in the imperative, 72 characters or fewer>

<why, in one or two short sentences>

Refs: <SRS IDs, ADRs>
Gate: <which gate steps ran and their result>
```

| Type | Use for |
|---|---|
| `feat` | New behaviour |
| `fix` | A defect |
| `test` | Tests only |
| `docs` | Documents only |
| `build` | Tools, scripts |
| `refactor` | No behaviour change |
| `contract` | A change to `rp.h` or `rp_ui.h` (always with the notes or ADR that caused it) |

Scopes are the taxonomy's domains in lower case: `osc`, `lpg`, `fx`, `mod`, `seq`, `keys`, `ui`, `platform`, `qa`, `docs`, `art`.

Example:

```
feat(lpg): vactrol low pass gate with three modes

Fast attack, slow level-dependent decay; all constants in one block for tuning (OI-01).

Refs: S1.4.1.1 S1.4.1.2 S1.4.2.1 REQ-LPG-001..007
Gate: G1 test_lpg all PASS, G2 ok
```

## 5. After the hackathon

When more than one human works on the project, switch to the playbook's standard model:

- Branches named `<type>/<id>-<short-title>`, for example `feat/S6.1.2.1-krell`.
- Pull requests with the review checklist and the gate as a CI job.
- Protect `main`. Squash-merge. Tag releases `v<major>.<minor>.<patch>` to match `firmware.json`.
