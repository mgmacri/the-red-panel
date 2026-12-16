# Architecture decision records

> **Summary**
>
> - **What this is.** The list of design decisions for THE RED PANEL. Each record is one short page: context, decision, consequences, alternatives.
> - **Why.** So that nobody has to guess why the contract (`rp.h`, `rp_ui.h`) is the way it is.
> - **How to add one.** Copy [`0000-template.md`](0000-template.md). Rules are in [`../playbook/design-review.md`](../playbook/design-review.md).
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
| [0013](0013-nested-chunk-loop-timekeeping.md) | Nested chunk loop: the sequencer owns the span, the keyboard subdivides it | proposed |
| [0014](0014-accessibility-rules-in-the-ui-core.md) | Accessibility rules are built into the UI core, not left to each page | accepted |
| [0015](0015-midi-channels-address-tracks.md) | MIDI channels 1 – 8 address tracks 1 – 8; device keys play the selected track | proposed |

## Decisions that are still open

| Topic | Where it is tracked |
|---|---|
| Does the low pass gate match the owner's reference? | SRS OI-01 |
| A setting for a still mascot / reduced motion | SRS OI-07 |
| How MIDI channels map to tracks | ADR 0015, SRS OI-14 |
| Growing the matrix beyond 8 × 8 | [`../FUTURE-MODULES.md`](../FUTURE-MODULES.md) section 4 |
