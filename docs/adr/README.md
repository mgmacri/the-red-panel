# Architecture decision records

> **Summary**
>
> - **What this is.** The list of design decisions for THE RED PANEL. Each record is one short page: context, decision, consequences, alternatives.
> - **Why.** So that nobody has to guess why the contract (`rp.h`, `rp_ui.h`) is the way it is.
> - **How to add one.** Copy [`0000-template.md`](0000-template.md). Rules are in [`../playbook/design-review.md`](../playbook/design-review.md).
> - **Size.** 28 records (0001 to 0028). 0016 to 0021 were written on 16 Dec 2026 for decisions made during the build; 0022 to 0026 on 17 Dec 2026; 0027 on 18 Dec 2026; 0028 on 19 Dec 2026.
> - **Status words.** `accepted` = in force. `proposed` = written down, waiting for the integrator or the owner. `superseded` = replaced by a later record.

| ADR | Decision | Status |
|---|---|---|
| [0001](0001-eight-monophonic-tracks.md) | Eight monophonic tracks | accepted |
| [0002](0002-normalised-parameters-descriptor-table.md) | Normalised 0..1 parameters with one descriptor table | accepted |
| [0003](0003-two-flow-model.md) | Two-flow model: RP is control-written, ST is audio-written, requests use a command ring | accepted |
| [0004](0004-kit-lives-in-the-pattern.md) | The kit lives in the pattern | accepted |
| [0005](0005-envelope-reaches-gate-through-matrix.md) | The envelope reaches the gate only through the matrix | accepted |
| [0006](0006-8x8-matrix-4x4-pad-window.md) | An 8 × 8 matrix with a 4 × 4 pad window | accepted |
| [0007](0007-exactly-two-effects.md) | Exactly two effects | accepted |
| [0008](0008-contract-first-swarm-with-file-ownership.md) | Contract-first swarm development with file ownership | accepted |
| [0009](0009-native-unit-tests-and-scripted-wasm-tests.md) | Native unit tests with the SDK's own maths, plus scripted wasm tests | accepted |
| [0010](0010-gpl-3-firmware-apache-2-sdk.md) | GPL-3.0-or-later firmware against an Apache-2.0 SDK | accepted |
| [0011](0011-chunked-audio-32-frames-as-control-rate.md) | Chunked audio at 32 frames or fewer as the control rate | accepted |
| [0012](0012-self-describing-versioned-project-files.md) | Self-describing, versioned project files, one per pattern | accepted |
| [0013](0013-nested-chunk-loop-timekeeping.md) | Nested chunk loop: the sequencer owns the span, the keyboard subdivides it | accepted |
| [0014](0014-accessibility-rules-in-the-ui-core.md) | Accessibility rules are built into the UI core, not left to each page | accepted |
| [0015](0015-midi-channels-address-tracks.md) | MIDI channels 1 – 8 address tracks 1 – 8; device keys play the selected track | proposed |
| [0016](0016-flat-shouldered-wavefolder.md) | The wavefolder is a flat-shouldered trapezoid, not the 259 curve | accepted |
| [0017](0017-undroppable-critical-commands.md) | Critical commands are never dropped from the ring | accepted |
| [0018](0018-time-based-display-smoothing-and-motion-modes.md) | Time-based display smoothing and MOTION FULL / CALM | accepted |
| [0019](0019-confirm-before-destroy-and-one-level-undo.md) | Confirm before destroying, and one level of undo | accepted |
| [0020](0020-midi-omni-by-default.md) | MIDI is OMNI by default, with a MULTI mode | accepted (the owner may veto) |
| [0021](0021-host-loop-wrap-on-the-exact-frame.md) | The sequencer wraps on the exact frame when the host loops | accepted |
| [0022](0022-additive-series-extension-instead-of-saw-oscillator.md) | Additive SERIES extension partials instead of a conventional sawtooth oscillator | accepted |
| [0023](0023-noise-and-function-generator-with-dedicated-depths.md) | Noise from the 266 and a 281e-style function generator with dedicated depths, not a ninth matrix source | accepted (the owner decided the modules; the owner may veto the depths) |
| [0024](0024-one-factory-demo-song.md) | One factory demo song (MOTM FULL); BPM/PAT on in the factory project | accepted (the owner decided); "song mode off" and "A01 to A04 stay" superseded by ADR 0025 |
| [0025](0025-motm-full-is-the-demo-song-mode-on.md) | MOTM FULL is the only demo; song mode on, so PLAY plays it; A01 – A03 removed (kept as test fixtures), the MOTM loop moved to A01 | accepted (the owner decided; the owner has not yet listened, OI-39) |
| [0026](0026-factory-content-is-data.md) | Factory content is data: text in `data/factory/`, written by the firmware's own store writer, built into the `.wasm` (the platform cannot ship data files) and loaded like a saved project | accepted |
| [0027](0027-mascot-is-authored-art-data.md) | The mascot is authored art data: drawings in `data/art/possum/`, rasterised at build time by a standard-library Python tool into a generated table, copied to the display by a generic blitter; the icon from the same data | accepted (the owner accepted the first drawing, SRS OI-43; addendum 18 Dec: seen from above, the mouth in pale flesh; second addendum 18 Dec: clearly from above, the open mouth see-through; third addendum 18 Dec: back to the first drawing's side view with the see-through mouth, awaiting acceptance, SRS OI-44) |
| [0028](0028-song-slots-and-hold-to-confirm.md) | Song slots (NEW, SAVE, SAVE AS, LOAD, CLEAR ALL PATTERNS / TRACKS) in a PROJECT section, in the working project's own file format, 7 slots from the phone's store; one warning panel with a 1.5 s hold (or DATA to full and one press) for everything that erases a song; one UNDO in RAM | accepted by the integrator; addendum 19 Dec (the owner's answers): NEW resets everything from data (`new-project.txt`) but MOTION / MIDI mode, the INIT sound, a PROJECT section of its own (chip, SHIFT + REC, MENU); awaiting the owner (SRS OI-45) |

## Decisions that are still open

| Topic | Where it is tracked |
|---|---|
| Does the low pass gate match the owner's reference? (measured on the open and tail excerpts; dark section in progress; owner listening needed) | SRS OI-01 |
| Keep the new folder or restore the 259 curve (a listening decision) | ADR 0016, SRS OI-22 |
| Which pattern's kit do DAW parameters address? | SRS OI-20 |
| Does the owner accept MOTM FULL as what PLAY plays? | ADR 0025, SRS OI-39 |
| Does the owner accept the first drawing's side view with the see-through mouth? | ADR 0027 (third addendum), SRS OI-44 |
| Re-initialising the effects after a NaN, from the audio flow | SRS OI-21 |
| UNDO through a clean edit API | ADR 0019, SRS OI-23 |
| Pitch-bend range as a setting | SRS OI-24 |
| Does the owner accept the song slots, NEW, the big clears and the 1.5 s hold? | ADR 0028, SRS OI-45 |
| One confirm behaviour, or SURE? + UNDO for small edits and the hold for the song (as now)? | ADR 0019, ADR 0028, SRS OI-46 |
| Growing the matrix beyond 8 × 8 | [`../FUTURE-MODULES.md`](../FUTURE-MODULES.md) section 4 |
