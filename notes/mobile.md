# The Red Panel – phone player (mobile/)

A single page that runs `red-panel.wasm` in a phone's browser (iPhone Chrome/Safari = WebKit, Android Chrome), meant to
be published privately as an artifact. Written from scratch against the SDK's Apache-2.0 protocol sources only:
`sdk/tools/wasmtest.mjs` (the reference host), `sdk/sdk/include/vibe.h`, the host-glue section of `sdk/sdk/src/vibe_sdk.c`,
README "Touch: one display, every host" and HARDWARE.md. Nothing of the SDK's emulator (`emulator/`, `tools/emulator.py`)
was read or used.

Files: `mobile/index.html` (≈50 KB, inline CSS + JS, no libraries) and `mobile/red-panel.wasm` (a copy of
`build/red-panel.wasm`, 1,327,865 bytes on 18 Dec 2026, with the redrawn mascot). Total ≈1.38 MB. No external requests of any kind.

## How it works

### Host structure (all on the main thread)

- **Load:** `fetch('red-panel.wasm')` → `arrayBuffer` → `WebAssembly.instantiate(bytes, imports)` at page load (no
  `instantiateStreaming`: the host may not send `application/wasm`). The module defines and exports its own memory, so it
  needs no SharedArrayBuffer and no cross-origin isolation. Imports: `env.vibe_host_log` (ignored, quiet),
  `env.vibe_host_store` (storage, below), `env.vibe_host_request` (a no-op, offered in case).
- **Start:** the `TAP TO START` click creates/resumes the `AudioContext` inside the handler, plays a 1-sample silent buffer
  (iOS unlock), then calls `vibe_wasm_init(ctx.sampleRate)` once and connects the audio node.
- **Events:** `vibe_wasm_event(type, id, down, value, 0)`; buttons always carry value 0 (Protokoll 3.2).
- **Audio:** `ScriptProcessorNode` (1 unused input, 2 outputs), buffer 1024 (2048 on iOS user agents). Each callback renders
  the buffer in blocks of 128 frames (`vibe_wasm_audio(frames, 0)`; the last block takes whatever is left, 1..128) and copies
  `out_l`/`out_r` from `vibe_wasm_io()` (+256 / +512 floats). NaN/inf → 0, clamped to ±1. The MIDI-out queue
  (`vibe_wasm_midi_out`) is drained (discarded) after each callback so it never fills. If ≥4 late callbacks happen within 8 s
  the buffer doubles once (up to 4096). Events and audio share the main thread, so they never run at the same time (the
  same order of calls as wasmtest).
