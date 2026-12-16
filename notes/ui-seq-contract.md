# UI-SEQ – contract issues (for the integrator)

1. **Three functions used that are not in the headers.** Declared locally at the top of `rp_ui_seq.c`:
   `int rpui_blink(void)` and `void rpui_fill(int on)` (rp_ui.c – FILL must go through the core so it is let go when the
   page changes while F2 is down), `const char *rp_retrig_name(int r)` (rp_seq.c – the only place the retrig rates are
   named). Please add the first two to `rp_ui.h` and the third to `rp.h`; if any is renamed the link fails loudly.
2. **ST has no SVS stage.** `rp_status` carries `src[t][RP_SRC_SVS]` (the voltage) but not which stage is up. The SVS
   tab infers it from the slider that matches the output. An `int32_t svs_stage[RP_TRACKS]` in ST would make the lamp
   exact.
3. **`rp_edit_step_toggle` wipes the step (locks included) when it had a trig OR a lock trig.** The pages rely on that
   for "tap = off". STEP's `TRIG` key (note → lock → off) therefore writes the flags itself so the step's data and
   locks survive the cycle; and "place a note on a lock trig" converts the flags in place.
4. **`rp_edit_song_insert(row)`**: what the new row holds is not in rp.h. The page overwrites it (current pattern, ×1,
   no mutes, no END) – identical to rp_edit.c today.
5. **RETRIG / COND ranges** are taken as 0..8 and 0..RP_C_COUNT−1.
6. **Soft keys (UI-CORE, cosmetic):** the dot of a LIT soft key touches the first letter of 7-character captions
   (`PER TRK`, `PULSER`). I kept lit captions short where I could; a smaller dot or right-aligning it would fix it.
7. **`UI.held_step` is never cleared by the core** (fine – documented behaviour here): a pad still down when SEQ is
   left becomes a latch; SEQ's `enter()` turns it into a normal ENTER latch.
8. **HOME lists:** `vg_controls` cuts the "what" text at ~22 characters once there are 12+ rows; both pages stay at 11.
9. `tests/native/run.sh` needs `-I` for a test outside tests/native – it passes extra args through, so
   `tests/stubs_uiseq/test.sh` just adds `-Itests/stubs_uiseq`.
