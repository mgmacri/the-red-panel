# ART – the mascot and the icon

Redrawn 18 Dec 2026 at the owner's request, "The mascot should look more true to life and gritty" (ADR 0027, SRS
F2.4.2); that drawing was accepted (OI-43). The same day the owner asked: "Can we remove the dark red patch behind the
mascots mouth and switch to isometric point of view." (the second drawing, ADR 0027 addendum, SRS S2.4.2.3). Having
seen it, the owner asked: "Push it further and make it so there's no background where the mouth opens I want to see
inside the mouth if you can't do no background then match the red". This is the third drawing (ADR 0027, second
addendum; SRS S2.4.2.4). The owner has not yet accepted it (OI-44, `CLAUDE.md` rule 3).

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
is found by matching the screen against the frames and printed above each screen. `before-after.png` puts the first,
side-on drawing (git `5966cfd`) and the second, pale-mouthed one (git `15a4038`; `--before a,b` picks others) beside the
current one, both sizes, moods 0 / 0.5 / 1, both grounds, enlarged and 1x. `mouth-proof.png` shows the current drawing
at moods 0 / 0.5 / 1, both sizes, on a loud green: wherever green shows between the jaws, nothing is drawn.

## The character

A Virginia opossum hissing – the defensive gape – seen from above and in front-left: the camera about 40° above the
horizon and turned 45°. The test: within a second a viewer should see that we look down on the animal. Drawn like a
rough ink / scratchboard / photocopied-zine illustration:

- the top plane of the head is the largest shape: a broad wedge of skull laid out on the two isometric axes (the snout
  along (-0.866, 0.5) on screen, the cross axis along (0.866, 0.5)), narrowing to the snout at the lower left; lit bone
  with fine grey hairs running back; the near side of the face a narrow plane in shade;
- a dark wedge of grizzled fur over the crown between the ears (smoke with ash and soot hairs), against the pale face
  mask, as in the animal;
- both eyes: full, half-shut ink almonds in ragged dark rings, one on each edge of the skull, under an ink brow;
- both ears: leathery cups on the back corners of the skull (soot with grain, an ink hollow, pale pink rims);
- a pink, grainy nose pad at the tip, seen from above and in front;
- the open mouth is see-through: **nothing is drawn between the jaws**, so the red panel or the dark ground shows. The
  inside is drawn on the jaws, as seen from above. The lower jaw hangs open toward the viewer as a separate band with an
  ink outline: a bone-white rim, the pale trough (`mouthpale`), the tongue (`mouthpink`, edged and grained in
  `mouthshade`), the U of lower teeth with canines in front, a far and a near row. The upper jaw carries a thin pink
  gum strip and the upper teeth hanging from the lip. A thin strip of cheek skin (`mouthshade`) closes the corner at the
  hinge. Each tooth is bone white with an ink edge;
- dark grizzled fur on the back and shoulders, receding to the upper right: soot underfur, long ash, smoke and bone
  guard hairs; ash throat and chest below the jaw;
- hard light from the upper left; a one-pixel ink rim where light fur or the pink mouth meets the ground.

At 32 px a drawing of its own in the same view: the white wedge of the face, a grey crown, two black ear cups, two eye
dots, a pink nose; the lower jaw a separate band with a white tooth edge and the pink tongue, five big teeth a jaw; the
ground showing between the jaws from mood 0.5.

Palette (`art.txt`): ink, soot, ash, smoke, bone, flesh, blush, mouthpale, mouthpink, mouthshade; four more for the
icon's setting. No gradients: tone is hatching, Bayer dither and grain of whole pixels.

The owner's reference photograph was used for anatomy and mood only. Nothing was traced, sampled or derived from it, no
code reads it, and its composition (flowers, pot) is not copied: its rights are unknown (ADR 0027).

**Mood:** 0 = a low hiss, the jaws together with the teeth showing; 1 = the full gape. The head lifts up to 12° about
the neck; the jaw turns from 4° to 38° (4° to 42° at 32 px) about its hinge, and its band widens (points that move with
mood) so the gap opens like a drawer. Frames are rendered at fixed moods; the firmware shows frame
`round(mood × (frames − 1))`.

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
| `.wasm` | 1 333 555 (second drawing) → 1 331 249 bytes (−2 306); the generated table is about 68 kB of runs and row offsets; 1 328 081 with the first drawing, 1 271 556 with the old cartoon |
| draw at 88 px | 200 a frame: 2.36 ms mean, 4.03 ms worst → **≈ 0.012 ms** each (`art-bench.json`, the wasm host on the build machine) |
| draw at 32 px | 200 a frame: 0.46 ms mean → **≈ 0.002 ms** each (`art-bench-32.json`) |
| build | `art.py build` ≈ 4 s, skipped when nothing changed; `art.py icon` ≈ 3 s; `art.py check` ≈ 9 s |

Not measured on the Cortex-A53.

## Checks run (18 Dec 2026, third drawing)

- `python3 tools/art/art.py check` – the mouth's colours grow monotonically: 32 px 1 → 57 pixels over 10 frames, 88 px
  18 → 335 over 16. New: the see-through pixels in the `gap` box (units 18,62..42,78) grow monotonically: 32 px
  0 0 0 0 0 3 6 18 23 27, 88 px 0 0 0 5 14 29 46 71 97 131 159 180 198 228 249 260. The keep-out holds in every frame;
  the generated table and the icon are what the data gives.
- `art/preview/mouth-proof.png` – green between the jaws at moods 0.5 and 1, both sizes.
- `sh art/test.sh` – `test_art` PASS, `test_art_shipped` PASS.
- `sh tests/a11y/flash-check.sh` – PASSED, 0 cycles in FULL and CALM. The mouth boxes moved onto the new gape:
  `possum-mouth` (382, 120, 406, 144) → (387, 124, 411, 148), `header-mouth` (445, 18, 455, 28) → (450, 16, 460, 26).
  Limits unchanged. Ranges: FULL 26.7 (panel mouth, biggest step 6.6) and 46.8 (header mouth); CALM 40.7 and 46.8 (one
  step each).
- Look and revise, every round viewed enlarged and at 1x on red, dark and green: ten at 88 px (the skull rebuilt on the
  isometric axes; the far eye made a full eye; the ears made cups; the crown wedge, first too dark (it read as a
  badger), then smoke with grey hairs; the trough moved so it no longer filled the gap; the jaw made a band that widens
  with mood; holes at the hinge closed with the throat and a cheek strip; whiskers routed away from the gap; checked in
  the PLAY screen), five at 32 px (big eye dots, ash crown, five big teeth with ink halos, the ground showing between
  the jaws, checked in the header), four on the icon (a seam between throat and body removed by drawing the throat
  first, the crown lightened, the chin and gap checked on the red tile).

## Known gaps

- **The view** now reads as from above (the skull's top plane, both eyes, both ear cups, the crown wedge), but it is
  drawn, not projected: the jaw turns in the picture plane, with its widening band standing in for the foreshortening.
- **88 px:** at the full gape the lower jaw can read as a pink bar or a stick more than a jaw seen from above; the far
  row of lower teeth is small.
- **32 px:** grey stripes of shade across the face; the gap is a few pixels (27 at the full gape), so on the dark ground
  the opening reads more by the teeth and the tongue than by the gap; the ears are oval blobs.
- **Icon:** the chin is squarish at 440 px; the ink rim is one pixel, thin at that size; the lettering a plain stencil.
- Other heights are nearest-neighbour scaled, chunky at 47–64 px.
- No idle animation (stateless by design).
