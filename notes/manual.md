# MANUAL – the operator manual (SRS S5.3.1.1)

Files: `docs/OPERATOR-MANUAL.md` (about 1550 lines), `docs/QUICKSTART.md` (one page), `docs/img/manual/` (34 PNGs),
`docs/manual-shots/` (`gen_shots.py` writes `manual.json`; `copy.sh` builds, shoots and copies). No code, no other doc,
no commit.

Regenerate the screenshots: `sh docs/manual-shots/copy.sh` (build → `gen_shots.py` → `sdk/tools/wasmtest.mjs` into
`build/manual-shots/` → the 34 named PNGs into `docs/img/manual/`). Last run: PASS, peak 0.709, no NaN, draw_max_ms 3.27.
Every PNG was looked at; the alt text describes what is on it, and the text around each image says the same.

## Sources used

- Control scheme: `notes/ui-fixes.md` (R01 procedure, R02 MOTION, R04 SHIFT latch, R05 SURE?/UNDO, R06 legend, R07
  badges, R09 chips, R10 plates, "the control scheme as it is now"), checked against the code: the HOME rows
  (`rp_ui_pages.c` 58, 359, 372, 624, 780; `rp_ui_matrix.c` 468–506; `rp_ui_seq.c` 1025–1076), `rp_ui.c` (header,
  layout zones, dispatch, FOCUS, OCT, REC, B), `rp_ui_seq.c` (copy / paste / clear, song), `rp_edit.c` (what copy,
  paste, clear and live recording do).
- Parameters: `rp_params.c` (48 rows: names, abbreviations, defaults, steps, choices), `rp_fx_params.c` (9 rows),
  `rp.h` (matrix depths, source ranges, steps, scale table, MIDI modes). REQ-DOCS-008: the tables in 5.8 / 5.10 were
  written row by row from RP_PARAM[] and RP_FX_PARAM[]; defaults shown as on the screen where a screenshot shows them.
- Behaviour and measured numbers: `notes/osc.md`, `notes/lpg.md` (T60 table, memory, reso), `notes/voice.md`,
  `notes/fx.md` (spring RT60, leveller timing), `notes/seq.md` (conditions, swing, host, song), `rp_seq.c`
  (`cond_eval`, 210–234), `notes/integration.md`, `notes/platform.md`, `notes/review-audio.md` (A10, A11).
- Factory chapter: `rp_factory.c` and `notes/sound-qa.md`, both re-read last (20:01, 16 Dec). Routes, pans and the
  demo / A02 / song are taken from the code, registers from sound-qa's level table.
- Platform: `sdk/HARDWARE.md`, `sdk/MANUAL.md`, `sdk/UI-GUIDE.md`, `sdk/README.md`; build from `README.md`.

## Inconsistencies and undocumented behaviour found (review feedback)

1. **B replaces the track's sound with no SURE? / UNDO** – `rp_ui.c:581` `set_sound` (also FOCUS, `rp_ui.c:937`).
   One detent of B on any page loses every edit of that sound. NFR-A11Y-012 (confirm before destroy) is not met for
   this. The manual warns about it in chapter 3 and lists it in 13.2.
2. **PLAY's encoder 1 is CENTER, which is silent on 5 of the 8 kit sounds.** S.MIX is 0 on BONGO LO, WOODBLOCK,
   LOG BASS, KALIMBA, FOLD LEAD (`rp_factory.c`), and with S.MIX 0 the window is not used (`rp_osc.c:393`). The
   first knob of the start page (`rp_ui_pages.c:56`) does nothing on track 1. Documented (4.2 note, 13.1), but a
   design question: give the kit S.MIX > 0, or put another value on PLAY encoder 1.
3. **MASTER default label**: `rp_fx_params.c:27` comments "−1.1 dB", but the law is knob² and the screen shows
   −2.2 dB (FX MIXER screenshot). The manual uses −2.2 dB.
