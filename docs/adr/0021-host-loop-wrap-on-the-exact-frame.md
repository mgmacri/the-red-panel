# ADR 0021 – The sequencer wraps on the exact frame when the host loops

> **Summary.** When the host transport loops, the sequencer wraps at the exact frame of the loop point, for any block size, and runs no tick at or past the loop end.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | SEQ |
| Relates to | `rp_seq.c` `loop_wrap`; `notes/seq.md`; S3.1.1.3; REQ-SEQ-022; `test_seq` `t_host_loop` |

## Context

The sequencer locks to the host's beat once per audio call. A host loop jumps the beat back inside a block. Handling it at block edges gives a click or a double step; the host's block size is not ours to choose (CON-004).

## Decision

The sequencer finds the loop point inside the block, wraps there, and starts the next tick on the exact frame of the loop start. No tick at or past the loop end runs. The result does not depend on the block size.

## Consequences

| Good | Bad or costly |
|---|---|
| A looped region stays in time at any block size | More code in the audio path |
| Tested with random block sizes (`t_host_loop`) | Only the stubbed transport is tested; no `daw.json` wasmtest (T3.1.1.2.c deferred) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Wrap at block edges | Audible slips |
| Ignore loops and free-run | The sequence drifts against the DAW |
