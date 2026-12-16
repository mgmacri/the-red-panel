# Definition of ready

> **Summary**
>
> - **What this is.** The checklist a story or task must pass **before** an agent starts it.
> - **Why it matters more with agents.** A person can ask a question in a meeting. An agent starts at once with what it is given. If the task is not ready, the agent guesses.
> - **The rule.** If any "must" box is empty, the integrator fixes the brief or the contract first.

## 1. A story is ready when

| # | Check | Must? |
|---|---|---|
| DoR-1 | It has an ID and a title in the SRS | Must |
| DoR-2 | It is written as "As a ..., I want ..., so that ..." | Must |
| DoR-3 | Its acceptance criteria are Given / When / Then and can be tested | Must |
| DoR-4 | Numbers in the criteria come from the contract or the brief, or are marked † as targets | Must |
| DoR-5 | It has all six facets (domain, type, priority, risk, verification, status) | Must |
| DoR-6 | It names at least one requirement ID | Must |
| DoR-7 | It fits one owner role for its main work | Should |
| DoR-8 | Its accessibility impact is stated if it draws, names or lights anything | Must |

## 2. A task is ready when

| # | Check | Must? |
|---|---|---|
| DoR-10 | **The contract covers it.** Every type and function it needs is declared in `rp.h` or `rp_ui.h` | Must |
| DoR-11 | **The files are owned.** The task names files that belong to exactly one role | Must |
| DoR-12 | It is half a day of work or less | Must |
| DoR-13 | It can be verified alone: by a unit test with stubs, a private build, or inspection | Must |
| DoR-14 | Its inputs exist: the documents to read first are named | Must |
| DoR-15 | Dependencies on other modules can be stubbed | Must |
| DoR-16 | The "done" evidence is named: which test, which script, which note | Should |

## 3. An agent brief is ready when

A brief is the message that starts an agent. It is the unit of planning in a swarm.

| # | The brief says | Example |
|---|---|---|
| DoR-20 | Who you are and what you own | "You are the LPG agent. You own `rp_lpg.c` and `tests/native/test_lpg.c`." |
| DoR-21 | What to read first | "`ARCHITECTURE.md`, `rp.h`." |
| DoR-22 | What to build, as behaviour | "A vactrol low pass gate: fast attack, slow decay ..." |
| DoR-23 | What to test, with numbers | "Closed at or below -70 dB. 90 % within 5 ms. T60 rises with DECAY." |
| DoR-24 | What not to touch | "Never edit `rp.h`." |
| DoR-25 | What to hand back | "`notes/lpg.md`; a final message of 200 words or fewer." |

## 4. Not ready? What to do

| Situation | Action |
|---|---|
| The contract lacks something | The integrator extends the contract before handing out the task |
| The story needs the owner's taste | Mark the verification as `listening test` or `demo`, add an open issue with a default, and start anyway |
| The task is too big | Split it until each part is half a day or less |
| Two roles need the same file | Change the ownership or move the code. Never share a file |
