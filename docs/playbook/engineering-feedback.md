# Engineering feedback

> **Summary**
>
> - **What this is.** Feedback for the maintainers of the VIBE FM SDK, gathered while building THE RED PANEL. The ISE playbook asks teams to collect such feedback and hand it on.
> - **Tone.** The SDK is good and well documented; we built a full instrument on it in hours. These are the places where we lost time or had to guess.
> - **Shape.** Each item: what we saw, the effect, a suggestion. Items are sorted by how much they would help.
> - **Sources.** `ARCHITECTURE.md`, `notes/*.md` and `notes/*-contract.md`. The integrator adds items as more notes arrive.
> - **State.** Section 2.1 marks which of our own items are resolved (16 Dec 2026). Items for the SDK maintainers are EF-01 to EF-21, EF-50 and EF-52. The owner decides which to file as issues.

## 1. For the SDK maintainers

| ID | Area | What we saw | Effect on us | Suggestion | Size |
|---|---|---|---|---|---|
| EF-01 | Docs | `AGENTS.md` says the host calls all four callbacks "from one thread, one after the other – no locks, no atomics needed". Hard rule 7 in the same file says two flows are a must and data sharing has rules | An AI assistant can read the first line and write unsafe code | Remove or rewrite the first sentence; put the two-flow rules next to "The shape of a firmware" | Small |
| EF-02 | Testing | There is no supported way to run a firmware's DSP natively. We extract the "sound maths" from `vibe_sdk.c` with `awk` between two section comments (`tests/native/mkshim.sh`) | Works, but breaks if a comment changes | Ship the `vd_*` maths as its own file, or a documented host build target, so unit tests use the device's maths by design | Medium |
| EF-03 | Maths | `vd_sin` is a parabolic approximation (about 0.1 % distortion). The header says only "phase in turns" | A harmonic oscillator needs pure sines; we build our own table. Others will be surprised by the extra harmonics | State the accuracy in `vibe_dsp.h`; offer `vd_sin_hq` or a shared table | Small |
| EF-04 | Testing | `wasmtest` always renders blocks of 128 frames. `vibe-check` ends with "block sizes and sample rates to follow" | A sequencer's block-boundary logic cannot be tested end to end; we cover it in native tests only | Add `"block": n` or `"blocks": "random"` to the script, and a block-size sweep to `vibe-check` | Small |
| EF-05 | Performance | No device CPU budget exists. `vibe-check` reports a percentage of a block in Node on the build machine | We cannot say objectively whether 8 voices fit the Cortex-A53 | Publish a reference ratio (Node on x86 to AOT on the A53), or a budget in instructions | Medium |
| EF-06 | Platform | `-ffast-math` (the SDK's build flags) folds `x != x` away. A NaN guard must test the bits | A naive NaN net silently does nothing (`notes/platform.md`) | Provide `vd_isfinite()` and mention the trap in "Common mistakes" | Small |
| EF-07 | Notes | With plain `vibe_notes(VIBE_NOTES)`, the SDK shifts its own octave on OCT -/+. A firmware that also handles OCT counts every press twice. `VIBE_NOTES_OWN_OCTAVE` solves it | Found by reading the header, not `AGENTS.md` | Mention `VIBE_NOTES_OWN_OCTAVE` next to `vibe_notes` in `AGENTS.md` | Small |
| EF-08 | libc | `memset`, `memcpy`, `strlen` and others are provided, but no header declares them. We declare them by hand in `rp.h` | Easy to get a prototype wrong | Ship a small `vibe_libc.h` | Small |
| EF-09 | Build | `tools/build.sh` builds a folder inside the SDK tree whose name is the firmware id. To build from our own repository we link the folder into a temporary directory; for private subsets we add a `freestanding/` include folder | Fragile scripts (`tools/build.sh`, `tools/private-build.sh`) | Accept an absolute path, an `--id`, an include path and an output directory | Small |
| EF-10 | Checks | `vibe-check` on a build without a manifest beside it fails with "firmware.json not found". The `--manifest` option exists but one agent did not find it | Lost time | Print the hint "use --manifest <file>" in that error | Small |
| EF-11 | Accessibility | `UI-GUIDE.md` covers FOCUS and play without pads, which is excellent. It says nothing on contrast, colour-only meaning, flash rate or text size | Each firmware must invent its own rules (ours: SRS NFR-A11Y-001 to -013) | Add a short accessibility section; let `vibe-check` hint on low-contrast text and fast full-screen changes | Medium |
| EF-12 | FOCUS | The example in `AGENTS.md` says `VF_ON_HOLD` means "ENTER held 0.6 s". The VIBE Box has no ENTER. Only the header (`vibe_gfx.h`) says that holding DATA pressed works too | An agent wrote "ENTER held" into our UI comments; we had to read the SDK source to be sure the Box can enter FOCUS | Say "ENTER **or DATA** held" in `AGENTS.md` and `HARDWARE.md` | Small |
| EF-13 | Parameters | The host accepts 256 parameters. An 8-track firmware reaches that quickly (we keep 26 per track) | Found by experiment | Document the limit; warn in `vibe-check` | Small |
| EF-14 | Editor | An Editor card without parameters fails `vibe-check` | Found by experiment | Document it, or make it a hint | Small |
| EF-15 | Graphics | A thick `vg_line` walks a box three stroke widths wide with a square root per pixel (`notes/art.md`) | The mascot avoids thick lines to stay near 0.2 ms | Document relative costs of the `vg_*` calls; a cheaper thick line | Medium |
| EF-16 | Testing | `wasmtest` scripts are arrays of numbers (`[16, 0, 1, 25900]`) and have no assertions. We added our own `"expect"` block, checked by `tools/test.sh` | Scripts are hard to read and review | Named events (`{"touch": [300, 50]}`, `{"button": "K6"}`) and built-in expectations (`min_rms`, `no_nan`, `peak`) | Medium |
| EF-17 | Checks | The tab-row touch hint counts 7 of 8 places when the eighth is the tab already open | Looks like a defect; is not | Count "already open" as answering | Small |
| EF-18 | Docs | The SDK README says the challenge runs "by 15 December"; the owner's information is 18 December | Deadline doubt (OI-06) | Keep one dated source for the challenge | Small |
| EF-20 | Graphics | `vg_controls` (the HOME overview) cuts the "what" text at about 22 characters once there are 12 or more rows (`notes/ui-seq-contract.md`) | Help texts must be kept to 11 rows per page | Document the limits; wrap or page long lists | Small |
| EF-21 | Hardware | `UI-GUIDE.md` asks that everything works without pads and keys. It does not list **ENTER** among the controls the Box lacks; that is only in `HARDWARE.md` | One of our pages put an essential latch on ENTER (SRS OI-19) | Add "no ENTER, no MENU keys" to the UI guide's rule 7; let `vibe-check` run a "Box profile" pass | Small |
| EF-19 | Docs | The two-flow rules are clear for values and rings. There is no worked example for *reading a large structure that the other flow edits* (a pattern being edited while it plays) | We rely on fields of 32 bits or less and tolerate mixed reads | Add that case to "Two flows", with the recommended pattern | Small |

## 2. For our own tooling and contract

These are not SDK issues. They are recorded here so that they are not lost.

| ID | What we saw | Action | Owner |
|---|---|---|---|
| EF-30 | On the build host, clang's ASan runtime is missing, so `tests/native/run.sh` could not link for at least one agent; that agent fell back to gcc (`notes/art.md`). `run.sh` was later changed | Confirm `run.sh` works for every module on the build host and in CI | Integrator |
| EF-31 | Shared UI helpers (`rpui_ms`, `rpui_blink`, `rpui_steps`, `rpui_trig`, `rpui_fill`, `rpui_mute_toggle`, `rpui_app`) are exported by `rp_ui.c` but not declared in `rp_ui.h`; pages declare them locally | Add them to `rp_ui.h` | Integrator |
| EF-32 | The contract does not say how `rp_seq_run` and `rp_keys_run` keep time; `main.c` depends on a nested loop and on `rp_voice_frames()`, which is not in `rp.h` | Document it in `rp.h` (ADR 0013) | Integrator |
| EF-33 | There is no audio-flow reset for the effects; `main.c` calls the [I] init functions from the audio flow as a last resort | Add `rp_spring_reset()` / `rp_comp_reset()` [A] | Integrator, FX |
| EF-34 | `rp.h` says 36 A:B conditions; the enum gives 35 | Correct the comment | Integrator |
| EF-35 | `rp_ui.h` does not define the mascot's box; `ARCHITECTURE.md` names `rp_mascot.h`, the file is `rp_mascot.c` | Document the box; fix the file name | Integrator |
| EF-36 | Tests and stubs landed in several folders (`tests/native`, `tests/stubs`, `tests/stubs_ui`, `tests/stubs_art`) | Agree one layout; make `tools/test.sh` find all | Integrator |
| EF-37 | The contract has no place for an accessibility preference (reduced motion, OI-07) | Add a small `prefs` field to `rp_project` (append-only) | Integrator |
| EF-38 | `ST` does not carry the SVS stage; the SVS page infers the lamp from the output value | Add `int32_t svs_stage[RP_TRACKS]` to `ST` | Integrator, VOICE |
| EF-39 | `rp_retrig_name()` (in `rp_seq.c`) and `rp_voice_frames()`, `rp_param_format_snd()` (in VOICE's `rp_map.h`) are used across modules but are not in `rp.h` | Move the declarations into `rp.h` | Integrator |
| EF-40 | `rp_param_format()` cannot know the unit of MOD RATE and PULSE RATE (Hz, ratio or division depends on another parameter). Two UI call sites still use it | Call `rp_param_format_snd()` at those sites | UI-CORE, UI-SEQ |
| EF-41 | The master level's law (gain = knob squared) lives in `main.c`; its label lives in `rp_fx_params.c` | One `rp_master_gain(norm)` in `rp.h` | Integrator |
| EF-42 | `rp_edit_dirty` is one flag that storage clears when it *sees* it, not when the save is done; `rp_edit_touch()` marks the open pattern used even for mutes, effects and tempo | Split into project-level and pattern-level touch | Integrator, SEQ |
| EF-43 | OCT -/+ is handled in both `rp_ui.c` and `main.c`; only the first is reached | Remove one | Integrator |
| EF-44 | An essential gesture (the step latch for parameter locks) is on ENTER only; the VIBE Box has no ENTER (SRS OI-19) | Add a second control | UI-SEQ |

### 2.1 Where the items stand (16 Dec 2026)

Checked against `rp.h`, `rp_ui.h`, `main.c` and `notes/integration.md`.

| ID | State | Evidence |
|---|---|---|
| EF-30 | Resolved | `tests/native/run.sh` builds all 14 tests under ASan / UBSan on the build host |
| EF-31 | Resolved | `rpui_ms`, `rpui_blink` and the other helpers are declared in `rp_ui.h` |
| EF-32 | Resolved | `rp.h` says `rp_keys_run` keeps time on `rp_voice_frames()` (ADR 0013, accepted) |
| EF-33 | **Open** | No `rp_spring_reset` / `rp_comp_reset` yet (SRS OI-21, review finding A11) |
| EF-34 | Resolved | `rp.h` says 35 (`notes/integration.md`) |
| EF-35 | Resolved | Mascot box documented; file name fixed (`notes/integration.md`) |
| EF-36 | Resolved | `tools/test.sh` finds `tests/native/test_*.c` and `tests/stubs_*/test_*.c` |
| EF-37 | Resolved | `RP.keys.motion` (MOTION FULL / CALM, ADR 0018) and `RP.keys.midi_mode` |
| EF-38 | Resolved | `ST.svs_stage` exists |
| EF-39 | Resolved | The cross-module functions are in `rp.h` |
| EF-40 | Resolved | UI call sites use `rp_param_format_snd` |
| EF-41 | **Open** | The master level law is still in `main.c`; no `rp_master_gain` in `rp.h` |
| EF-42 | Resolved | `rp_edit_touch_global` and `rp_edit_dirty` as a count (`notes/integration.md`) |
| EF-43 | Kept on purpose | `main.c` keeps an OCT -/+ fallback "for a UI that leaves OCT -/+ alone" |
| EF-44 | Resolved | F1 LOCK latch (SRS OI-19 closed) |

### 2.2 New items from the build

| ID | What we saw | Action | Owner |
|---|---|---|---|
| EF-45 | Track parameters from the DAW address the **open** pattern's kit, not the playing pattern's (`notes/platform.md` item 11; review finding A10) | Decide, then change `rp_daw.c` and `rp.h` (SRS OI-20) | Owner, integrator |
| EF-46 | `rp_keys_cfg` has **no reserve byte left**: `midi_mode` took byte 10, `motion` the 12th. The head file's trailing view block is length-prefixed so the format version stays 1 | The next keys field needs a format version bump and a migration test | Integrator |
| EF-47 | `ui-seq-contract.md` items 3 and 4: `rp_edit_step_toggle` wipes a step including its locks; what `rp_edit_song_insert(row)` puts in the new row is not in `rp.h` | Write both into `rp.h` | Integrator, SEQ |
| EF-48 | UNDO writes `RP.pat` and `RP.song` from the UI flow without `bulk_begin` / `bulk_end` | Add `rp_edit_restore_*` (SRS OI-23) | SEQ |
| EF-49 | The flash-rate check is outside `tools/test.sh` and `ci.yml` | Add it (T0.3.3.1.f) | PLATFORM |
| EF-50 | **For the SDK:** an agent cannot hear. We wrote our own offline renderer and analyser (`tools/render/`: levels, centroid, DC, gain reduction, spectrum) to design sounds by number | Ship a small analyser beside `wasmtest` (RMS, peak, centroid, DC per WAV), so that every firmware can state its sound in numbers | SDK maintainers |
| EF-51 | **For the owner:** the LPG reference (a YouTube video) was blocked in the build sandbox, so the central claim of brief line B03 rests on measurement (SRS OI-01) | Put any reference media into the repository as a file before the build starts | Owner |
| EF-52 | **For the SDK:** `vibe-check` reports CPU only as a percentage of a block on the build machine (Node / V8): mean 2.9 - 3.1 %, 99.9th percentile 5.9 - 10.7 %. We still cannot say what that means on the Cortex-A53 (EF-05) | A published ratio; or a `--device-estimate` mode | SDK maintainers |

## 3. What worked well (also worth telling the maintainers)

| What | Why it helped |
|---|---|
| `AGENTS.md` | One file was enough for ten agents to write compliant code |
| `vibe-check` | A clear, automatic definition of "acceptable". It caught nothing late because the rules were known early |
| `wasmtest` | Sound and screenshots without a browser made agent-driven UI work possible |
| The house layout and FOCUS | Accessibility and touch came almost for free |
| The header comments in `vibe.h` | "The header wins" is a good rule; the headers were reliable |
