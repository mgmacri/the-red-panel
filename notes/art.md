# ART – the mascot and the icon

## What is here

| file | what |
|---|---|
| `firmware/red-panel/rp_mascot.c` | `rpw_possum(x, y, h, mood)` – the opossum as vector drawing, `vg_*` only |
| `firmware/red-panel/icon.png` | 960 × 540, 97 kB – the tile / hub card |
| `art/render.js` | `node art/render.js` → `art/possum.svg`, `art/icon.svg`, `icon.png`, `art/preview/icon-*.png`, `possum.png` |
| `art/icon.svg`, `art/possum.svg` | the sources (generated – edit `render.js` / `rp_mascot.c`, not these) |
| `art/build-preview.sh` | builds the private test firmware, renders the sheets into `art/preview/` |
| `art/test.sh` | runs the native test (gcc fallback: the host clang has no ASan runtime, `tests/native/run.sh` fails to link here) |
| `art/zoom.js` | crop + enlarge a PNG for inspection |
| `tests/stubs_art/main.c` | the private test firmware (pads 1–6 choose a sheet) |
| `tests/stubs_art/test_art.c` | native test: box, primitive / pixel budget, continuity of mood, clamping |
| `tests/scripts/art-sheet.json`, `art-bench.json` | wasmtest scripts: the preview shots, the benchmark |
| `art/preview/` | `sheet` (red), `sheet-dark` (RPC_BG), `context`, `sweep` (12 moods), `boxes`, `icon-240`, `icon-120`, `possum` |

## The character

An original opossum, front on, sitting on a ledge: a grey round head with two fur spikes a cheek, dark round ears
with pink insides, a cream heart-shaped face with a dark wedge of fur between two beady eyes, a pink nose and under it
the gape – a cream-rimmed maw with a pink tongue, five teeth above and four below (long canines) – pink toes on the
ledge and a bare pink tail curled up at its right. Flat fills, no outlines, no gradients: six colours beside the
palette's cream / black / white (`POS_GREY 9C9792`, `POS_GREY_D 5E5957`, `POS_EAR 3D3634`, `POS_PINK F7A9B4`,
`POS_ROSE EE6F86`, `POS_MAW 3A070B`, all local to rp_mascot.c). Not derived from any existing logo or character.

## For the UI

- **Box:** `(x, y)` top-left, height `h`, width `h * 11 / 10`. Nothing leaves it (tested for h = 24..130, ± the
  antialiasing pixel). Head centre at `x + 0.5 h`; the tail owns `x + 0.87 h .. 1.09 h`; the left 0.05 h is air – to
  centre the *head* on something, centre `x + 0.5 h`, not the box.
- **It sits on the bottom edge** of its box (toes at `y + 0.99 h`): put `y + h` on a rule or a panel's top edge and it
  peeks over it (`art/preview/context.png`).
- **Mood** is clamped to 0..1 and purely functional (no state, no smoothing): pass a smoothed level. The chin stays,
  the head rises 0.18 h from mood 0 to 1 – at mood 0 the top 0.18 h of the box is empty. Linear in mood; the largest
  movement is 0.16 px per 1/200 of mood at h = 130. Tongue and teeth grow from size zero at mood 0.15, so nothing pops.
- **Grounds:** tuned on RPC_PANEL and on RPC_BG (ears are a dark grey, not black, so they survive on the dark ground).
  It does not clear its box – draw the ground first.
- **Small sizes** (by pixel size, automatically): below ~46 px the teeth are one cream bar, below 36 px one dot per
  paw, below 56 px no whiskers / glints / tongue groove. 24–26 px in the header reads as "possum, mouth open".
- It uses three file-static floats in the drawing flow only – call it from `vibe_on_draw` only.

## Cost

39 `vg_*` calls at h = 24, 43 at 40, 49–60 from 56 px up (60 at full shriek). The SDK's rasterisers visit bounding
boxes: ≈ 69 000 pixel-samples at h = 130 / mood 1 (triangles counted 4×, as they supersample), scaling with h².
Measured: `art-bench.json` draws 200 possums of h = 130 per frame → 40–43 ms per frame in Node's wasm on the build
machine = **≈ 0.2 ms each**; h = 26 in the header is ≈ 25× less. Not measured on the Cortex-A53.

Decisions that bought this: no fat `vg_line` (it walks a box three stroke widths wide with a square root per pixel –
the jaw is two discs + a sliver instead, the body a `vg_round` pill: 0.26 → 0.20 ms), no outline pass (flat
silk-screen look anyway), the black lip dropped (the maw is dark enough against the cream rim).

## One drawing, two outputs

The block between `POSSUM-BEGIN` and `POSSUM-END` in rp_mascot.c is written in a tiny dialect (`float` / `int` locals,
`if` / `for`, calls to `CI TR LN CP PL`, no arrays). `art/render.js` reads that block, turns it into JavaScript and
replays the calls as SVG – so the icon's opossum is the device's, by construction. **Keep the dialect when editing
the block**, then run `node art/render.js` to refresh the icon. The icon adds only its setting: the red panel, a
two-red sunburst disc, a cream frame and ledge rule, four Easel-style sliders, a field of banana jacks with one yellow
patch cord, and a small silk-screened THE RED PANEL (Inter ExtraBold from the build machine, baked into the PNG).

## Checks run

- `sh tests/native/wasmcheck.sh firmware/red-panel/rp_mascot.c` – ok, no warnings
- `sh art/test.sh` – PASS (box, ≤ 64 primitives, ≤ 70 000 pixel-samples, continuity, clamping, no NaN)
- `sh art/build-preview.sh`, `node art/render.js` – looked at every sheet and at the icon at 960, 240 and 120 px wide

## Known gaps / notes

- `tests/native/run.sh` cannot link on this host (clang's ASan runtime is missing) – not mine to fix; `art/test.sh`
  falls back to gcc with the same flags.
- The test lives in `tests/stubs_art/test_art.c` (my folder) rather than `tests/native/test_mascot.c`.
- `vibe-check` on the private build fails only on "firmware.json not found" (a private build has no manifest beside it).
- The tail is a 10-segment polyline: at h ≥ 130 its corners are visible – reads as deliberate geometry; more segments
  would smooth it at ~0.5 % more cost each.
- No blink / idle animation (the function is stateless by design); the UI could add life by wobbling mood a little.
