# ADR 0009 – Native unit tests with the SDK's own maths, plus scripted wasm tests

> **Summary.** Modules are unit-tested natively on the host with sanitizers, linked against the SDK's own `vd_*` maths. The linked firmware is tested with scripted `wasmtest` performances and `vibe-check`.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator |
| Relates to | `tests/native/run.sh`, `mkshim.sh`, `wasmcheck.sh`; `tools/test.sh`; `playbook/test-strategy.md`; REQ-QA-002 |

## Context

The target is freestanding WebAssembly with no libc: a test cannot print, measure or use `<math.h>` there. DSP must be judged by numbers (decay times, spectra, timing), which needs analysis code. The SDK's fast maths (`vd_sin`, `vd_exp2`, `vd_tanh` ...) are approximations: a test with the host's `libm` would measure a different instrument. ASan and UBSan exist natively, not on the target.

## Decision

We will test at two levels. **Native:** each module compiles on the host with clang (or gcc), ASan and UBSan, linked with `vd_native.c`, which is extracted from the SDK's source so the maths is identical. Tests may use `<math.h>` and `<stdio.h>` for analysis only. **Target:** `wasmcheck.sh` compiles each file for wasm and rejects libc / libm symbols; the linked firmware runs scripted performances (WAV + PNG) and `vibe-check`. `tools/test.sh` runs everything.

## Consequences

| Good | Bad or costly |
|---|---|
| Fast inner loop per agent, independent of other modules | Two builds of the same code (host and wasm) can differ in float behaviour (`-ffast-math` on the target) |
| Memory and undefined-behaviour errors are caught | The shim is extracted with `awk` between section comments of the SDK source: fragile (EF-02) |
| Same maths as the device | `main.c`, the DAW layer and the UI have no native tests; scripts and `vibe-check` cover them |
| End-to-end evidence (sound, screenshots) without a DAW | `wasmtest` renders fixed blocks of 128: block-size effects are tested natively only (EF-04) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Test only in wasm through `wasmtest` | No sanitizers, no analysis code, slow feedback, needs the whole firmware |
| Native tests with host `libm` instead of `vd_*` | Would not measure what ships |
| No unit tests; rely on `vibe-check` | It checks rules, not musical behaviour |
