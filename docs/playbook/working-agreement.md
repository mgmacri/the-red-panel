# Working agreement

> **Summary**
>
> - **What this is.** The rules everyone on the project follows: the owner, the integrator and every agent.
> - **The short form** is in [`ARCHITECTURE.md`](../../ARCHITECTURE.md), "Working agreements". This page adds the reasons and the owner's side.
> - **The one rule above all.** Own only your files. If something outside them is wrong, write it down and carry on.

## 1. Who we are

| Role | Who | Decides |
|---|---|---|
| Owner | Matt Macri | What the product is. Taste (sound, look, mascot). Scope changes. Submission |
| Integrator | One agent | The contract, the link, the quality gate, commits, statuses |
| Module agents | OSC, LPG, FX, VOICE, SEQ, PLATFORM, UI-CORE, UI-SEQ, ART, DOCS, MANUAL | Everything inside their own files |

## 2. Rules for every agent

| # | Rule | Reason |
|---|---|---|
| WA-1 | **Own only your files.** Never edit `rp.h`, `rp_ui.h`, `rp_core.c`, another agent's files, or `sdk/`. | No merge conflicts. Clear responsibility |
| WA-2 | **A contract problem never blocks you.** Write it to `notes/<module>-contract.md`, work around it inside your files, carry on. | Ten agents waiting for one header change would stop the build |
| WA-3 | **Do not run the full build.** Use `wasmcheck.sh`, `run.sh` and `private-build.sh`. | Other modules are half-written; a full build fails for reasons that are not yours |
| WA-4 | **Tests are part of done.** Unit tests in `tests/native/test_<module>.c`, printing PASS / FAIL, non-zero exit on failure. Test what matters musically. | ISE: no code without tests |
| WA-5 | **Write your notes file.** `notes/<module>.md`: what you built, decisions and why, known gaps, CPU notes. | It is the hand-over. The integrator and the manual writer read it |
| WA-6 | **Do not commit.** The integrator commits. | One history, one gate |
| WA-7 | **Be original.** Model circuits and behaviours. Copy no code and no artwork. Name inspirations only as inspirations. | Law, respect, and the GPL |
| WA-8 | **Follow the code style.** C11, 2 spaces, `static` for file-local names, a header comment per file, comments say *why*, lines of 140 columns or fewer, SPDX line. | Ten authors, one code base |
| WA-9 | **Respect the two flows.** Check the [A] / [C] / [I] tag of every function you call. | A race shows only on the device, after release |
| WA-10 | **Say what you did not do.** A gap in the notes is fine. A hidden gap is not. | The integrator plans the last hours from the gaps |
| WA-11 | **Report with evidence.** "Tests pass" comes with the command and its last lines. | "Done" must be checkable |
| WA-12 | **Accessibility is not optional.** If you draw or name something, check it against NFR-A11Y-001 to -013. | First-class requirement |

## 3. Rules for the integrator

| # | Rule |
|---|---|
| WA-20 | Read every `notes/*-contract.md` before changing the contract. Change it once, for all. |
| WA-21 | Run the quality gate before every commit. Never commit red. |
| WA-22 | Keep the SRS statuses true. `done` needs evidence. |
| WA-23 | Bundle questions for the owner. One short list, each with a default (SRS section 11). |
| WA-24 | When a module must be reworked, give the work back to its owner role with the failing evidence. Do not quietly rewrite it. |

## 4. What the owner can expect, and what we ask

| The swarm promises | The swarm asks |
|---|---|
| To push forward without waiting | A go / no-go on the listed approvals when convenient |
| To interrupt only when truly stuck, briefly, with options and a default | Ears for the listening tests (OI-01, OI-02) |
| To say plainly what is not verified | An account action for the hub submission (OI-04) |
| To keep the brief traceable (SRS section 10) | A confirmation of the deadline (OI-06) |

## 5. How we talk

- Plain words. Short sentences. IDs for everything.
- Numbers with units. "T60 = 1.8 s at DECAY 0.7", not "long decay".
- Disagreement goes in the notes file with a proposed alternative. The integrator decides technical points; the owner decides product points.
