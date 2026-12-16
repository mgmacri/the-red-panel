# Review – audio and data path (read-only)

Scope: main.c, rp_core.c, rp_seq.c, rp_voice.c, rp_mod.c, rp_keys.c, rp_edit.c, rp_store.c, rp_daw.c, rp_lpg.c, rp_spring.c,
rp_comp.c, rp_params.c, rp_factory.c as on disk on 16 Dec 2026 (rp_osc.c skipped). Line numbers refer to that state.
Experiments: `build/review/exp_seq.c`, `exp_loop.c`, `exp_denorm.c` (gcc + ASan/UBSan, the seq stub of tests/native).

No critical defect found: no crash, hang, out-of-range index, NaN path or output beyond +-1 that is reachable.

| ID | Sev | file:line | Defect | Failure scenario | Suggested fix |
|---|---|---|---|---|---|
| A1 | major | rp_seq.c:364-371, 437-449 | Host loops: on a relocation `locate()` rounds the host position UP to the next base tick (`a = ceil(hb)`), and `ti->loop / loop_start / loop_end` are never read. A host that does not cut its block at the loop end (most DAWs) reports `loop_start + overshoot` at the next block. **CONFIRMED** (`exp_loop.c`, 1-beat loop, 16 trigs, blocks of 32 and 999): over 8 loops step 1 sounds **1 time** (should be 8) and step 5, which lies **after** the loop end, sounds **7 times**. | Every DAW loop drops its downbeat (the step on `loop_start`), and plays the step after `loop_end` instead. A relocation also cuts every ringing note (`host_start` calls `release_all`). Breaks NFR-RT-004 in the plugin's main use case. | In `rp_seq_run`, when `ti->loop` and `abs_next` reaches `loop_end * 576`, wrap to `loop_start * 576` inside the block (the same as a jump, but on the exact frame). As a fallback in `locate()` for a jump: when `hb - floor(hb)` is less than one block of ticks, use `a = floor(hb)` with `rem = 0`, so the missed tick fires late by less than a block instead of never. |
| A2 | major | main.c:59-79, 97-103, 144; rp_core.c:302-305 | Every `rp_send()` result is ignored. A full ring drops the NEWEST command, and main.c has already cleared `key_note[]` / `midi_track[][]`. PRESSURE and BEND (aftertouch, mod wheel, expression: dense streams) use the same 256-slot ring. **Code path CONFIRMED; trigger PLAUSIBLE.** | The audio flow stalls (a DAW that suspends processing – README "the audio may not run at all for a while"). The user moves the mod wheel and plays: the ring fills, a NOTE_ON got in earlier, its NOTE_OFF is dropped. When audio resumes the note hangs (SUSTAINED envelope, latched pulser) until another note on that track. `rp_keys` `phys` also stays too high, so HOLD's "new chord" detection breaks. | Keep PRESSURE / BEND out of the ring: write them as per-track latest-value registers (`float` + a counter, control writes, audio reads). For NOTE_OFF / ALL_OFF: when `rp_send` returns 0, keep the key as held and retry from `vibe_on_draw` (a small pending-off list). |
| A3 | major | rp_seq.c:343-349, 298, 517-520 | A step 1 with negative micro timing is fired early from the end of the previous round only when `wrap_plan` says the same pattern goes on. It never fires after PLAY from the top, a cued change, a song row change, a SONG_ROW jump or a host relocation. **CONFIRMED** (`exp_seq.c` [1]): the cued pattern's step 1 (micro -6) is silent in its first loop. The old pattern's step 1 is suppressed too, so that downbeat is lost completely. Documented in notes/seq.md as a decision, but musically it loses notes. | In song mode, every row whose pattern pushes its first hit ahead of the beat (a common groove) starts without its downbeat. The first bar after PLAY does too. | When a round begins without its early fire (PLAY from the top, `do_wrap` with `restart`, `switch_pattern`, `locate`): on the round's first tick, fire step 0 of each track whose computed `off < 0` at `rel = 0` (late by at most 23/24 of a step instead of dropped). Track this with a per-track flag "step 0 of this round already fired". |
| A4 | minor | main.c:25, 197-205 | The metronome beat is `ST.tick / 96`. ST.tick restarts at every pattern wrap and counts master ticks. Wrong at a speed other than 1x (known, OI-17). Also: **a pattern of 4 steps or fewer clicks once and then never again** (beat is always 0 = `click_beat`). A length that is not a multiple of 4 gives irregular clicks and an accent at every wrap. **CONFIRMED** by reading. | Metronome on, pattern length 3 or 4: one click after PLAY, then silence. | Publish a beat counter from rp_seq (for example `ST` beat = base ticks since PLAY / 576, or the host's beat) and click when it changes. Do not derive the beat from `ST.tick`. |
| A5 | minor | main.c:220; rp_voice.c:277-279, 292-296 | One-pole smoothers toward a target of 0 stick in the denormal range: `x * k` rounds back to `x`. **CONFIRMED** (`exp_denorm.c`): with MASTER at 0, `master_now` = 6.2e-43 after 60 s, and it is multiplied into every output sample. Voice gains `gl/gr/gs` of a non-idle voice at LEVEL 0 behave the same in the per-sample mix. | On x86 hosts (the wasm plugin in a DAW; wasm has no flush-to-zero) every sample does 2+ denormal multiplies. This is a needless CPU tax while a fader is down. No audible effect. | After the smoothing step: `if (master_now < 1e-9f && target == 0.0f) master_now = 0.0f;`. Do the same for `v->gl/gr/gs` (and `v->press`, `v->preset`) once per chunk. |
| A6 | minor | rp_edit.c:241-256 (also 165-193); sdk/sdk/src/vibe_sdk.c:1142 | `paste_track` / `paste_pattern` / `track_shift` overwrite the playing pattern with struct copies or memmove. On the target these are the SDK's byte-wise memcpy / memmove. The audio flow can read a float with mixed bytes (bounded to about 0..2 for 0..1 values, then clamped). It can read a lock lane's new `lock_param` with old `lock_val`s, or a step whose flags and note come from different steps. The "ordered writes" in rp_edit.c:79-81, 118, 137-138 have no `VIBE_RELEASE()` and are plain stores, so neither the compiler nor ARM is bound by their order. **CONFIRMED** by reading; audible effect PLAUSIBLE. | Paste a track while it plays: one trig sounds with another parameter's lock value or a wrong note. A parameter can jump for one chunk (for example LEVEL), which clicks. | Paste in three passes: clear the flags of all steps and set the lanes to 0xFF, then copy the data and the sound, then `VIBE_RELEASE()`, then write the flags and the lane parameters. Put a `VIBE_RELEASE()` between the "data first" and "announce" stores that exist now. Or hand big pastes to the audio flow as a swap (README rule 3). |
| A7 | minor | rp_edit.c:305-327 vs rp_seq.c `S.s_row` | Inserting or deleting a song row before the playing row shifts the rows under the engine's row index. **CONFIRMED** by reading. | Row 5 plays, the user deletes row 2: at the wrap the engine counts repeats against old row 6 and then goes to old row 7. Old row 6 is skipped. Inserting replays a row. | Have rp_edit send `RP_CMD_SONG_ROW`-style "row index moved by +-1" after an insert or delete before the cursor. Or have the engine remember the row by content (pattern + generation counter) and re-find it at the wrap. |
| A8 | minor | rp_seq.c:121-127, 216-235 | Queued EV_ON / EV_LOCKS events point at `S.locks[t]` and read it at flush time. If one tick fires two steps on one track (step c with micro +k and step c+1 with micro -(24-k)), both EV_ONs carry step c+1's locks. Step c also becomes a strike of zero length (ON, OFF, ON on one frame). **CONFIRMED** by reading; rare. | Two adjacent trigs nudged toward each other: the first one sounds with the second one's locks, as a click-like pluck. | Copy the locks into the queued event (or a per-event lock slot index), or let only the later step fire when both are due on one tick for one track. |
| A9 | minor | main.c:83-88, 104, 145 | The sustain pedal (CC64 / pedal switch) writes the saved project setting `RP.keys.hold`. | The user latches HOLD on the KEYS page and touches and releases the pedal: HOLD is switched off and the latched chord is dropped. A save made while the pedal is down stores HOLD = on. | Keep the pedal as a separate control-flow value, `pedal_hold`, sent as its own command. rp_keys uses `RP.keys.hold \|\| pedal`. |
| A10 | minor | rp_daw.c:239-249, 253-263 | `t<n>_*` parameters address the kit of the pattern that is open. On a pattern or song-row change, `rp_daw_sync` sends about 100 `vibe_param_set`, and automation that plays then writes its value into the new pattern, marks it used and makes it dirty (autosaved). PLAUSIBLE (a design consequence, not a code slip). | Song mode with DAW automation on `t1_fold`: every row's pattern gets its stored FOLD overwritten and saved. A DAW that treats `vibe_param_set` as a user gesture overrides its automation at every pattern change. | Document it as a known limit, or keep a DAW offset layer per track (automation modulates around the pattern's value and is never written into `RP.pat[]`). Do not call `rp_edit_touch()` for K_TRACK events that come from automation playback. |
| A11 | minor | main.c:271-272 | NaN recovery calls `rp_spring_init` and `rp_comp_init` (tagged [I]) inside `vibe_on_audio`. That is a 50 KB memset, Kaiser/Bessel design and `vd_sqrt` loops in one block. Bounded, but the cost spikes and the functions are used outside their tag. | The 4th bad block in a row: one long block, possibly an xrun on the device. | Add `rp_spring_reset()` / `rp_comp_reset()` that clear only the states (delay lines can be cleared over several blocks), or set a flag so the next block clears one spring at a time. |
| A12 | minor | rp_store.c:363-369 | When a write fails during the autosave walk, `pass` has already moved on and `pending` is not set again. The file is not retried until the next edit. | The card is busy or full for one draw: that pattern stays unsaved even though the walk "finished". | On `save_file() < 0`, set `pending = 1` (with a back-off) so that another walk follows. |
| A13 | minor | rp_core.c:302-306 | `rp_cmd_push` reads `qr` and then overwrites the slot with no `VIBE_ACQUIRE()` in between. Today a control dependency saves it on ARM, but the language gives no such guarantee (`volatile` is not atomic, and `wasm32` with threads has no such rule). PLAUSIBLE. | In theory: an overwrite of a slot the consumer is still copying, which gives a garbled command. | `uint32_t r = qr; VIBE_ACQUIRE(); if (w - r >= QN) return 0;` |

