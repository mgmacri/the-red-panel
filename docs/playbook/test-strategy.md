# Test strategy

> **Summary**
>
> - **What this is.** How THE RED PANEL is tested, from one function to the owner's ears.
> - **Five levels.** Unit > module integration > scripted end-to-end > compliance > listening.
> - **The principle.** Test what matters musically, with numbers. Test with the device's own maths. Find problems at the lowest level that can show them.
> - **The gate.** Section 4 lists what runs before every commit.

## 1. The levels

```
 5  LISTENING TESTS          the owner's ears            few, slow, decide taste
 4  COMPLIANCE               vibe-check                  one run per build
 3  SCRIPTED END-TO-END      wasmtest: WAV + PNG         one script per play path
 2  MODULE INTEGRATION       native, real modules + stubs
 1  UNIT                     native, one module          many, fast, decide numbers
```

| Level | Tool | What it proves | Who writes | Who runs | Where |
|---|---|---|---|---|---|
| 1 Unit | `tests/native/run.sh` (clang, ASan, UBSan, SDK maths) | One module meets its numbers | The module's agent | The agent; the gate | `tests/native/test_<module>.c` |
| 2 Module integration | Same tool, several real modules, stubs for the rest | Modules agree on the contract's meaning | The agent that calls the other module | The agent; the gate | `tests/native/`, stubs in `stub_<module>_for_<you>.c` |
| 3 Scripted end-to-end | `node sdk/tools/wasmtest.mjs` on the linked `.wasm` | The whole firmware plays, draws and saves | Integrator | Integrator; the gate | `tests/scripts/*.json` |
| 4 Compliance | `node sdk/tools/vibe-check.mjs` | The platform's rules: format, no crash, no NaN, real time, storage, HOME, touch, two flows | (the SDK) | Integrator; the gate | – |
| 5 Listening | A person, headphones, the A/B WAVs | Taste and the unreachable reference | Integrator prepares | Owner | SRS OI-01, OI-02 |

Compile-only checks sit under level 1: `tests/native/wasmcheck.sh` builds each file for the real target and fails on warnings we treat as errors and on libc / libm symbols.

## 2. What each module must test (level 1)

Numbers without † are from the contract or the brief. The full criteria are in the SRS stories named.

| Module | Must test | Story |
|---|---|---|
| Oscillator | Each slider gives its harmonic; scan centre / width / tilt; pitch at three sample rates; no partial above Nyquist; FM = AM = 0 is neutral; folder adds nothing at 0 and gets brighter with depth within a tolerance (ADR 0016); wood transparent at 0; random parameters give no NaN | S1.1.1.1 to S1.3.2.1 |
| Low pass gate | Closed at or below -70 dB; strike reaches 90 % within 5 ms; T60 rises with DECAY; tail darkens in COMBO and LOWPASS and least in GATE (centroid falls 6.7 / 8.8 / 1.6); stable at full resonance; glow in 0..1 | S1.4.1.1 to S1.4.2.1 |
| Modulation sources | Envelope times at the range ends and in each mode; pulser period at 120 BPM; random range and rate; SVS stage order | S1.5.1.1 to S1.5.4.1 |
| Voice and matrix | 8 tracks render; locks apply and clear; every route works; an OFF route adds exactly 0; ENV reaches the gate only when routed; no click on note change | S1.6.1.1, S1.6.1.2, S2.1.1.1, S2.1.1.2 |
| Keyboard | Arpeggiator order and timing; hold; no hanging notes | S2.2.1.1, S2.2.2.1 |
| Sequencer | Every trig within +/-1 sample at three sample rates and random block sizes; no drift; every condition; micro timing; retrigs; polymeter; cue; song rows | S3.1.1.1 to S3.3.1.1 |
| Editing | Lock lanes fill and free; copy / paste round-trip; record quantising | S3.1.2.2, S3.4.4.1, S3.2.3.1 |
| Spring | RT60 from about 0.5 s to about 6 s with DECAY; silence in, silence out; stable at full drive | S4.1.1.1 |
| Levelling amplifier | Ratio about 3 : 1 in COMPRESS, higher in LIMIT; attack; two-stage release; click-free bypass; meter matches | S4.2.1.1, S4.2.2.1 |
| Storage | Save then load is byte-identical; corrupt and short files fall back | S5.1.2.1 |
| Parameters | Unique ids; abbreviations of 7 characters or fewer; formatted text of 11 characters or fewer | S1.6.2.1 |
| Core | Command ring: order, full, empty, wrap (**no stand-alone test yet**; `test_main` `t_stalled_ring` covers the stall and the critical commands, S0.2.3.2) | S0.2.3.1 |

How to write a DSP unit test here:

1. Render with the real module at 44.1 kHz, 48 kHz and 96 kHz.
2. Measure with plain C in the test (`<math.h>` is allowed **in tests only**): a single-bin DFT (Goertzel) for a harmonic level, an RMS window for a decay time, a peak search for timing.
3. Compare with a tolerance. Print `PASS name` or `FAIL name got=... want=...`.
4. Return non-zero if anything failed.
5. Always add one "abuse" test: random parameters, extreme values, silence, full-scale input. Assert no NaN and a bounded output.

## 3. Scripts (level 3)

Any `tests/scripts/<name>.json` is run by `tools/test.sh`. Always checked: no crash, no NaN, peak at most 1.0. A script may add an `"expect"` block (`min_rms`, named `shots`, `distinct_shots`).

Scripts that exist (16 Dec 2026; all ten pass in the gate):

