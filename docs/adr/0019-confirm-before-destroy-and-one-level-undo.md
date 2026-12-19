# ADR 0019 – Confirm before destroying, and one level of undo

> **Summary.** CLEAR, PASTE, NO LOCK, song DELETE and the router CLEAR / CLR ALL ask "SURE?" and run on a second press within 3 s. One UNDO restores the state before the last one.

| | |
|---|---|
| Status | accepted (for edits inside one pattern and the song list; song-wide actions: ADR 0028) |
| Date | 2026-12-16 |
| Deciders | UI-SEQ; found by the UI review (R05) |
| Relates to | `rp_ui_seq.c`, `rp_ui_matrix.c`; S3.4.4.1, S3.4.4.2; REQ-UI-023, REQ-UI-029; NFR-A11Y-012; OI-23 |

## Context

A single press could erase a track. NFR-A11Y-012 asks for a deliberate second gesture. A confirmation alone still costs work after a wrong second press, and a player with a tremor can confirm by accident.

## Decision

A first press arms the action and shows SURE? in the legend strip; a second press within 3 s runs it; any other control cancels. Before it runs, the UI saves the previous pattern or song in one UNDO buffer. UNDO restores it. UNDO writes `RP.pat` and `RP.song` from the UI flow, without `bulk_begin` / `bulk_end` (a debt, OI-23).

## Consequences

| Good | Bad or costly |
|---|---|
| No lost work; works with one control at a time, with no pads | One level only; the buffer is lost at restart |
| Covered by `test_uiseq` and `nopads.json` | The restore bypasses the clean edit API until `rp_edit_restore_*` exists |

## Alternatives considered

| Alternative | Why not |
|---|---|
| A modal dialog | Needs a pointer or more buttons; hard without pads |
| Hold to confirm | A held gesture is an accessibility barrier (NFR-A11Y-011) |
| Unlimited undo | Memory: patterns are large and everything is static |

## Addendum 19 Dec 2026 (ADR 0028)

The owner asked for "a warning and a hold to confirm button" for clearing all patterns and tracks of a song. ADR 0028 adds a warning panel with a 1.5 s hold for every song-wide destructive action (NEW, LOAD over unsaved changes, SAVE AS over a slot, CLEAR ALL PATTERNS, CLEAR ALL TRACKS). The objection above (a held gesture is a barrier, NFR-A11Y-011) is met there by an equivalent without a hold: DATA turned right until the bar is full, then one press. The actions of this ADR keep SURE? + UNDO, unchanged, as the owner's request said; whether to bring them under the hold too is SRS OI-46.
