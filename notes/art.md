# ART – the mascot and the icon

Redrawn 18 Dec 2026 at the owner's request: "The mascot should look more true to life and gritty" (ADR 0027, SRS
F2.4.2, OI-43). The owner has not yet accepted the new drawing (`CLAUDE.md` rule 3).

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
| `firmware/red-panel/icon.png` | 960 × 540, 71 kB – made by `art.py icon`, committed |
| `tests/fixtures/art/` | test pictures for the blitter (a box, a bar that grows with t, a half-transparent square) |
| `tests/stubs_art/test_art.c` | the blitter on the test pictures; `test_art_shipped.c`: the shipped pictures in their box |
| `tests/stubs_art/main.c` | a private test firmware: sheets and the two benchmarks |
| `tests/scripts/art-sheet.json`, `art-bench.json`, `art-bench-32.json` | the sheets; 200 mascots a frame at 88 / 32 px |
| `art/build-preview.sh` | builds the test firmware, renders its sheets and the sweep into `art/preview/`, runs the benches |
| `art/test.sh` | both native tests |
| `art/zoom.js` | crop + enlarge a PNG for inspection |
| `art/preview/` | `mascot-sweep.png` (every frame, both sizes, both grounds, 4x and 1x), `mascot-sheet.png`, `mascot-boxes.png`, `mascot-sizes.png` (through the firmware), `mascot-in-ui.png`, `icon-240.png`, `before-after.png` |

`mascot-sweep.png` and the three `mascot-sheet/boxes/sizes` come from `sh art/build-preview.sh`. `mascot-in-ui.png`
(wasmtest screen shots of the real firmware: idle, and during loud play with the mascot's frame identified by exact
pixel match; the mood-1 column lays the full-gape frames into the idle screen), `before-after.png` (the old
`rp_mascot.c` from git `c88cd52` and the new one, drawn by the same private test firmware) and `icon-240.png` (the icon
scaled down) were composed once by hand-run scripts for the owner's review; they are not part of any build.

## The character

A Virginia opossum hissing – the defensive gape – in three-quarter view facing left, head and shoulders, drawn like a
rough ink / scratchboard / photocopied-zine illustration: a long narrow snout with a pink, grainy nose; a white face
broken by grey guard hairs; a small dark squinting eye in a ragged dark ring (and the far eye as a slit over the
bridge); black leathery ears with grain, veins and pale pink-white rims; a pink upper lip with a row of small pale
teeth and a long canine, a shorter lower jaw with its own row; a red throat with ink at the back and toner grain; a
pink palate and tongue; wiry grizzled fur on the shoulders (ash ground, soot and bone hairs, grain). Hard light from
the upper left; a one-pixel ink rim where light fur meets the ground. Nine colours (`art.txt`): ink, soot, ash,
smoke, bone, flesh, blush, mouthred, mouthpink; four more for the icon's setting. No gradients: tone is hatching,
Bayer dither and grain of whole pixels.

The owner's reference photograph was used for anatomy, pose and mood only. Nothing was traced, sampled or derived from
it, no code reads it, and its composition (flowers, pot) is not copied: its rights are unknown (ADR 0027).

**Mood:** 0 = a low hiss, mouth nearly closed with the teeth showing; 1 = the full gape. The head lifts 7° (6° at
32 px) about the neck, the jaw drops from 4° to 53° (6° to 50°) about its hinge. Frames are rendered at fixed moods;
the firmware shows frame `round(mood × (frames − 1))`.

## For the UI

- **Box:** `(x, y)` top-left, height `h`, width `h * 11 / 10`. Nothing leaves it (tested h = 8..200). The bust is cut
  by the bottom edge and the right edge of the box: put the box's bottom on a rule (the PLAY panel's ledge) and its
  right edge on the panel's edge.
- **Sizes:** 32 and 88 are authored 1:1. Other heights take the nearest authored size by ratio, nearest-neighbour
  scaled (`art/preview/mascot-sizes.png`): usable, but chunky.
- **Keep-out:** at 88 px no frame draws in x < 13, y 70..92 (units), where the LPG mode label ("LOWPASS") reaches 9 px
  into the box. `art.py check` enforces it. The lower jaw was shortened by about a fifth for this.
