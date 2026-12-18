# ADR 0027 – The mascot is authored art data, rasterised at build time

> **Summary.** The opossum is drawn in text files in `data/art/possum/`: a manifest (palette, sizes, frames) and one drawing per authored size, in a small drawing language. A Python tool that uses only the standard library (`tools/art/art.py`) rasterises every frame at build time and builds them into the `.wasm` as a generated table of 4-bit palette runs (`build/gen/rp_art_data.c`, never committed). `rp_mascot.c` is a generic blitter that copies those pixels into the framebuffer `vibe_on_draw` receives; it knows nothing of opossums. The hub icon is drawn by the same tool from the same drawing. No C code draws the mascot any more.

| | |
|---|---|
| Status | accepted (the owner asked for the redraw and accepted the first drawing, SRS OI-43; the owner looked at the second and third drawings, seen from above, and chose to go back to the first drawing's side view with the see-through mouth; that fourth drawing awaits acceptance, SRS OI-44; see the three addenda) |
| Date | 2026-12-18 |
| Deciders | Owner ("The mascot should look more true to life and gritty"; CLAUDE.md rule 1); ART |
| Relates to | CLAUDE.md rules 1 to 3; ADR 0014, ADR 0018, ADR 0026; SRS F2.4.2 (S2.4.2.1 to S2.4.2.3), REQ-ART-004 to REQ-ART-007, OI-43, OI-44; `rp_art.h`, `rp_mascot.c`, `data/art/possum/`, `tools/art/`, `tests/fixtures/art/`, `docs/CONTENT.md` |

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
| The mascot reads as a real opossum, gritty, at both sizes and in the icon (`art/preview/`) | The owner had to accept the drawing (OI-43, CLAUDE.md rule 3; accepted 18 Dec 2026) |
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

## Addendum, 18 Dec 2026 – seen from above, the mouth in pale flesh

**The owner's words.** After accepting the first drawing (OI-43) and asking for the mouth to open all the way, the owner asked: "Can we remove the dark red patch behind the mascots mouth and switch to isometric point of view."

**Our reading** (an interpretation; the owner confirms or corrects it, SRS OI-44):

1. *The dark red patch* is the dark maw-red (`mouthred`, #5E1418) that filled the open mouth, and in the icon the hard edge of the shaded cheek. It is gone. A real hissing opossum's open mouth is pale flesh throughout (palate, gums, tongue), as in the reference photograph, which we looked at again for anatomy only. The mouth is now three pinks: `mouthpale` (palate, gums, the floor of the jaw), `mouthpink` (the tongue, a little deeper) and `mouthshade` (folds and the far wall, a mid pink), with ink lines and the teeth carrying the edges. There is no dark mass anywhere in it. At 32 px the far wall is the mid pink so that the white teeth read against it.
2. *Isometric point of view* is a raised three-quarter camera as in isometric game art: about 30 degrees above the horizon and turned about 45 degrees. We look down onto the top of the skull and along the snout, which points to the lower left; both ears show (the far one partly behind the crown), both eyes show (the far one a slit at the skull's edge), the top of the snout and head is lit and foreshortened, the near side is in shade, and the lower jaw drops toward the lower left, showing the tongue and both rows of lower teeth in it, with the upper row along the lip. The back recedes to the upper right. It is still a real animal in rough ink and scratchboard texture, not a tiled sprite: no ground tile and no cast-shadow diamond (they would fight the red panel and the box).

**What changed.**

| | |
|---|---|
| Drawings | `possum-88.txt` and `possum-32.txt` redrawn in the new view; `icon.txt` places the new drawing, bleeding off the tile's right edge, and its lettering has an even stroke |
| Palette | `mouthred` removed; `mouthpale`, `mouthpink`, `mouthshade` (14 colours of the 15 the format allows) |
| Tool | `art.py` gains one generic instruction, `teeth` (a row of n teeth along a gum line, with a front canine, optional seeded length jitter and an edge colour); documented in `docs/CONTENT.md` |
| Motion | unchanged in kind: the head lifts 9 degrees and the jaw turns from 3 to 40 degrees (88 px; 5 to 38 at 32 px) about its hinge, in 16 and 10 frames; the mouth area grows monotonically (`art.py check`) |
| Flash check | the mouth boxes moved onto the new gape: PLAY (386, 140, 410, 164) to (382, 120, 406, 144), header (444, 16, 454, 26) to (445, 18, 455, 28); limits unchanged; both pass |
| Size | `.wasm` 1 328 081 to 1 333 555 bytes (+5 474; the pixel table is 70 155 bytes) |
| Previews | `art/previews.py` (committed) makes `before-after.png`, `mascot-in-ui.png` and `icon-240.png`; `art/build-preview.sh` runs it |

**Consequences.** The rules of this ADR are unchanged (the art is data, the blitter is generic, the guard holds). The pale mouth swings the mean luminance of the mouth boxes less than the dark maw did (about 37 units of 255 instead of 71), which is still far above the check's threshold. Until the owner accepts the second drawing, S2.4.2.3 stays in progress (CLAUDE.md rule 3).

**Alternatives considered.** A true isometric projection of a 3D model (rejected: no model and no 3D tooling within the standard-library build; and an exact 2:1 projection reads as a game sprite, not as the gritty animal the owner asked for in the first place); a ground tile or cast shadow under the head (rejected: it would add a shape the UI's boxes cut through and that reads on neither ground); keeping a small dark throat accent at the hinge (not needed: the mid pink fold reads at both sizes without it).

## Addendum, 18 Dec 2026 – clearly from above, nothing behind the open mouth

**The owner's words.** After seeing the second drawing: "Push it further and make it so there's no background where the mouth opens I want to see inside the mouth if you can't do no background then match the red".

**Our reading** (an interpretation; the owner confirms or corrects it, SRS OI-44):

1. *Push it further* is the view. The second drawing read as a side view tilted a little, with the far eye a slit. Now the camera is about 40 degrees above the horizon and turned 45 degrees. The top plane of the head is the largest shape: a broad wedge of skull, laid out on the two isometric axes (snout axis (-0.866, 0.5), lateral axis (0.866, 0.5)), narrowing to the snout, which points to the lower left. The nose pad is seen from above and in front. Both eyes are full eyes on the two sides of the skull; both ears are leathery cups on its back corners; a dark wedge of fur runs over the crown between them, against the pale face. The back and shoulders recede to the upper right.
2. *No background where the mouth opens* is that the space between the jaws is not filled at all: those pixels are transparent, so the red panel (or the dark ground) shows through. *I want to see inside the mouth* is drawn on the jaws themselves, as seen from above: on the lower jaw, which hangs open toward the viewer as a separate shape with an ink outline, the pale trough, the tongue (with a darker pink edge) and the U of lower teeth with canines; on the upper jaw a thin strip of pink gum and the upper teeth hanging from the lip, bone white with ink edges. A thin strip of cheek skin at the hinge (`mouthshade`) closes the corner. Transparency works at every size, so the fallback, *match the red* (a fill in exactly `RPC_PANEL`), was not needed and is not used.

**What changed.**

| | |
|---|---|
| Drawings | `possum-88.txt` and `possum-32.txt` redrawn in the new view (the 32 px one its own simplified drawing: the white face wedge, two black ear cups, two eye dots, a pink nose, the lower jaw with a white tooth edge and the pink tongue); `icon.txt` unchanged, it places the new 88 px drawing |
| Motion | the head lifts up to 12 degrees; the jaw is a band from the hinge to the chin that turns from 4 to 38 degrees (88 px; 4 to 42 at 32 px) and whose near rim drops with the mood, so the gap opens like a drawer, in 16 and 10 frames |
| Tool | `art.py` gains a per-size `gap=x0,y0,x1,y1` option in the manifest: `check` counts the see-through pixels in that box in every frame and fails unless they grow monotonically (88 px: 0 to 260; 32 px: 0 to 27). The older check, that the mouth's colours grow monotonically, still holds |
| Flash check | the mouth boxes moved onto the new gape: PLAY (382, 120, 406, 144) to (387, 124, 411, 148), header (445, 18, 455, 28) to (450, 16, 460, 26); limits unchanged; both pass (MOTION FULL: ranges 26.7 and 46.8; CALM: 40.7 and 46.8, one step each; no cycles) |
| Size | `.wasm` 1 333 555 to 1 331 249 bytes (-2 306; the pixel table is about 68 kB) |
| Previews | `before-after.png` shows all three drawings; new `mouth-proof.png` shows moods 0.5 and 1 at both sizes on bright green, where the green between the jaws is the proof that nothing is drawn there |

**Consequences.** The rules of this ADR are unchanged (the art is data, the blitter is generic, the guard holds). Because the gap is the ground, the mouth's luminance swing depends on the ground: on the red panel it is smaller than the pale mouth's was, and the flash boxes were moved to where the jaw and teeth swing most. Until the owner accepts the third drawing, S2.4.2.4 stays in progress (CLAUDE.md rule 3).

**Alternatives considered.** Filling the gap with `RPC_PANEL` red (the owner's fallback; rejected because transparency works, and a fill matches only one of the two grounds the mascot stands on); a 3D hinge (projecting the jaw's turn through the camera; tried and removed: at these sizes it did not open a gap and added code); deriving any of it from the owner's photograph (rejected as before: rights unknown, it was looked at for anatomy only).

## Addendum, 18 Dec 2026 – back to the side view, with the see-through mouth

**The owner's choice.** Offered "Go back to the first drawing, optionally with the see-through mouth", the owner chose it. The wishes of the earlier rounds still stand: "remove the dark red patch behind the mascots mouth" and "make it so there's no background where the mouth opens I want to see inside the mouth if you can't do no background then match the red".

**Our reading** (the owner confirms or corrects it, SRS OI-44): the first drawing's view, face, ears, eye and fur, as accepted (OI-43), unchanged; only the mouth changes. The views of the second and third drawings (from above) are rejected; they stay in the git history (branch `mascot-isometric`).

**What changed against the first drawing.**

| | |
|---|---|
| Drawings | `possum-88.txt`, `possum-32.txt` and `icon.txt` restored from git `5966cfd` (the icon keeps the even lettering of the second drawing). Only the mouth is redrawn: the cavity between the jaws is cut see-through (`fill none`); the dark maw, the palate and the dark throat accent are gone. The lower jaw keeps its bone underside and ink rim; on its upper edge sit a pink gum line, the tongue (`mouthpink`, edged in `mouthshade`) and a row of small bone teeth with a longer canine in front, standing up into the gap; the upper jaw keeps its pink gum strip and its row of small teeth with a canine. A small strip of cheek skin (`mouthshade`) closes the corner at the hinge. At 32 px: a jaw sliver with a white tooth edge and a pink tongue line, the ground between the jaws. |
| Motion | as the first drawing: the head lifts 7 degrees (6 at 32 px), the jaw turns from 4 to 53 degrees (6 to 50 at 32 px) about its hinge, in 16 and 10 frames; the tongue rises a little with the mood |
| Palette | `mouthred` and `mouthpale` gone; `mouthpink` D98A93 and `mouthshade` B9687A (the mouth), `nostril` B8606A (the nose's grain, which used the old mouth pink, so the nose looks as it did and is not counted as mouth) |
| Tool | `art.py`: the colour word `none` in `fill` and `line` paints index 0, a see-through hole (documented in `docs/CONTENT.md`); `none` may not be a palette name. The `gap=` check (second addendum) now watches boxes on this wedge: 88 px (19,53)–(38,64), 0 → 162 see-through pixels; 32 px (8,56)–(32,70), 0 → 38 |
| Flash check | the mouth boxes moved back onto the side view's jaw: PLAY (387, 124, 411, 148) to (386, 139, 410, 163), header (450, 16, 460, 26) to (444, 14, 454, 24); limits unchanged; both pass (MOTION FULL ranges 43.4 and 53.9; CALM 70.2 and 53.9, one step each; no cycles) |
| Size | `.wasm` 1 331 249 (third drawing) to 1 327 169 bytes; the pixel table is 63 721 bytes |
| Previews | `before-after.png` shows the first drawing beside this one; `mouth-proof.png` shows moods 0, 0.5 and 1 on green |

**Consequences.** The rules of this ADR are unchanged. The tongue's area is measured through a clip with the teeth over it, so its pixel count wobbles by a few pixels from frame to frame; the drawing was tuned (the tongue's rise, the teeth's seed) until the mouth's colours grow monotonically, and that check is fragile: a small change to the lower jaw can trip it. The see-through gap is the stronger measure of the opening.

**Alternatives considered.** Filling the gap with `RPC_PANEL` red (the owner's fallback: not needed, transparency works on both grounds); keeping the round-3 `teeth` row of long spikes (rejected: the owner asked for the small teeth of the first drawing); dropping the "mouth colours grow" check now that the gap check exists (rejected: it would weaken a guard; the drawing was tuned instead).
