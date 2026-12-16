# ADR 0012 – Self-describing, versioned project files, one per pattern

> **Summary.** The project is stored as a head file plus one file per used pattern. Each file has a magic number, a version, its dimensions and a CRC. Loading tolerates fewer or more parameters and falls back to factory content on any error.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | PLATFORM; Integrator |
| Relates to | `rp_store.c`; `notes/platform.md`; S5.1.2.1; REQ-PLATFORM-014; R-09; ADR 0002 |

## Context

The project is large (64 patterns with kits). The contract will grow: parameters are append-only (ADR 0002). Storage must never run in the audio flow and must not make a draw call long. A corrupt or foreign file must not crash or poison the instrument.

## Decision

We will store `rp/head.bin` and `rp/p<NN>.bin` for each used pattern. Each is framed: magic `RPNL`, version, kind, payload length, CRC32. The payload is written field by field with its dimensions first (parameter count, steps, lanes, effect count). A file with fewer parameters gets defaults for the rest; one with more is read and the extras are skipped. A pattern is parsed into a scratch copy and copied into `RP` only if the whole file is good. Values are clamped. Autosave runs 3 s after the last edit, at most one write per draw, and skips files whose stored bytes are already equal.

## Consequences

| Good | Bad or costly |
|---|---|
| Adding parameters does not break old projects | More code than dumping the struct |
| One bad file loses one pattern, not the project | 64 files to manage; stale ones are removed only by a full save |
| Small, spread writes keep draw time low | Worst case (64 new patterns, nothing stored) is still 64 writes in one call |
| Fuzzed: 1000 corrupt cases load safely | No migration code yet: a layout change the dimensions cannot express needs version 2 |

## Alternatives considered

| Alternative | Why not |
|---|---|
| One binary dump of `RP` | Any struct change breaks every saved project; one bad byte loses everything; one long write |
| A text format | No parser available without libc; larger and slower |