## Checked and found sound

- **Indexes from RP / storage:** all are clamped before use as indexes. This covers `rp_pat()`, `cur()`, `per_of`, `len_of`, `row_pat`, `row_reps`, cond / retrig / micro / lock_param, the arp fields, `preset & 3`, octave/transpose, and the DAW `e->id` (uint8 < N).
- **Fuzz:** `exp_seq.c` [2]: 20 000 random edits (length / scale / per_track / swing / steps / lanes / song rows / bpm bits / mutes) interleaved with random PLAY / STOP / PATTERN / SONG_ROW / PREVIEW and random block sizes. ASan and UBSan are clean, and there are 0 voice calls with out-of-range arguments.
- **Sequencer arithmetic:**
  - The base tick grid (PER table) is exact. Swing is (swing-50)% of two steps.
  - micro + swing is clamped below the next step.
  - The early-trig window covers -23 ticks.
  - The event queue (64) cannot overflow: at most ~40 events per tick.
  - The look-ahead flush always happens within the same block.
  - Conditions (A:B decode, 1ST, PRE/NEI, probability scale): the per-track loop counters agree with `locate()`.
  - Song END / loop / repeats behave as specified. Shortening the song under the engine is handled.
- **Note-off scheduling:**
  - Back-to-back notes go off before on.
  - INF notes end at a pattern change.
  - STOP, host stop and the song end release everything.
  - Retrigs stop at the note's end.
  - Slide never leaves an unmatched note-off (the voice ignores offs for other notes).
