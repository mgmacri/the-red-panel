# ART – the mascot and the icon

Redrawn 18 Dec 2026 at the owner's request, "The mascot should look more true to life and gritty" (ADR 0027, SRS
F2.4.2); that drawing was accepted (OI-43). The same day the owner asked: "Can we remove the dark red patch behind the
mascots mouth and switch to isometric point of view." This is the second drawing (ADR 0027, addendum; SRS S2.4.2.3).
The owner has not yet accepted it (OI-44, `CLAUDE.md` rule 3).

## What is here

| file | what |
|---|---|
| `data/art/possum/art.txt` | the manifest: palette, sizes (32 px: 10 frames, 88 px: 16 frames), keep-out, the icon's scene |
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
| `art/previews.py` | `before-after.png`, `mascot-in-ui.png`, `icon-240.png` (a dev tool: Pillow, node, a built firmware) |
| `art/test.sh` | both native tests |
| `art/zoom.js` | crop + enlarge a PNG for inspection |
| `art/preview/` | `mascot-sweep.png` (every frame, both sizes, both grounds, 4x and 1x), `mascot-sheet.png`, `mascot-boxes.png`, `mascot-sizes.png` (through the firmware), `mascot-in-ui.png`, `icon-240.png`, `before-after.png` |

`sh art/build-preview.sh` makes all of `art/preview/` (after `sh tools/build.sh`, which it needs for the real screens).
`mascot-in-ui.png` holds real wasmtest screens of `build/red-panel.wasm`: PLAY idle, the demo in MOTION FULL at the shot
whose panel mascot is nearest mood 0.5, and the demo in MOTION CALM (the playing pose, the full gape); the mood shown
is found by matching the screen against the frames and printed above each screen. `before-after.png` puts the first,
side-on drawing (git `5966cfd`, `--before` picks another) beside the current one, both sizes, moods 0 / 0.5 / 1, both
grounds, enlarged and 1x.

## The character

A Virginia opossum hissing – the defensive gape – seen from a raised three-quarter camera, as in isometric game art:
about 30° above the horizon, turned about 45°. We look down onto the top of the skull and along the snout, which points
to the lower left; the back recedes to the upper right. Drawn like a rough ink / scratchboard / photocopied-zine
illustration:

- the top of the skull and snout lit (bone, fine grey hairs running back), the near side of the face in shade (a light
  dither and grey hairs), a faint midline from the nose to between the ears;
- both eyes: the near one a hard, half-shut almond under a heavy ink brow in a ragged dark ring, the far one a slit at
  the skull's edge;
- both ears: black leather (soot with grain, an ink edge on the shadow side), pale pink-white rims; the far one partly
  behind the crown;
- a pink, grainy nose at the tip with a dark nostril;
- the mouth in pale flesh, as in life: the far wall and palate light pink (`mouthpale`) with folds in a mid pink
  (`mouthshade`), the lower jaw seen from above with the tongue a little deeper (`mouthpink`) and a groove down it, the
  far and near rows of lower teeth meeting at the chin, the upper row along the lip, canines in front; each tooth bone
  white with an ink edge so it reads on pink. No dark mass anywhere in the mouth;
- dark grizzled fur on the back and shoulders: soot underfur, long ash, smoke and bone guard hairs, curling;
- hard light from the upper left; a one-pixel ink rim where light fur or the pink mouth meets the ground.

Palette (`art.txt`): ink, soot, ash, smoke, bone, flesh, blush, mouthpale, mouthpink, mouthshade; four more for the
icon's setting. No gradients: tone is hatching, Bayer dither and grain of whole pixels.

The owner's reference photograph was used for anatomy and mood only (looked at again for the pink of the open mouth).
Nothing was traced, sampled or derived from it, no code reads it, and its composition (flowers, pot) is not copied:
its rights are unknown (ADR 0027).

**Mood:** 0 = a low hiss, the jaw just parted with the teeth showing; 1 = the full gape. The head lifts 9° (8° at
32 px) about the neck, the jaw turns from 3° to 40° (5° to 38°) about its hinge, coming out from under the skull so the
pink grows steadily. Frames are rendered at fixed moods; the firmware shows frame `round(mood × (frames − 1))`.

## For the UI

- **Box:** `(x, y)` top-left, height `h`, width `h * 11 / 10`. Nothing leaves it (tested h = 8..200). The back is cut
  by the right edge and the chest by the bottom edge of the box: put the box's bottom on a rule (the PLAY panel's
  ledge) and its right edge on the panel's edge.
