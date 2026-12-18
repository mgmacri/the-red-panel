# UI-CORE – notes

Files: `firmware/red-panel/rp_ui.c` (core), `firmware/red-panel/rp_ui_pages.c` (PLAY, SOUND, GATE, KEYS, FX),
`tests/stubs_ui/*` (private-build stubs), `tests/scripts/ui-tour.json` (30 screenshots: every page, tab, HOME overview,
locks, FOCUS, toast, cue, mute, rec). Contract issues: `notes/ui-core-contract.md`.

## How to look at it

```sh
# UI + stubs only (toy engine animates ST; no sound); the mascot's pictures first: python3 tools/art/art.py build
sh tools/private-build.sh rp-ui-core firmware/red-panel/rp_ui.c firmware/red-panel/rp_ui_pages.c firmware/red-panel/rp_core.c \
   firmware/red-panel/rp_params.c firmware/red-panel/rp_mascot.c build/gen/rp_art_data.c firmware/red-panel/rp_fx_params.c \
   tests/stubs_ui/stub_main.c tests/stubs_ui/stub_engine.c tests/stubs_ui/stub_pages.c
mkdir -p build/private/rp-ui-core-out
node sdk/tools/wasmtest.mjs build/private/rp-ui-core.wasm tests/scripts/ui-tour.json build/private/rp-ui-core-out
node sdk/tools/vibe-check.mjs build/private/rp-ui-core.wasm --manifest firmware/red-panel/firmware.json
```
`stub_params.c`, `stub_fx_params.c`, `stub_mascot.c` stand in for rp_params.c / rp_fx_params.c / rp_mascot.c when those
are missing (use one or the other, never both). The tour also runs against a link of the whole firmware
(`build/private/rp-ui-core-full-out/`, 16 Dec: links, vibe-check PASSED).

Results (16 Dec): vibe-check PASSED – HOME ✓, Touch ✓ (tab row answers at 7 of 8 places: the 8th is the track already
open), led-ring ✓ (4 encoders), 60 s fuzz without a crash. Draw: mean 0.23 ms, max 2.1 ms. wasmcheck warning-free.

## Event dispatch (the exact order, also at the top of rp_ui.c)

0. not BUTTON / ENCODER / PAD / TOUCH / NOTE → return 0
1. FOCUS `vf_event` (tabs are `vf_button`s 100+i, values `vf_encoder`, soft keys `vf_key`) → 1 if taken
2. SHIFT → `UI.shift`
3. overview open: HOME / RETURN close; notes return 0; everything else swallowed
4. HOME down opens the overview (held pad notes / STRIKE / FILL released first)
5. **page first, only on SEQ and MATRIX:** pads, all encoders (1–4, A, B, DATA), DATA push, F1–F6, notes → `page->event()`
6. global keys: K1–K6, RETURN → PLAY, ◀ ▶ tabs (only if the page has tabs), PLAY (SHIFT = continue), STOP, REC, OCT −/+,
   tap on the tab row, tap on the header's track badge (next track)
7. `page->event()` for whatever was not offered in 5
8. defaults: A track, B sound (factory pool), DATA pattern (cued), pads 1–8 play tracks, 9–16 mutes; returns 1 for
   everything except notes (0)

## Decisions

- **PLAY's tab row is the eight tracks** (cap colour + T1…T8, an X + strike-through when muted). Tap / ◀ ▶ select a
  track; it also makes vibe-check's tab-row touch test meaningful on the start page. `UI.tab[RPP_PLAY]` mirrors `UI.track`.
- **Soft keys keep their places:** F1/F2 the page's pair (value sets or switches), F4 STRIKE (plays the selected track at
  its last note – the Box has no pads/keys), F5 MUTE, F6 the page's performance key (FILL / SOLO / PRESET).
- SOUND and GATE are one table-driven page (`tabdef`: two sets of four parameters + a picture).
- KEYS has three tabs (ARP · KEYBOARD · PRESETS) instead of two, so no tab needs a hidden second row; ARP / HOLD /
  LEGATO are soft keys F1–F3 and pads 5–7. RP_CMD_KEYS_RESET is sent when arp on, mode, octaves or hold change.
  Preset voltages are shown as 0–10 V (display convention only; stored 0..255).
- Time for the toast and the blink comes from `vibe_frames()` (audio time), not from the frame rate.
- **Accessibility:** colour always paired with a shape/text (lock: frame + "L" tag; open tab: inverted + underline; lit
  soft key: inverted + dot; mute: X + strike-through; transport: triangle / square / disc; cue: frame + arrow). Text is
  cream on red/black or black on cream only – never on a track colour. The only blink is the cued pattern (1.25 Hz, 40 px
  field). Nothing moves in silence (vibe-check's "picture rests" test passes); the spring sways at 0.8 Hz, a few px, only
  with signal. Same skeleton on every page.
- FOCUS frame colour is a light cyan (0x6FE0FF) used for nothing else.
- The body sketches (scan window, fold curve, vactrol decay, envelope, wood block) are illustrations of what the knobs
  do, not the DSP's exact curves.

## Known gaps

- No native unit test (`tests/native/test_ui.c` is outside my file list); verification is the scripted tour + vibe-check.
- The scan-window / decay sketches use guessed maths; if OSC / LPG want them exact, feed the real formulas.
- KEYS strip assumes key 0 = note 48 + octave·12 + transpose (as main.c does); held notes outside the 25 plates are not shown.
- `cue_want` (the blinking cued pattern) clears only when ST.pattern reaches it; if the sequencer drops a cue it keeps
  blinking until the next DATA turn lands.
- B (sound) finds the track's place in the factory pool by name; an edited/renamed sound starts from the pool's top.
- Header shows no song-row info; SEQ's business so far.
- Mixer: mute / solo are per selected strip (F5 / F6, pads 9–16 for mute); no tap-on-strip selection yet.

## CPU

Flat rectangles and a few dozen short lines per page; no per-pixel loops. Worst page (SPRING: 144 lines) ≈ 2 ms max in
Node on the build machine, mean 0.23 ms.