- **Real-time safety:**
  - The loops are bounded: commands at most 256 per block, the seq guard 64, the env guard 8, the arp guard 4.
  - No store, log or draw is reachable from `vibe_on_audio` (`vibe_log` is only in `rp_store_load` and `rp_daw_init`).
  - No division by zero: attack ≥1 ms, decay ≥5 ms, bpm clamped 20..400, frames ≥1, LPG denominator > 0.
  - LPG (`ic` bias, flushes), spring (TINY bias, loop gain < 1, cubic clips) and comp (first-order loop, `hy` flush) have no runaway or denormal path.
  - Output: soft clip to exactly +-1, and a NaN/inf block is replaced by silence.
- **Sample rate:** every time constant comes from the init rate. The spring's decimation and buffers are sized for up to 192 kHz. The control-rate maths is chunk-size independent (dt-based), and the comp and spring run on internal clocks.
- **Arpeggiator and hold:**
  - Steps sit on the voice sample clock with the fraction carried. The int32 differences survive wrap.
  - UPDOWN, RANDOM and PLAYED are in range. A KN overflow drops the oldest key with `phys` kept consistent.
  - Switching between arp and mono hands over without a hanging note.
  - Releasing the pedal / HOLD unlatches.
- **Voice:**
  - Locks are copied at `note_on` and cleared at ALL_OFF / STOP.
  - A legato slide into silence strikes.
  - The idle logic accounts for a frozen MOD → LPG route.
  - All matrix destinations are clamped.
- **Storage:**
  - Magic, version, kind, length and CRC are checked before parsing.
  - The reader is bounded (`rfail`). Every value is clamped or replaced (NaN → default).
  - Dimension headers let older and newer counts load. A pattern is parsed into `tmp_pat` before it is committed.
  - Autosave writes at most one file and makes ≤6 comparisons per draw.
- **DAW:**
  - There is no echo loop: the shadow is set from `current()` after an event, and stepped / bipolar round trips are idempotent.
  - The ids are permanent strings.
  - 139 parameters, under the cap of 256.
  - A NaN from the host is rejected.
- **Command ring:** it is single-writer / single-reader with release/acquire on the data path. Order is FIFO. No flag is written by both flows. No ST field is written by the control flow (except `rp_store_init` at init). No RP field is written by the audio flow (checked with grep).