- **Sizes:** 32 and 88 are authored 1:1. Other heights take the nearest authored size by ratio, nearest-neighbour
  scaled (`art/preview/mascot-sizes.png`): usable, but chunky.
- **Keep-out:** at 88 px no frame draws in x < 13, y 70..92 (units), where the LPG mode label ("LOWPASS") reaches 9 px
  into the box. `art.py check` enforces it; the chin and the whiskers were kept right of it.
- **Grounds:** tuned on RPC_PANEL and RPC_BG. On the dark ground the ink rim disappears; the light face, the grey ears
  with pale rims and the pink mouth still give the silhouette. On the red panel the ink rim separates the pink mouth
  from the red.
- **Mood:** clamped 0..1 (NaN = 0), stateless. The pages pass `rpui_mouth(state, level, full_at)` (`rp_ui.h`:
  `RPUI_GAPE_PANEL` 0.50, `RPUI_GAPE_HEADER` 0.25), so loud notes reach the full gape; in MOTION CALM the playing pose
  is the full gape, held still.
- **Drawing:** straight into the framebuffer `vibe_on_draw` received: `rp_ui_draw` calls `rpa_target(fb, …)` after
  `vg_begin(fb)`. Call `rpw_possum` from the drawing flow only.

## Cost

| | |
|---|---|
| `.wasm` | 1 328 081 (first drawing) → 1 333 555 bytes (+5 474); the generated table is 70.2 kB of runs and row offsets (64.6 kB before); 1 271 556 with the old cartoon |
| draw at 88 px | 200 a frame: 2.56 ms mean, 4.21 ms worst → **≈ 0.013 ms** each (`art-bench.json`, the wasm host on the build machine) |
| draw at 32 px | 200 a frame: 0.44 ms mean → **≈ 0.002 ms** each (`art-bench-32.json`) |
| build | `art.py build` ≈ 4 s, skipped when nothing changed; `art.py icon` ≈ 3 s; `art.py check` ≈ 9 s |

Not measured on the Cortex-A53.

## Checks run (18 Dec 2026, second drawing)

- `python3 tools/art/art.py check` – the mouth (mouthpale, mouthpink, mouthshade) grows monotonically: 32 px 4 → 69
  pixels over 10 frames, 88 px 17 → 408 over 16; the keep-out holds in every frame; the generated table and the icon
  are what the data gives.
- `sh art/test.sh` – `test_art` PASS, `test_art_shipped` PASS.
- `sh tests/a11y/flash-check.sh` – PASSED, 0 cycles in FULL and CALM. The mouth boxes moved onto the new gape:
  `possum-mouth` (386, 140, 410, 164) → (382, 120, 406, 144), `header-mouth` (444, 16, 454, 26) → (445, 18, 455, 28).
  The pale mouth swings them ~37 and ~36 of 255 from mood 0 to 1 (the dark maw swung ~71 and ~79). Limits unchanged.
  Ranges measured in the run: FULL 22.3 (panel mouth) and 36.2 (header mouth); CALM 36.7 and 36.2 (one step each).
- Look and revise, every round viewed enlarged (3x–6x) and at 1x on both grounds: seven at 88 px (the profile turned
  into a view from above; the far eye brought onto the skull's edge; dark underfur with long guard hairs on the back;
  the jaw's bowl widened so the tongue and both rows of lower teeth show; teeth given ink edges, then the edges thinned;
  the ears made leather instead of an ink ring; the chin and whiskers moved out of the keep-out; the near face lighter),
  four at 32 px (one row of teeth per jaw, a mid-pink far wall so the white teeth read; ash fur so the ears separate
  from the back; an ink rim on the pink for the red panel; the jaw parted at mood 0), three on the icon (the mascot
  moved to bleed off the right edge instead of a straight cut; teeth lengths jittered so they are not a saw blade;
  even stroke on the lettering; the near face lighter).

## Known gaps

- **The view** reads as "from above and in front" more than as a strict isometric projection: the snout runs at about
  30° below the horizontal, as an isometric axis does, but the skull is still drawn with a strong silhouette edge on
  the far side, like a three-quarter portrait.
- **32 px:** the open mouth is a pink wedge with a white edge of teeth; it reads as open on both grounds, but less
  boldly than the old dark maw did. The eyes are a dash and a slit, the whiskers are gone.
- **88 px:** the far row of lower teeth is a dotted line; the near face's dither still reads as a mesh up close; the
  back's fur is long-haired but busy.
- **Icon:** the lettering is even now but still a plain stencil; the ink rim is one pixel at 440 px, thin.
- Other heights are nearest-neighbour scaled, chunky at 47–64 px.
- No idle animation (stateless by design).