4. **notes/fx.md:101–102 is stale**: PEAK 35 and master 0.8; the code has 0.44 and 0.88.
5. **notes/ui-fixes.md:258** calls the SPRING tab's first encoder "MIX"; the screen and the HOME row say `SPRING`.
6. **HOME on MATRIX · SOURCES** (`rp_ui_matrix.c:482`) says "PULSE RATE, PULSE MODE, RANDOM RATE"; the value cells
   say `P.RATE`, `P.MODE`, `R.RATE`. Control names should match the screen (S5.3.1.1).
7. **"A new route starts at +50"** (`rp_ui_matrix.c:471`, `:63`) is true only for a zero amount. Factory sounds give
   every unplugged route +40 (PITCH +8) (`rp_factory.c:189`), so a plugged route on a factory sound starts there. The
   manual says both.
8. **SONG pads 9–16** select `song_top + 0..7` (`rp_ui_seq.c:882`) but only 5 rows are visible (`SONG_VIS`); pads
   14–16 pick rows that are not on the screen. HOME (`rp_ui_seq.c:1075`) says 9–13. Listed as a limit.
9. **DRONE is not self-cycling**: `rp_factory.c:100` and notes/sound-qa.md say "self-cycling swells", but E.MODE 0.5
   = SUSTAINED (3 choices). The manual describes it as slow swells.
10. **notes/sound-qa.md:157** says A02 and the song are "not done"; `rp_factory.c` now has A02 "BACKBONE" and a
    3-row song (A01 ×2, A02 ×1 with T3/T6 muted, A01 ×2 END, LOOP off, song mode off). Route amounts in sound-qa.md:99
    (ENV → FM 80 / 70, ENV → FOLD 35) also differ from the code (90 / 85, 45). The manual follows the code.
11. **rp_ui.c:21** header comment says "four values 204-277"; the layout is 217–278.
12. **notes/platform.md:82** (issue 9, channels 1–8 always tracks) is superseded by OMNI / MULTI.
13. **SDK docs disagree about OCT on the Box**: `sdk/MANUAL.md:26` says the Box has no OCT; `sdk/HARDWARE.md` lists
    − / + as the octave keys. The manual follows HARDWARE.md.
14. **FOCUS frame colour**: the SDK manual says orange; the firmware draws light cyan (`rp_ui.c:55`, on purpose:
    clear on red). The manual describes cyan.
15. **The firmware does not call `vibe_extras_own`**: on the Box the host turns encoder pushes X1–X4 into pads 1–4 (so
    pressing encoder 1 may play track 1, or toggle step 1 on GRID). Not documented in the firmware's HOME; not in the
    manual either (unverified, see below).
16. Velocity in COMBO moves the level only 1.5–2.5 dB (sound-qa finding 9) – mostly brightness. Not a bug; the
    manual says velocity scales the strike and the ENV → LPG route.

17. **docs/TAXONOMY.md lacks three terms the screen uses**: chip, badge and latch (SHIFT LATCH, the LOCK latch).
    NFR-DOC-001 wants every non-everyday term there; the manual's own glossary (13.3) defines them. TAXONOMY.md is
    outside my files.

## What I could not verify

- Anything by ear: the descriptions of sounds come from the code comments and sound-qa's numbers.
- The VIBE Box itself: how a new `.wasm` gets onto the Box's firmware library (the SDK docs only say the library
  opens with HOME held); pad LEDs; what the encoder pushes do there (item 15); pressure from the VIBE's own keys.
- The Playground (`play.thefirmwarehub.com`) with this firmware; only the local wasmtest runner was used.
- The DAW side (automation names, Editor tabs, mixer mapping) is from `rp_daw.c` and notes, not from a DAW.
- The FOCUS walk start point: after three DATA detents the frame was on the T4 tab, so the walk may start at the
  tabs rather than the header items when nothing is cued; the manual gives the order from the code comment.
- PULSER SYNC division of UNCERTAIN (P.RATE 0.556): the exact division name was not checked on screen.

## Length

The brief's target is 900–1500 lines; the manual is about 1550 because every page has two tables plus the full
parameter, condition and factory tables. Cuts already made: duplicate song / MIDI / mixer text, two recipes, the
horizontal rules.
