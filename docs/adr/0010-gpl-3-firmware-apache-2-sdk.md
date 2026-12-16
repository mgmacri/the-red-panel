# ADR 0010 – GPL-3.0-or-later firmware against an Apache-2.0 SDK

> **Summary.** THE RED PANEL is licensed GPL-3.0-or-later. It is built against the VIBE FM SDK, which is Apache-2.0 and stays unmodified.

| | |
|---|---|
| Status | accepted |
| Date | 2026-12-16 |
| Deciders | Integrator; Owner (product decision) |
| Relates to | `firmware.json`; SPDX lines; NFR-COMP-002; NFR-COMP-003; CON-011 |

## Context

The SDK says a firmware is its author's, under any licence. The owner chose GPL-3.0-or-later (`firmware.json`). The largest open firmware for the platform (OberVave) is GPL-3.0 too. Apache-2.0 code can be combined into a GPL-3.0 work. The instrument is inspired by commercial products whose names are trademarks.

## Decision

We will put `SPDX-License-Identifier: GPL-3.0-or-later` at the top of every source file and ship the GPL text. The SDK is linked in unmodified; `sdk/` is a link and is not in our repository. The one file derived from SDK source, the generated test shim `tests/native/vd_native.c`, carries the SDK's Apache-2.0 notice. We write 'built with the VIBE FM SDK' and never 'VIBE FM compatible'. Product names appear only as inspirations in comments and documents – never in the product name, on the screen, in parameter names or in the icon.

## Consequences

| Good | Bad or costly |
|---|---|
| Others can study and improve the instrument; improvements stay open | Not usable inside closed products |
| Compatible direction: Apache-2.0 into GPL-3.0 | Our code could not be taken into the Apache-2.0 SDK without relicensing |
| Clear rule for names keeps us clear of trademark trouble | The manual must describe sounds without leaning on brand names in headings |
| We may learn from the GPL-3.0 reference firmware's structure | Copying its code would be allowed by licence but is against working agreement 7 (be original) |

## Alternatives considered

| Alternative | Why not |
|---|---|
| MIT or Apache-2.0 for the firmware | The owner's choice is copyleft |
| GPL-2.0-only | Not compatible with Apache-2.0 |
| Closed source | Against the owner's choice; no benefit for a challenge entry |

Not legal advice. If the firmware is ever sold or bundled, have the licence position checked.