- **Grounds:** tuned on RPC_PANEL and RPC_BG. On the dark ground the ink rim and the ears' darkest parts disappear; the
  light face, the soot ears with pale rims and the grey fur still give the silhouette. It does not clear its box.
- **Mood:** clamped 0..1 (NaN = 0), stateless. Pass a smoothed level (`rpui_lamp`). In our runs the shipping UI drove
  the panel mascot to mood 0.6 at most and the header one to 0.3 (demo, and loud playing with DECAY at 100 %): the full
  gape is rarely seen. That is the UI's level mapping, not the art (OI-43 asks the owner).
- **Drawing:** straight into the framebuffer `vibe_on_draw` received: `rp_ui_draw` calls `rpa_target(fb, …)` after
  `vg_begin(fb)`. Call `rpw_possum` from the drawing flow only.

## Cost

| | |
|---|---|
| `.wasm` | 1 271 556 → 1 327 865 bytes (+56 309); the generated table is 64.6 kB of runs and row offsets |
| draw at 88 px | 200 a frame: 2.76 ms mean, 4.25 ms worst → **≈ 0.014 ms** each (`art-bench.json`, the wasm host on the build machine) |
| draw at 32 px | 200 a frame: 0.36 ms mean → **≈ 0.002 ms** each (`art-bench-32.json`) |
| before | ≈ 0.2 ms at 130 px for the old vector cartoon, ≈ 0.09 ms at 88 px |
| build | `art.py build` ≈ 4 s, skipped when nothing changed; `art.py icon` ≈ 3 s; `art.py check` ≈ 9 s |

Not measured on the Cortex-A53.

## Checks run (18 Dec 2026)

- `sh art/test.sh` – `test_art` PASS, `test_art_shipped` PASS
- `sh tools/art/guard.sh` – ART GUARD: clean (mouth area per frame at 88 px: 33 → 458 pixels, monotonic)
- `sh tests/a11y/flash-check.sh` – PASSED. The `possum-mouth` box moved from (400, 140, 436, 188) to (386, 140, 410, 164)
  and `header-mouth` (444, 16, 454, 26) was added: with the new art the old box swings only ~6 of 255 from mood 0 to 1
  (the gape is elsewhere now); the new boxes swing ~71 and ~79. Limits unchanged.
- `sh art/build-preview.sh`, `python3 tools/art/art.py icon` – looked at every frame at 1x and 4x on both grounds, in
  the real UI, and the icon at 960, 240 and 148 px wide. Rounds of look-and-revise: six at 88 px (ears from circles to
  leaves; the gape opened to the reference's angle; teeth lengthened; dither on the face replaced by hairs and grain;
  the ear leather, the crown's hairy edge, the eye, the nose; the jaw shortened for the label), three at 32 px (teeth
  as single pixels with gaps; soot inside the ears for the dark ground), four on the icon (lettering joins; the mouth's
  depth; the cheek patch's hard edge; the jaw).

## Known gaps

- **32 px:** the teeth are a dotted row, the eye one dark dash, the far eye and whiskers are gone; the shoulders are
  grey noise. It reads as "white-faced animal, black ears, pink nose, open red mouth" – an opossum to anyone who knows
  one, not a portrait.
- **88 px:** the fur on the shoulders reads partly as static rather than hair; the lower jaw is shorter than a real
  one would look at the full gape (the keep-out); the near ear is lost a little on the dark ground; the eye ring is
  more regular than a real animal's.
- **Icon:** the cheek's grey patch still has a visible edge; the stencil lettering is crude by design.
- Other heights are nearest-neighbour scaled, chunky at 47–64 px.
- No idle animation (stateless by design).

## Accepted, and the mouth opens all the way (18 Dec 2026)

The owner accepted the drawing and asked for the full gape. The pages call `rpui_mouth(state, level, full_at)`:
`rpui_lamp` divided by `full_at` and clamped, so a smoothed level of `full_at` is mood 1. `RPUI_GAPE_PANEL` 0.50 and
`RPUI_GAPE_HEADER` 0.25 sit just under the loud-play levels measured above (about 0.6 and 0.3). In MOTION CALM the playing
pose is the full gape, held still. Flash check after the change: 0 cycles in both modes.
