# ART – the mascot and the icon

Redrawn 18 Dec 2026 at the owner's request, "The mascot should look more true to life and gritty" (ADR 0027, SRS
F2.4.2); that drawing was accepted (OI-43). The same day the owner asked for the dark red patch behind the mouth to go
and for an isometric view (the second drawing), then: "Push it further and make it so there's no background where the
mouth opens I want to see inside the mouth if you can't do no background then match the red" (the third drawing, seen
from above). Offered "Go back to the first drawing, optionally with the see-through mouth", the owner chose it. This is
the fourth drawing: the first drawing's side view, face and fur, with the open mouth see-through (ADR 0027, third
addendum; SRS S2.4.2.5). The views from above stay in git (branch `mascot-isometric`). The owner has not yet accepted
this drawing (OI-44, `CLAUDE.md` rule 3).

## What is here

| file | what |
|---|---|
| `data/art/possum/art.txt` | the manifest: palette, sizes (32 px: 10 frames, 88 px: 16 frames), keep-out, the gap box, the icon's scene |
| `data/art/possum/possum-88.txt`, `possum-32.txt` | the two drawings (text, `docs/CONTENT.md` section 9) |
| `data/art/possum/icon.txt` | the hub tile's setting and lettering, and where the large opossum sits |
| `tools/art/art.py` | `build` (→ `build/gen/rp_art_data.c`), `icon` (→ `firmware/red-panel/icon.png`), `check`, `preview` |
| `tools/art/guard.sh` | the art guard (run by `tools/test.sh`) |
| `firmware/red-panel/rp_art.h` | the packed format; `rpa_target`, `rpa_draw` |
| `firmware/red-panel/rp_mascot.c` | the generic blitter and `rpw_possum()` |
| `firmware/red-panel/icon.png` | 960 × 540, 80 kB – made by `art.py icon`, committed |
| `tests/fixtures/art/` | test pictures for the blitter (a box, a bar that grows with t, a half-transparent square) |
| `tests/stubs_art/test_art.c` | the blitter on the test pictures; `test_art_shipped.c`: the shipped pictures in their box |
| `tests/stubs_art/main.c` | a private test firmware: sheets and the two benchmarks |
| `tests/scripts/art-sheet.json`, `art-bench.json`, `art-bench-32.json` | the sheets; 200 mascots a frame at 88 / 32 px |
| `art/build-preview.sh` | builds the test firmware, renders its sheets, the sweep and the owner's previews into `art/preview/`, runs the benches |
| `art/previews.py` | `before-after.png`, `mouth-proof.png`, `mascot-in-ui.png`, `icon-240.png` (a dev tool: Pillow, node, a built firmware) |
| `art/test.sh` | both native tests |
| `art/zoom.js` | crop + enlarge a PNG for inspection |
| `art/preview/` | `mascot-sweep.png` (every frame, both sizes, both grounds, 4x and 1x), `mascot-sheet.png`, `mascot-boxes.png`, `mascot-sizes.png` (through the firmware), `mascot-in-ui.png`, `icon-240.png`, `before-after.png`, `mouth-proof.png` |

`sh art/build-preview.sh` makes all of `art/preview/` (after `sh tools/build.sh`, which it needs for the real screens).
`mascot-in-ui.png` holds real wasmtest screens of `build/red-panel.wasm`: PLAY idle, the demo in MOTION FULL at the shot
whose panel mascot is nearest mood 0.5, and the demo in MOTION CALM (the playing pose, the full gape); the mood shown
is found by matching the screen against the frames and printed above each screen. `before-after.png` puts the first
drawing the owner accepted (git `5966cfd`, with the dark maw; `--before a,b` picks others) beside the current one, both sizes, moods 0 / 0.5 / 1, both grounds, enlarged and 1x. `mouth-proof.png` shows the current drawing
at moods 0 / 0.5 / 1, both sizes, on a loud green: wherever green shows between the jaws, nothing is drawn.

## The character

A Virginia opossum hissing – the defensive gape – in three-quarter view facing left, head and shoulders, drawn like a
rough ink / scratchboard / photocopied-zine illustration: a long narrow snout with a pink, grainy nose; a white face
broken by grey guard hairs; a small dark squinting eye in a ragged dark ring; black leathery ears with grain, veins and
pale pink-white rims; wiry grizzled fur on the shoulders (ash ground, soot and bone hairs, grain). Hard light from the
upper left; a one-pixel ink rim where light fur or the pink mouth meets the ground. All of this is the first drawing,
unchanged.

The mouth (new in the fourth drawing): **nothing is drawn between the jaws** (`fill none` cuts the wedge through the
throat behind it), so the red panel or the dark ground shows. What we see of the inside sits on the jaws: the upper
lip's pink gum strip with a row of small bone teeth and a longer canine; the lower jaw, its own shape with a bone
underside and an ink rim, carrying a pink gum line, the tongue lying in it (`mouthpink`, edged in `mouthshade`, rising
a little as the jaw drops) and a row of small bone teeth with a longer canine, standing up into the gap; a small strip
of cheek skin (`mouthshade`) at the corner. No dark red anywhere. At 32 px: the upper teeth as a white edge, the lower
jaw a sliver with a white tooth edge and a pink tongue line, the ground showing between them from mood 0.33.

