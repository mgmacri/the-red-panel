# ADR 0027 – The mascot is authored art data, rasterised at build time

> **Summary.** The opossum is drawn in text files in `data/art/possum/`: a manifest (palette, sizes, frames) and one drawing per authored size, in a small drawing language. A Python tool that uses only the standard library (`tools/art/art.py`) rasterises every frame at build time and builds them into the `.wasm` as a generated table of 4-bit palette runs (`build/gen/rp_art_data.c`, never committed). `rp_mascot.c` is a generic blitter that copies those pixels into the framebuffer `vibe_on_draw` receives; it knows nothing of opossums. The hub icon is drawn by the same tool from the same drawing. No C code draws the mascot any more.

| | |
|---|---|
| Status | accepted (the owner asked for the redraw; acceptance of the drawing itself is SRS OI-43) |
| Date | 2026-12-18 |
| Deciders | Owner ("The mascot should look more true to life and gritty"; CLAUDE.md rule 1); ART |
| Relates to | CLAUDE.md rules 1 to 3; ADR 0014, ADR 0018, ADR 0026; SRS F2.4.2 (S2.4.2.1, S2.4.2.2), REQ-ART-004 to REQ-ART-006, OI-43; `rp_art.h`, `rp_mascot.c`, `data/art/possum/`, `tools/art/`, `tests/fixtures/art/`, `docs/CONTENT.md` |

## Context

The owner, 18 Dec 2026: "The mascot should look more true to life and gritty." With it came a photograph of a Virginia opossum hissing in three-quarter view, as a reference for anatomy, pose and mood.

The old mascot was a front-on cartoon: six flat colours, a round head, written as about 60 `vg_*` calls in `rp_mascot.c` (and replayed as SVG by `art/render.js` for the icon). That had two problems:

1. **The look.** Flat fills and round shapes cannot carry what the owner asked for: a long pointed snout, a three-quarter view, wiry grizzled fur, leathery ears, a row of many small teeth, rough texture.
2. **The rule.** The drawing was content written as C (CLAUDE.md rule 1, ADR 0026's principle): coordinates and colours in code.

**Rights.** The owner's photograph has no known author or licence, and the contest forbids artwork we have no rights to. It is reference for anatomy, pose and mood only: no code reads it, nothing is traced, sampled, vectorised or posterised from it, and its composition (the flowers, the pot) is not copied.

**The platform.** A firmware ships only `.wasm`, `.json`, `icon.png` and `editor/` (ADR 0026, Context), so the pictures travel inside the `.wasm`, as the factory content does. The SDK has no blit call, but `vibe_on_draw(uint16_t *fb)` hands the firmware the 480 × 320 RGB565 framebuffer to paint (`sdk/README.md`, "How a firmware works"; `vibe_gfx.h`: "drawing into the … framebuffer that vibe_on_draw() receives"). Writing its pixels is within the contract.

**The build.** CI and a clean checkout have Zig, Python 3, Node and a host C compiler, nothing else (`.github/workflows/ci.yml`). A browser is installed on the build machine but not in CI.

## Decision

1. **Source of truth.** `data/art/possum/art.txt` (the palette by name, the authored sizes with their frame counts, keep-out zones and the icon's scene), `possum-88.txt` and `possum-32.txt` (one drawing per size the UI uses: 88 px on the PLAY panel, 32 px in the header; the small one is its own simplified drawing, not a downscale), `icon.txt` (the tile's setting and lettering, and where the large opossum sits). The language is documented in `docs/CONTENT.md`: polygons and splines, tapered strokes, regions, groups that rotate with mood about pivots (the head lifts, the jaw drops on its hinge), seeded wiry fur, ordered dither and grain, an ink rim.
2. **The rasteriser is pure standard-library Python** (`tools/art/art.py`): a 4 × 4 supersampled scanline polygon filler; each pixel takes the commonest of its samples (no blending, so the palette stays the palette and edges stay hard like ink); dither and grain are decided per whole pixel. Seeds are fixed, so the fur is the same in every frame and on every machine.
3. **The packed format** (`rp_art.h`, `RP_ART_FORMAT 1`): per size, `frames` frames; per row, runs of `[skip][length][4-bit palette indices]`; a table of row offsets; a palette of up to 15 colours with alpha. Frame `round(mood × (frames − 1))`: 10 frames at 32 px, 16 at 88 px.
4. **The blitter** (`rp_mascot.c`): `rpa_target(fb, w, h)` is set by `rp_ui_draw` after `vg_begin(fb)`; `rpa_draw()` copies the nearest authored size 1:1, or nearest-neighbour scaled for other heights, clipped to the box and the display, keeping no state. `rpw_possum(x, y, h, mood)` keeps its contract (box `h × 11 / 10` wide, mood clamped, stateless).
5. **Generated, never committed.** `tools/build.sh` runs `art.py build` (skipped when nothing changed) and links `build/gen/rp_art_data.c` as it links the factory table.
6. **The icon** is drawn by `art.py icon` from the same 88 px drawing at 440 px with finer fur, plus the setting from `icon.txt`, and committed as `firmware/red-panel/icon.png` (the package needs the file). `art.py check` fails when its pixels are not what the data gives.
7. **The guard** (`tools/art/guard.sh`, run by `tools/test.sh` beside the content guard): `rp_mascot.c` draws no shapes and holds no colour, coordinate or table; no firmware source defines a picture; the old drawing is gone; only `test_art_shipped.c` links the shipped pictures; nothing under `build/` is tracked; the data builds twice to the same bytes, the mouth opens monotonically over the frames, every frame stays out of its keep-out zones, and the generated table and the icon are what the data gives.
8. **Tests use their own pictures.** `tests/native/run.sh` builds `tests/fixtures/art` into `build/gen/test/rp_art_data.c` for every test that links `rp_mascot.c`; `test_art_shipped.c` is the one test of the shipped art.
9. **Layout constraints are data.** At 88 px the LPG mode label reaches 9 px into the mascot's box; `art.txt` holds a keep-out zone there and `art.py check` enforces it in every frame.

## Consequences

| Good | Bad or costly |
|---|---|
| The mascot reads as a real opossum, gritty, at both sizes and in the icon (`art/preview/`) | The owner has not yet accepted the drawing (OI-43, CLAUDE.md rule 3) |
| No art in C; the guard keeps it so | The drawing language is ours: one more format to document (`docs/CONTENT.md`) |
| Draw cost falls: 0.014 ms a mascot at 88 px, 0.002 ms at 32 px (`art-bench.json`, `art-bench-32.json`), against about 0.09 ms before | The `.wasm` grows by 56 309 bytes (1 271 556 → 1 327 865; 64.6 kB of pixel runs and row offsets) |
| Builds on a clean checkout with Python 3 only, in about 4 s; skipped when nothing changed | The art cannot be smoothly scaled: other heights are nearest-neighbour from 32 or 88 px |
| Same pixels in every frame of the fur: no shimmer; the flash check passes | The flash check's mean-luminance boxes had to move onto the new gape (`tests/a11y/flash_check.py`): the old mouth box sees a swing of only ~6 of 255 with the new art |
| The icon and the device show the same opossum, from one source | `icon.png` is a committed build output (as before); `art.py check` guards it |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Derive from the owner's photograph (trace, vectorise, sample, posterise) | Rejected: the rights are unknown and the contest forbids artwork we have no rights to |
| Keep drawing with `vg_*` calls, with more detail | Content in C (CLAUDE.md rule 1); and hundreds of fur strokes as antialiased `vg_line` calls would cost several ms a frame |
| SVG layers rasterised by Chromium (Playwright) at build time | CI and a clean checkout have no browser; the build must work with Zig and Python 3 |
| Commit the rasterised frames as PNG and treat them as the source | They are not diffable or editable as a drawing; the 32 px and 88 px pictures and the icon would drift apart |
| Author the frames as indexed pixel text by hand | 16 frames of 96 × 88 and 10 of 35 × 32 by hand: the jaw's motion would not be continuous, and the icon would need a third drawing |
| A jaw layer rotated at run time | Nearest-neighbour rotation of 1-pixel fur makes it crawl and shimmer; precomputed frames cost 65 kB and nothing at run time |
| Draw the pixels with `vg_rect` runs instead of into the framebuffer | Allowed but slower (a call per run); the contract already hands the firmware the framebuffer |
