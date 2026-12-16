# Code review checklist

> **Summary**
>
> - **What this is.** The checklist for reviewing a module of THE RED PANEL. It is specific to C, real-time audio and the two-flow model.
> - **Who uses it.** Every agent on its own code before hand-over. The integrator at hand-over.
> - **How.** Go section by section. A "no" on a **blocking** item (marked B) stops the merge.

## 1. Ownership and scope

- [ ] B · Only files owned by the author are changed.
- [ ] B · `rp.h`, `rp_ui.h`, `rp_core.c` and `sdk/` are untouched (unless the author is the integrator).
- [ ] The change matches its story. Extra features are split off.
- [ ] `notes/<module>.md` describes what was built, the decisions, the gaps and the CPU cost.

## 2. Platform rules (the build or `vibe-check` fails otherwise)

- [ ] B · No heap. No libc or libm call. No `<math.h>`, `<string.h>`, `<stdio.h>` include. `wasmcheck.sh` prints `ok`.
- [ ] B · All state is `static` and zero- or constant-initialised. Nothing runs at load time.
- [ ] B · Tables are built in the module's `_init`, from the sample rate passed in.
- [ ] B · No hard-coded 48000, 44100 or block size of 128.
- [ ] `vd_sin` is used with phase in **turns** (0..1), and not where a pure sine is needed (it is a parabolic approximation).
- [ ] Every phase accumulator is wrapped.

## 3. Real-time audio (functions tagged [A])

- [ ] B · No storage, logging, drawing, lights, labels or media calls.
- [ ] B · Every loop has a fixed bound. `frames` is never assumed above `RP_MAX_CHUNK` (32) inside a render call.
- [ ] B · No division by a value that can be zero. No `vd_sqrt` or `vd_log2` of a value that can be negative or zero.
- [ ] B · Feedback paths cannot run away: gains are bounded below 1 or the state is clamped or saturated.
- [ ] B · Denormals are flushed or biased in every recursive filter and delay.
- [ ] B · Output is finite for any parameter combination. There is a random-parameter test that proves it.
- [ ] Expensive maths (`vd_pow`, `vd_exp2`, `vd_tanh`, coefficient design) runs once per chunk, not per sample, wherever the ear allows.
- [ ] Values that change per chunk are interpolated or smoothed, so there is no zipper noise.
- [ ] Note on, note off, mode change and bypass are click-free (cross-fade or ramp).
- [ ] The cost per voice per sample is stated in the notes. The hot loop has no function-pointer call and no unpredictable branch that could be hoisted.

## 4. Two flows

- [ ] B · Each function is called only from the flow its tag allows: [A] audio, [C] control, [I] init.
- [ ] B · Control-flow code never writes `ST`. Audio-flow code never writes `RP`.
- [ ] B · No read-modify-write of the other flow's data. No flag that both flows write.
- [ ] B · Requests from control to audio go through `rp_send()`. The return value is handled (0 = dropped).
- [ ] B · The control flow never waits or spins for the audio flow.
- [ ] Audio-flow code that reads `RP` tolerates a value changing between two reads: it copies what it needs into locals once per chunk, and clamps indexes (as `rp_pat()` does).
- [ ] Multi-field data read across flows cannot be seen half-updated in a harmful way. If it can, it is noted as a known limit.
- [ ] File-static state is used by one flow only. (Example: the mascot's three static floats are draw-flow only.)

## 5. Contract and data

- [ ] B · `enum rp_param` and `enum rp_fx` are only appended to. Parameter ids are unchanged.
- [ ] Parameters are read normalised (0..1) and mapped to natural units in one place.
- [ ] Stepped parameters use `rp_param_choice()`.
- [ ] Index values that come from the project or the host are clamped before use as array indexes.
- [ ] Stored data is validated when loaded (magic, version, size).

## 6. C quality

- [ ] C11. Two-space indent. Lines of 140 columns or fewer.
- [ ] Everything file-local is `static`. No new global names outside the `rp_` / `rpw_` / `rpui_` / `RP_` prefixes.
- [ ] Compiles with `-Wall -Wextra` without warnings.
- [ ] No undefined behaviour: no signed overflow, no out-of-range shift, no float-to-int cast of a NaN or an out-of-range value. UBSan is clean.
- [ ] `float` literals have the `f` suffix; no silent `double` maths.
- [ ] The file starts with the SPDX line and a comment that says what it models and how.
- [ ] Comments say **why**. Magic numbers are named constants with their unit.

## 7. Tests

- [ ] B · `tests/native/test_<module>.c` exists, prints PASS / FAIL, returns non-zero on failure.
- [ ] The tests check behaviour that matters musically, with numbers and tolerances, at 44.1 kHz, 48 kHz and 96 kHz where time or pitch is involved.
- [ ] There is an abuse test: extremes, random values, silence, full scale.
- [ ] ASan and UBSan are clean.

## 8. UI and accessibility (for `rp_ui*.c` and anything that draws, names or lights)

- [ ] B · Only `RPC_*` colours, `RPL_*` layout constants and `rpw_*` widgets.
- [ ] B · Every control drawn is registered with FOCUS (`vf_*`), every frame.
- [ ] B · Nothing is reachable only by pad, key, touch or a held combination.
- [ ] B · No state is shown by colour alone.
- [ ] B · No blink faster than 2 Hz; none larger than a cell.
- [ ] Lettering pairs pass the contrast table (SRS 8.1). No `RPC_DIM`, `RPC_BLUE` or `RPC_VIOLET` lettering on the red panel.
- [ ] F1 - F6 have captions of 7 characters or fewer on every page. The page has `help` rows for HOME.
- [ ] `vibe_led_ring` is called for each value shown. Tabs answer a tap.
- [ ] Buttons are tested with `e->down`, never `e->value`.
- [ ] `vibe_on_draw` paints the whole screen and does nothing time-critical.
- [ ] Names and abbreviations come from the descriptor tables, not from new strings.

## 9. Licence and originality

- [ ] SPDX `GPL-3.0-or-later` in every new file.
- [ ] No code or artwork copied from a product. Inspirations are named only in comments and documents.