- **Display:** `vibe_wasm_draw()` at ~15 fps from `requestAnimationFrame`; RGB565 → RGBA through a 64 K-entry lookup table
  into an `ImageData`, put on a 480 × 320 offscreen canvas and drawn 2× with nearest-neighbour onto the 960 × 640 visible
  canvas (CSS: full width, `image-rendering: auto` – the browser's final down-scale keeps type crisp but smooth).
- **Lights and captions:** read every frame from `vibe_wasm_leds()` (`pad_rgb[16]` @0, `pad_lvl[16]` @64,
  `btn_rgb[25]` @128, `btn_lvl[25]` @228) and `vibe_wasm_labels()` (25 × 8 chars). Pads are tinted with the firmware's
  colour × level (bright ones glow); K1–K6, REC and PLAY show their LED; K1–K6 and F1–F6 buttons show the `vibe_label`
  captions (SOUND GATE MATRIX KEYS FX SEQ; the F captions change with the page).
- **Save:** `VIBE_EV_SAVE` (18) is sent on `visibilitychange → hidden` and `pagehide`; the firmware also saves itself a few
  seconds after an edit. Held pads/keys/buttons are released on blur/hide.
- **Errors:** missing file → "The firmware file is missing" (HTTP status, where it must sit); instantiate failure → a plain
  sentence by cause (no WebAssembly / shared memory / memory / imports / damaged or unsupported module) plus the browser
  name ("Chrome on iOS 17.4 (Apple WebKit engine)" etc.), a COPY DIAGNOSTICS button (clipboard API, `execCommand` fallback)
  and TRY AGAIN. A trap while running stops audio and shows the same sheet. Nothing is logged to the console.
- **Test hook:** `window.__rp = { peak, rms, underruns, sampleRate, cpu, frames, blocks, bufferSize, storage, maxPeak }` –
  peak and RMS over the last ~0.5 s of what was actually written to the output.

### Touch mapping

| Where | Gesture | Sent |
|---|---|---|
| Display y ≥ 282 (soft keys, six 80 px fields) | touch | `BUTTON F1..F6` down, up on release |
| Display x 10–470, y 40–282 (four 115 px knob columns) | vertical drag (≥ 6 display px starts it) | `ENCODER 1..4`, up = +, one detent per 5 display px |
| same | tap (no drag) | `TOUCH DOWN` + `TOUCH UP` at the touch point, both on release |
| Display elsewhere (header y < 40, margins) | touch / move / lift | `TOUCH DOWN` / `MOVE` / `UP`, value = y·512 + x (display px) |
| K1–K6, HOME, RET, ENTER, REC, STOP, PLAY, OCT −/+, ◀ MENU ▶, DATA PUSH, F1–F6 row | press / release | `BUTTON` id, held while touched |
| SHIFT | press / release | passed straight through (see below) |
| PADS deck, 4 × 4 (pad 0 top left) | press, slide to another pad, release | `PAD` 0..15, velocity 1.0 (top) … 0.5 (bottom) |
| KEYS deck, 25 keys | press, glide, release | `KEY` 0..24, velocity 0.8; the yellow window slides the keyboard |
| KNOBS deck ↺ / ↻ | press (repeat after 0.42 s every 70 ms) | `ENCODER` 1–4, A, B, DATA, value −1 / +1 |

Every finger is tracked by its pointer id (pointer capture), so pads + a drag, two pads, SHIFT + a drag all work at once.
`touch-action: none`, prevented `touchmove`/`gesturestart`/`contextmenu`/`dblclick`/`selectstart`, `user-select: none`,
`-webkit-touch-callout: none`, `maximum-scale=1`: no zoom, scroll, long-press menu or 300 ms delay while playing (the help
sheet alone scrolls).

**SHIFT:** The Red Panel implements SHIFT LATCH itself (a SHIFT released with nothing else pressed latches after 250 ms,
a second tap lets go; a note right behind the tap cancels it). A host-side latch on top would double-latch, so the button
passes press/release straight through – which gives exactly "tap = latch, hold while using another control = momentary".
The button's yellow frame mirrors the firmware's rule; the display's "SHIFT LATCH" box is the authority.

### Layout

Portrait: display full width on top, status line (sample rate, CPU %, XRUN, ⓘ HELP), K1–K6 row, SHIFT HOME RET ENTER
REC STOP PLAY row, a deck switch PADS / KEYS / KNOBS and the deck filling the rest. Landscape (height ≤ 560 px): display
+ status left (≤ 52 % of the width), the same rows right, the deck switch as a vertical strip beside the deck. All
targets ≥ 44 CSS px at 390 × 664, 390 × 844, 844 × 390 and 750 × 340. `viewport-fit=cover` with
`env(safe-area-inset-*)` padding. Colours: ground #1A0706, panel red #B3221B, cream #F3E9D2, blue/orange/yellow/green.

### Storage

`vibe_host_store` ops as in wasmtest: 0 read, 1 write, 2 size, 3 delete, 4 list (sorted, "\n"-separated, only whole names
that fit), 5 read_at (offset in the first 4 bytes of the buffer); every other op (media, device, scale, folder) answers −1
like an older host. Files live in a `Map`; when `localStorage` works (probed in try/catch) each write is mirrored as base64
under `redpanel-mobile.v1:<name>` and loaded back at start. If storage is missing, the player keeps working from memory
and the help sheet says so. Since 19 Dec 2026 (ADR 0028) a write that localStorage refuses (full) is answered -1, as a
full card is: the firmware then says STORE FULL and keeps its old copy (it used to answer 0 and keep the file only in
memory, so it was gone at the next visit without a word). The firmware writes `rp/head.bin`, `rp/p00.bin`, `rp/p01.bin` (a few KB).
**DELETE EVERYTHING SAVED…** (was RESET PROJECT…; in the help sheet) opens the page's own dialog: CANCEL first, then
HOLD TO DELETE for 1.5 s (a bar fills; letting go early does nothing) or tick the box and press DELETE (ADR 0028). It
deletes the working project and every slot, blocks further writes and restarts the firmware in place. To get the factory
demo back and keep the slots: SEQ › PROJECT › LOAD › FACTORY DEMO.

## What was verified (Playwright Chromium, `mobile/test/run.cjs`)

`NODE_PATH=$(npm root -g) node mobile/test/run.cjs <refdir>` – serves `mobile/` with `test/serve.cjs` (no COOP/COEP,
a CSP like the artifact sandbox: inline scripts, `wasm-unsafe-eval`, `connect-src 'self'`), emulates an iPhone 14 (iPhone
UA, 390 × 844, touch, mobile, DPR 2) and drives real multi-touch through CDP `Input.dispatchTouchEvent`. `<refdir>` holds
`boot.png` from `node sdk/tools/wasmtest.mjs build/red-panel.wasm boot.json <refdir>` with
`{"seconds":1.5,"steps":[{"t":1.0,"shot":"boot"}]}` (a copy is `mobile/test/ref-boot.png`). Result: **all 27 checks pass**;
screenshots in `mobile/test/shots/`, results in `shots/results.json`.

- `crossOriginIsolated === false`, `SharedArrayBuffer` undefined – the module still instantiates and runs.
- First PLAY page vs. wasmtest's boot picture: **100 % identical pixels** (same firmware, same frame).
- Audio, measured from the output written to the device (`__rp`, 44.1 kHz): idle 0; pad 1 held **peak 0.316 / rms 0.042**;
  key C **peak 0.273 / rms 0.039**; PLAY (demo pattern) **peak 0.59 / rms 0.109** (wasmtest play.json: peak 0.753,
  rms 0.104 over 10 s). Two pads at once: both held, sound, both released.
- K3 → MATRIX page (screenshot; K3 caption "MATRIX" read from the label table). RETURN → PLAY.
- Drag in column 2 → FOLD changed (20 % → 26 %; screenshot 08). A pad held while another finger drags column 4 → both work.
- SHIFT tap → display "SHIFT LATCH" + button frame; tap again → off; SHIFT held + a fine drag → momentary, no latch.
- Storage: three files in localStorage; after a reload + TAP TO START the changed value is still there; RESET PROJECT
  restores the factory values exactly.
- Status: CPU ≈1–3 %, 0 underruns (headless). No external requests; no page errors or console messages other than
  Chromium's own "ScriptProcessorNode is deprecated" notice.
- 390 × 664 (Chrome's visible area on an iPhone 14): pads 89 × 46 px, all on screen. Landscape 844 × 390 and 750 × 340:
  smallest target 44 px, pads sound, MATRIX/KNOBS/KEYS screenshots.
- Failure paths: a 404 for the wasm → "The firmware file is missing …"; a corrupt wasm → "The firmware file is damaged, or
  this browser cannot run this kind of WebAssembly …", both with the browser named.

## What could NOT be verified

- **Real iOS WebKit** (Chrome on iOS and Safari use WebKit; only Chromium was available): ScriptProcessor timing, the
  silent-buffer unlock, pointer events with many fingers, safe-area insets, wake lock (not in all iOS versions; failure is
  silent) and localStorage in the artifact's sandboxed iframe (if it throws there, the project lives only until the page
  closes – the help sheet says which).
- **Real audio output and latency**: headless Chromium renders into a fake device. Expected latency is the buffer
  (2048 / 48 kHz ≈ 43 ms on iOS) plus the output path; touch-to-sound will feel slower than the hardware.
- The 100 % picture match was measured in Chromium; WebKit's canvas scaling may look marginally softer.

## Known limits

- `ScriptProcessorNode` is deprecated (still supported in every browser; it runs on the main thread, so heavy page work –
  e.g. iOS scrolling the address bar – can cause clicks; the XRUN counter shows late callbacks, measured as gaps > 1.6 ×
  the buffer, and the buffer grows once on repeated ones). An AudioWorklet path was not added: it needs the module and its
  memory on the audio thread and a message channel for events/draw, more than the brief's "clearly better and easy".
- iPhone: the ring/silent switch mutes Web Audio – the start screen and the help sheet say so.
- No MIDI, no audio input, no media sources, no DAW transport; HOME held 1 s (the hardware's firmware library) does nothing.
- The firmware's encoder pushes (X1–X4) and the device extras are not offered.

## Publish

Upload exactly these two files, side by side, as one private artifact:

1. `mobile/index.html` (the page; entry point)
2. `mobile/red-panel.wasm` (served at `red-panel.wasm`, next to `index.html`)

Nothing else is needed (the `test/` folder is not part of the artifact). After a firmware rebuild, copy
`build/red-panel.wasm` to `mobile/red-panel.wasm` again and re-run the test. On the phone: open the link in Chrome or
Safari, turn the ring/silent switch off, tap TAP TO START.
