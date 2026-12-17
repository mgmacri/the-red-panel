# ADR 0024 – One factory demo song (MOTM FULL)

> **Summary.** The factory project has one demo song: MOTM FULL, on song rows 1 to 19, with its END on row 19. LANTERN is removed. BPM/PAT is on in the factory project, so MOTM FULL plays at 95.9 BPM with no extra key.

| | |
|---|---|
| Status | accepted; decision 1's "SONG mode off" and the context's "Patterns A01 to A04 stay" are superseded by [ADR 0025](0025-motm-full-is-the-demo-song-mode-on.md) (song mode on; A01 to A03 removed; the MOTM loop moved to A01) |
| Date | 2026-12-17 |
| Deciders | Owner (one song, MOTM FULL); SEQ (the firmware); DOCS (the documents) |
| Relates to | `rp_factory.c`, `tests/native/test_factory.c`; F1.6.5 (now `deferred`), S1.6.7.3, T1.6.7.3.e, S5.3.1.2, T5.3.1.2.e; OI-34 (closed); ADR 0004, ADR 0012, ADR 0023 |

## Context

The owner's decision, 17 Dec 2026: "Remove all other demo songs." Keep MOTM FULL. Remove LANTERN: its song rows, its patterns and the sounds only it used. Patterns A01 to A04 stay.

Before this change the factory project had two songs in one song table. LANTERN was on rows 1 to 7, with the END on row 7. MOTM FULL was on rows 8 to 26. There is only one END. So to hear MOTM FULL, the player had to select row 08, press F5 BPM/PAT, and must not press STOP twice (that rewinds to row 1, which was LANTERN). The host could not reach row 8 at all (OI-34).

LANTERN used factory sounds 23 to 29 (0-based; 24 to 30 in the manual) and patterns B01 to B07. The 606-style kit came after them, at 30 to 35.

The architecture said factory sound ids are permanent. We checked what stores a sound id:

1. A pattern keeps full copies of its eight sounds (ADR 0004).
2. A saved project stores each sound's parameters and its name, not an id (`rp_store.c`, ADR 0012).
3. The browse finds a track's sound by its name (`rp_ui.c`, `sound_find`). Its index is a RAM cache, checked by name.
4. The DAW map has no sound ids.

So nothing that lasts stores a sound's place in the pool. Version 0.1.0 has not shipped.

## Decision

1. **Song.** The song table holds MOTM FULL only: 19 rows, C01 to D03, END on row 19, LOOP off, SONG mode off. A fresh project plays it from row 1 and stops by itself. STOP twice rewinds to its start.
2. **Patterns.** B01 to B07 are removed. Their slots are empty, like any untouched pattern.
3. **Sounds.** The seven LANTERN sounds are deleted. The kit moves from 30 – 35 to 23 – 28 (24 – 29 in the manual). The pool has 29 sounds. Sound names must stay unique, because the name is the key.
4. **Tempo.** BPM/PAT (tempo per pattern) is on in the factory project. Each pattern plays at its stored tempo. A01 and A02 store 108, the same as the project tempo, so they sound as before. A03 now plays at its own 126 by default (it was 108 unless BPM/PAT was pressed). A04 and MOTM FULL play at 95.9.

## Consequences

| Good | Bad or costly |
|---|---|
| To hear the song: SONG tab, F1 SONG, PLAY. No row to pick, no BPM/PAT, no STOP warning | LANTERN is gone from the instrument; git history and `notes/demo-song.md` keep it |
| The host can play the song from the start (OI-34 closed) | A03 now plays at 126 by default instead of 108. This is its written tempo, but it is a change |
| One END rule, easy to explain | With BPM/PAT on, the DAW `tempo` parameter changes nothing until BPM/PAT is turned off |
| All remaining sounds, A01 – A04 and C01 – D03 render bit-identical to before (checked against the last commit) | Notes and tools that name sounds 30 – 35 or rows 8 – 26 are out of date until updated |
| No sound id was ever saved, so no saved project breaks | The rule "factory sound ids are permanent" is replaced by "factory sound names are unique" |

## Alternatives considered

| Alternative | Why not |
|---|---|
| Keep the sound slots 23 – 29 as unused placeholders | Nothing persistent uses the ids, so placeholders would only add seven dead sounds to the browse |
| Keep MOTM FULL on rows 8 – 26 with empty rows before it | The song would start on silence from row 1, and STOP twice would still rewind to the wrong place |
| Leave BPM/PAT off and set the project tempo to 95.9 | A01 and A02 were written for 108 and would play slower |