| Script | Performs | Written by | Covers |
|---|---|---|---|
| `boot.json` | Start; first sound | PLATFORM | NFR-USE-001 |
| `play.json` | Notes and transport | PLATFORM | S5.1.1.1; S4.3.1.1 |
| `tour.json` | Every page | PLATFORM | NFR-A11Y-006 |
| `torture.json` | Dense random events, fixed seed | PLATFORM | NFR-RT-001; S4.3.2.1 (peak 0.996) |
| `ui-tour.json` | 30 screenshots: pages, tabs, HOME, locks, FOCUS, toast, cue, mute, record | UI-CORE | M2; NFR-A11Y-004, -008 |
| `uiseq-tour.json` | SEQ and MATRIX pages | UI-SEQ | M3; S2.1.2.1 |
| `nopads.json` | Device with no pads and no keys: step, route and mute with encoders and buttons, SURE? / UNDO, SHIFT latch, touch keyboard, FOCUS walk | UI-CORE, integrator | NFR-A11Y-005, -011, -012 |
| `box-locks.json` | Parameter locks on the VIBE Box with the F1 LOCK latch | UI-SEQ | S3.4.3.1 (closes OI-19) |
| `art-sheet.json`, `art-bench.json` | Mascot sheets; drawing cost | ART | S2.4.1.1 |

Scripts that were planned and not written: `store.json` (covered by the `vibe-check` restart with 34 files and by `test_store`), `daw.json` (deferred, T3.1.1.2.c), `stress.json` (deferred, T5.2.2.1.a), `loud.json` (`torture.json` stands in), `lpg-ab.json` (open: T1.4.3.1.b, OI-01).

Screenshots are inspected by the integrator against the accessibility checks (greyscale, contrast, layout). This is `inspection`, not an automatic pixel comparison.

## 4. What the gate and CI run

One script runs everything: **`sh tools/test.sh`** (written by PLATFORM). It exits non-zero if anything fails. On 16 Dec 2026 it ran **26 checks and all passed** (logs in `build/test-logs/`).

| Step | What `tools/test.sh` does | Pass means | Count on 16 Dec |
|---|---|---|---|
| G1 | Native unit tests, each built with ASan and UBSan (`tests/native/run.sh`): every `tests/native/test_*.c` **and** every `tests/stubs_*/test_*.c` (UI-SEQ's page test, ART's mascot test) | Every test prints PASS, exit code 0 | 14 tests |
| G2 | Warning check of every firmware file for the real target (`wasmcheck.sh`) | No warning, no libc / libm symbol | 1 check, 21 files |
| G3 | `tools/build.sh check`: full build, then `vibe-check` | `build/red-panel.wasm` and `.zip` exist; last line `PASSED` | 1 check |
| G4 | Every `tests/scripts/*.json` with `wasmtest` | No crash, no NaN, peak at most 1.0, each `"expect"` met | 10 scripts |
| G5 (separate) | **`sh tests/a11y/flash-check.sh`**: a model check (12 hostile inputs at 4 frame rates) and screenshot measurement of the mascot and lamp in MOTION FULL and CALM | At most 2 bright-dark cycles in any second in FULL; at most 1 in the run in CALM | PASSED |
| G6 (release, by hand) | The text scan for names; the accessibility audit; `draw_max_ms` at most 5 ms † | See DoD-R | Draw max 2.7 - 4.8 ms (highest: `torture.json`) |

Modes: `--native` runs G1 only. `--skeleton` runs all steps against PLATFORM's skeleton firmware with stubs, for when the real modules do not link yet. `--gen-torture [seed]` rewrites `torture.json`. A new native test needs no registration: `tools/test.sh` reads the command from the test's header comment.

**Gap.** G5 (the flash check) is **not part of `tools/test.sh` and not part of `ci.yml`**. It is run by hand (T0.3.3.1.f).

| Where it runs | When | State |
|---|---|---|
| Locally, by the integrator | Before every commit (WA-21) | In use. Commit messages do not yet record the result (T0.3.3.1.e) |
| GitHub Actions, `.github/workflows/ci.yml` | On push, pull request and by hand. It clones the SDK at the pinned commit `bf4b58f`, installs Zig 0.13.0 (pip wheel) and Node 22, runs `tools/test.sh`, then uploads the firmware | Written; **has never run**: the repository is not on GitHub (OI-16) |

Agents do not run the full gate (WA-3). They run G1 and G2 for their own files, and private builds. **What went wrong in practice:** shared test files (`test_voice.c`, `test_factory.c`) were edited by two agents at once, and tests written against a module that was still moving went red (R-12, R-13). Change a module and its test in the same wave.

## 5. What we do not test, and the risk

| Not tested | Why | Risk and cover |
|---|---|---|
| The real hardware | None available | CPU and multi-core behaviour unverified (OI-10). Cover: wide CPU margin, strict two-flow rules |
| A real DAW | Not in the build environment | Cover: `wasmtest` `daw` section; `vibe-check` |
| The reference recording | Not reachable | Cover: objective proxies + the owner's listening test (OI-01) |
| Pixel-exact screens | No time for a comparison tool | Cover: inspection of screenshots |
| Varying host block sizes end-to-end | `wasmtest` uses a fixed block of 128 (EF-04) | Cover: unit tests drive `rp_seq_run` and the chunk loop with random block sizes; `vibe-check` stage 1 does not yet check block sizes and sample rates ("to follow") |
| How anything sounds | Nobody listened during the build | The sound design is measured, not heard (R-14, OI-01, OI-02, OI-18, OI-22). The 13-point checklist in `notes/sound-qa.md` is the listening test |