Palette (`art.txt`): ink, soot, ash, smoke, bone, flesh, blush, nostril (the nose's grain), mouthpink, mouthshade; four
more for the icon's setting (15, the most the format allows). No gradients: tone is hatching, Bayer dither and grain of
whole pixels.

The owner's reference photograph was used for anatomy, pose and mood only. Nothing was traced, sampled or derived from
it, no code reads it, and its composition (flowers, pot) is not copied: its rights are unknown (ADR 0027).

**Mood:** 0 = a low hiss, mouth nearly closed with the teeth showing; 1 = the full gape. The head lifts 7° (6° at
32 px) about the neck, the jaw drops from 4° to 53° (6° to 50°) about its hinge. Frames are rendered at fixed moods;
the firmware shows frame `round(mood × (frames − 1))`.

## For the UI

- **Box:** `(x, y)` top-left, height `h`, width `h * 11 / 10`. Nothing leaves it (tested h = 8..200). The back is cut
  by the right edge and the chest by the bottom edge of the box: put the box's bottom on a rule (the PLAY panel's
  ledge) and its right edge on the panel's edge.
- **Sizes:** 32 and 88 are authored 1:1. Other heights take the nearest authored size by ratio, nearest-neighbour
  scaled (`art/preview/mascot-sizes.png`): usable, but chunky.
- **Keep-out:** at 88 px no frame draws in x < 13, y 70..92 (units), where the LPG mode label ("LOWPASS") reaches 9 px
  into the box. `art.py check` enforces it; the chin and the whiskers were kept right of it.
- **Grounds:** tuned on RPC_PANEL and RPC_BG. The gap between the jaws is the ground itself, so it always matches.
  On the dark ground the ink rim disappears; the light face, the white teeth and the pink tongue still give the
  silhouette. On the red panel the ink rim separates the jaw, the teeth and the tongue from the red.
- **Mood:** clamped 0..1 (NaN = 0), stateless. The pages pass `rpui_mouth(state, level, full_at)` (`rp_ui.h`:
  `RPUI_GAPE_PANEL` 0.50, `RPUI_GAPE_HEADER` 0.25), so loud notes reach the full gape; in MOTION CALM the playing pose
  is the full gape, held still.
- **Drawing:** straight into the framebuffer `vibe_on_draw` received: `rp_ui_draw` calls `rpa_target(fb, …)` after
  `vg_begin(fb)`. Call `rpw_possum` from the drawing flow only.

## Cost

| | |
|---|---|
| `.wasm` | 1 331 249 (third drawing) → 1 327 169 bytes; the pixel table is 63 721 bytes; 1 328 081 with the first drawing, 1 271 556 with the old cartoon |
| draw at 88 px | 200 a frame: 2.11 ms mean, 3.83 ms worst → **≈ 0.011 ms** each (`art-bench.json`, the wasm host on the build machine) |
| draw at 32 px | 200 a frame: 0.44 ms mean → **≈ 0.002 ms** each (`art-bench-32.json`) |
| build | `art.py build` ≈ 4 s, skipped when nothing changed; `art.py icon` ≈ 3 s; `art.py check` ≈ 9 s |

Not measured on the Cortex-A53.

## Checks run (18 Dec 2026, fourth drawing)

- `python3 tools/art/art.py check` – the mouth's colours (mouthpink, mouthshade) grow monotonically: 32 px
  0 0 0 3 5 7 7 11 11 12, 88 px 8 18 27 36 45 52 58 60 62 69 70 70 76 76 76 81. The see-through pixels in the `gap` box
  grow monotonically: 32 px (8,56..32,70) 0 0 0 5 13 16 20 28 32 38, 88 px (19,53..38,64)
  0 0 0 4 22 36 62 77 91 115 128 135 139 143 156 162. The keep-out holds in every frame; the generated table and the
  icon are what the data gives.
- `art/preview/mouth-proof.png` – green between the jaws from mood 0.5 on, both sizes.
- `sh art/test.sh` – `test_art` PASS, `test_art_shipped` PASS.
- `sh tests/a11y/flash-check.sh` – PASSED, 0 cycles in FULL and CALM. The mouth boxes moved back onto the side view's
  jaw: `possum-mouth` (387, 124, 411, 148) → (386, 139, 410, 163), `header-mouth` (450, 16, 460, 26) → (444, 14, 454,
  24). Limits unchanged. Ranges: FULL 43.4 (panel mouth) and 53.9 (header mouth); CALM 70.2 and 53.9 (one step each).
- Look and revise, enlarged and at 1x on red, dark and green: six at 88 px (the cavity cut through; the lower teeth
  first lost in the tongue, then given room to stand up into the gap; an ink halo tried on them and dropped, it ate the
  teeth; the tongue's rise and the cheek strip sized so the gap stays the main shape at full gape), four at 32 px (the
  cut; the upper teeth lengthened; the tongue kept below the lower teeth's tips; the jaw's gum line shortened so it no
  longer shows as pink dashes on the cheek), two on the icon (slivers between the tongue and the jaw closed; the cheek
  strip shrunk to a sliver at the hinge).

## Known gaps

- **The "mouth colours grow" check is fragile here:** the tongue is clipped by the gap and partly covered by the lower
  teeth, so its pixel count wobbles; the drawing was tuned (the tongue's rise, the teeth's seed) until it passes. A
  small change to the lower jaw can trip it again; the `gap` check is the robust measure of the opening.
- **88 px:** the lower teeth are 2–3 pixels each, a white edge more than separate teeth; at mood 0 the closed mouth is a
  dashed pink-and-ink line (as in the first drawing).
- **32 px:** the upper teeth merge into a white edge at the full gape; the closed mouth shows pink dashes on the cheek
  (as in the first drawing).
- **Icon:** the ink rim is one pixel at 440 px, thin; the lettering a plain stencil.
- Other heights are nearest-neighbour scaled, chunky at 47–64 px.
- No idle animation (stateless by design).
