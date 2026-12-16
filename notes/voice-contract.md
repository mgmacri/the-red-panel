# VOICE – contract issues (rp.h), with the workaround in place

1. **`rp_param_format(param, norm, buf)` cannot know the unit of RP_MOD_RATE and RP_PULSE_RATE** (Hz in LOW / FREE,
   ratio in HIGH, division in SYNC). It prints Hz. `rp_map.h` adds
   `rp_param_format_snd(param, p, buf)` (p = the sound's 48 values) which prints "1:2.00" / "1/8T" when the sound
   says so. UI code showing these two parameters should call it (rp_ui.c:265, rp_ui_matrix.c:250 use the plain one).
2. **`rp_map.h` is a new header** (mine): mappings + inverses, `rp_param_format_snd`, `rp_voice_frames()`.
   Suggest moving its declarations into rp.h at integration.
3. **Event horizons.** `rp_keys_run` returns the frames to its next event but the contract does not say who
   advances its clock. It now reads the frames actually rendered (`rp_voice_frames()`, advanced by
   `rp_voice_render`), so main.c's nested loop is fine and so would any other. Consequence: `rp_keys_run` only
   makes progress when `rp_voice_render` is called.
4. **RP_C_AB comment** says "36 of them" but 1:2 … 8:8 are 35 (`RP_C_COUNT = RP_C_AB + 35` is right). The demo
   uses index = `RP_C_AB + (B−1)·B/2 − 1 + (A−1)` (1:2, 2:2, 1:3 …); rp_seq.c must agree with that order.
5. **Envelope "fires" vs. strike.** `rp_mod_out.env_fired` is set for every firing (key, pulser, self-cycle);
   rp_voice strikes on a note-on, and on `env_fired` when no note struck in that chunk.
6. **Gate-less sources.** SELF-CYCLING and pulser-fired envelopes run only while the track's gate is high (see
   notes/voice.md) – a deliberate deviation from a real Easel so that STOP / ALL OFF silence the instrument.
7. `rp_voice_all_off` also clears the track's parameter locks (not stated in rp.h).
8. `rp_core_init` sets `RP.bpm = 112` and keys defaults before calling `rp_factory_load`, which overwrites them
   (bpm 108, arp 1/16, 1 octave, gate 50 %, legato off). Harmless, but the factory is the source of truth.
9. `rp_factory_load` reads `RP_FX_PARAM[i].def` (rp_fx_params.c must link) and calls `rp_pattern_init` for all 64
   patterns, then enforces length 16 / swing 50 / scale 4 / bpm 108 and a kit on each.
