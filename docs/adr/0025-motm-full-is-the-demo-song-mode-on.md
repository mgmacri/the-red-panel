# ADR 0025 – MOTM FULL is the only demo, and song mode is on

> **Summary.** A fresh project has one demo: the song MOTM FULL. Song mode is on in the factory project, so PLAY alone plays it from row 1 and it stops by itself. The old demo patterns A01 "POSSUM STRUT", A02 "BACKBONE" and A03 "ACID" are removed. The one-bar MOTM loop moves from A04 to A01. The removed patterns live on as test fixtures, not as factory content.

| | |
|---|---|
| Status | accepted (the owner decided); the owner has not yet listened to the result (CLAUDE.md rule 3, OI-39) |
| Date | 2026-12-17 |
| Deciders | Owner (MOTM FULL is the demo; strip the old demo); SEQ (the firmware and tests); DOCS (the documents) |
| Relates to | `firmware/red-panel/rp_factory.c`, `tests/fixtures/`, `tests/native/test_factory.c`, `test_voice.c`, `test_main.c`, `tests/stubs_uiseq/test_browse.c`, `tools/render/`; ADR 0024 (partly superseded), ADR 0004, ADR 0012; SRS F1.6.13, S1.6.13.1, T1.6.13.1.e, T1.6.13.1.f, OI-39, OI-40 |

## Context

The owner pressed PLAY on a fresh project and heard the old demo groove, A01 "POSSUM STRUT", not MOTM FULL. ADR 0024 had left song mode off and kept A01 to A04, so PLAY looped A01. The owner said: "Strip all that shit out I don't like the song as a demo motm is the new demo".

The owner also ruled that content must not be hard-coded (repository `CLAUDE.md`, rule 1). The factory content is still C code in `rp_factory.c`. This change does not fix that; it must not make it worse. (Fixed on 17 Dec 2026 by ADR 0026: the content, song mode on and BPM/PAT on are now data in `data/factory/`.)

What the firmware already does, read from the code (`rp_seq.c`, `rp_ui_seq.c`):

1. With song mode on, PLAY starts at the song cursor. STOP pauses. A second STOP rewinds to row 1.
2. At the song's END the engine stops and puts the cursor on row 1. The next PLAY starts the song again.
3. While stopped, PLAY with song mode on plays the song, whatever pattern is selected.
4. Choosing a pattern while the song plays leaves the song until the next PLAY.
5. Under a host, the host's position places the song; past the END it is silent.
6. A saved project stores song mode (`rp_store.c`). Older saved projects keep their own.

## Decision

1. **Song mode is on** in the factory project (`RP.song_mode = 1` in `song()`). The song is unchanged: 19 rows, C01 to D03, END on row 19, LOOP off.
2. **A01, A02 and A03 are removed** from the factory project. Their slots are empty patterns.
3. **The MOTM loop moves from A04 to A01** by a one-line slot change (`MOTM_PAT` 3 → 0). Its content is byte-for-byte the same. No new pattern-building code is written.
4. **All 29 sounds stay**, with the same numbers and values, including the three first-pass acid sounds and the 606-style kit.
5. **Tests do not use factory content for sequencer coverage.** The removed patterns (and the old A04) are written once to plain-text fixture files under `tests/fixtures/` (`possum-strut.rpf`, `backbone.rpf`, `acid.rpf`, `motm-a04.rpf`) and loaded by a small reader in `tests/fixtures/rp_fixture.c`. The tests that used them load the fixtures.
6. No firmware file other than `rp_factory.c` changes. No DSP changes.

## Consequences

| Good | Bad or costly |
|---|---|
| PLAY on a fresh project plays MOTM FULL from row 1 and stops by itself (checked in the scripted wasm host and in `test_factory`) | PLAY ignores the selected pattern until the player turns song mode off (SEQ · SONG · F1). The manual says so in several places |
| One demo, nothing the owner rejected | Editing on GRID while the song plays edits the song's pattern, so it changes MOTM FULL |
| A DAW plays the song from its own position at its tempo | A DAW user who wants one pattern to loop must turn song mode off first. Past bar 74 the DAW hears silence |
| The sequencer coverage of the old demo patterns is kept, from fixture data | Four fixture files are new test data to maintain |
| All 29 sounds, C01 – D03 and the song render bit-identical to the last commit; the new A01 renders identical to the old A04 | Projects saved before this change keep their old A01 to A04 and song mode off. Only a fresh project shows the change |
| | The header shows `EDITED` under MOTM ACID while the song plays, because the song's bass level differs from the factory sound |
| | The factory content is still C code (`CLAUDE.md` rule 1 is broken by `rp_factory.c`, OI-40). Moving it to data files is the follow-up. Done: ADR 0026, OI-40 closed |

## What ADR 0024 still says

ADR 0024 decision 1 said "SONG mode off". Its context said "Patterns A01 to A04 stay". Both are replaced by this record. The rest of ADR 0024 (one song, MOTM FULL; LANTERN removed; BPM/PAT on; sound names unique) stays in force.

## Alternatives considered

| Alternative | Why not |
|---|---|
| Keep song mode off and put a copy of the song's first pattern on A01 | PLAY would loop one pattern, not play the demo; and it means new content code |
| Write a new A01 with a different kit and no trigs | The owner ruled out new content code; the loop moves by one slot instead |
| Keep the old patterns in the factory project but hidden | The owner asked for them to be stripped out |
| Delete the old patterns' test coverage | It would shrink the sequencer's test coverage (trig conditions, retrigs, locks, swing, FILL, per-track lengths) |
