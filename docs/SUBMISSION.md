# Submission checklist – VIBE Box Challenge (deadline 27 Dec 2026, 23:59 CET)

> **Summary.** The rules page (read 2026-12-16) asks for six things. Four are met now. Two need the owner's accounts:
> a public GitHub repository with a release, and the hub's "Submit a firmware" form. Entries can be updated until
> the deadline; the last version counts. Voting runs 28 Dec – 10 Jan, winners on 11 Jan 2027.

## Rule by rule

| # | Rule (section 04 / 05) | Status | Evidence / what is left |
|---|---|---|---|
| 1 | Built with the VIBE FM SDK | **met** | `firmware/red-panel/`, builds with `sh tools/build.sh` (Zig 0.13.0). |
| 2 | Runs in the VIBE FM Playground and plugin without crashing in normal use | **partly checked** | `vibe-check` PASSED; 60 s random-event fuzz clean; boots and draws in the SDK's browser emulator (2026-12-16, no page errors; the only 404s are optional icon, seed and Editor-page files). **Not yet tried in the hub's Playground or the VIBE FM VST plugin.** Owner: drop `dist/red-panel-vibe.zip` on the plugin window and play for ten minutes. |
| 3 | Uses at least one or two things the FM-1 cannot do | **met** | 480 × 320 colour screen with touch, 16 pads (trigs, matrix routes), four encoders plus A / B / DATA, the DAW's song position, loops and tempo, host parameters and mixer. It does **not** use the audio inputs or CV. Do not claim them. |
| 4 | Yours; no rights problems | **met** | Mascot, icon and all code are original. The mascot (redrawn 18 Dec 2026, ADR 0027, and changed the same day at the owner's request: the side view kept, the open mouth made see-through, ADR 0027 addenda) is our own drawing, made as text in `data/art/possum/`; a photograph the owner showed was used only as a reference for anatomy and mood, nothing was traced or taken from it. Inspirations are named as inspirations only (`NOTICE`). No samples. |
| 5 | Source published under an OSI licence by the deadline | **met** (19 Dec 2026: public at https://github.com/mgmacri/the-red-panel) | GPL-3.0-or-later: `LICENSE` and `NOTICE` added 2026-12-16; every source file has an SPDX header. Needs the public repo. |
| 6 | Public GitHub repo, a release with the `.wasm` (+ screenshot), name, one-line description, features used | **repo done; release and hub form are the owner's** | Texts below. The cloud session has no working GitHub login. |

## Texts to paste

**Name:** THE RED PANEL

**One line:** A West Coast voice for VIBE FM: harmonic oscillator, slow-vactrol low pass gate, an 8 × 8 pad-toggled matrix, a Digitakt-style sequencer with song mode, a spring reverb and an LA-2A-style leveller. 30 factory sounds (29 and INIT) and 20 factory patterns: a measured acid / MOTM patch with true additive sawtooth partials; MOTM FULL, a 3 minute 5 second demo song of a whole reference segment, its filter sweep written into the notes' velocities; and a 606-style drum kit built from the instrument's own modules: the additive oscillator, a per-voice noise source modelled on the Buchla 266's noise outputs and a function generator modelled on one channel of the Buchla 281e (no samples). Each voice has 57 parameters.

**VIBE features used:** 480 × 320 screen with touch and tappable tabs; 16 RGB pads (trigs, route toggles, patterns, mutes); four encoders, A, B and DATA; FOCUS (everything reachable with one knob and one button, no pads needed); the DAW's song position, loops and tempo; host parameters, mixer and the Editor; project storage; MIDI (bend, pressure, CC, pedal); two-flow audio.

**Factory content (for the description):** 30 sounds (29 and INIT, the plain init sound); 20 patterns (A01, a one-bar loop for sweeping by hand, and C01 to D03); one demo, the 19-row song MOTM FULL. Song mode is on in a fresh project: press PLAY and it plays from row 1 at its own tempo and stops by itself. In a fresh project only. All of it was checked by measurement and by tests; nobody has listened to it yet, so the description makes no claim about how it sounds.

**Release files:** `red-panel-vibe.zip` (the Vibe; drop it on the VIBE FM VST window), `red-panel.wasm`, `icon.png` / a screenshot from `docs/img/manual/`.

## Steps for the owner

1. Create a public GitHub repo; push the contents of `dist/red-panel.bundle` (`git clone red-panel.bundle red-panel`, then add your remote and push).
2. Create a release, attach `build/red-panel.zip` and `.wasm`, and a screenshot.
3. Hub: **Submit a firmware** → device **VIBE FM** → tick **Enter it in the VIBE Box Challenge**; paste the texts above.
4. Mail zven@thefirmwarehub.com first if anything is unclear (the page says to ask before you start).
5. Optional but recommended (UI-GUIDE): a 60-second video, linked as `"video"` in `fmhub.json`.

## Good to know

- Up to three entries per person. Entries can be updated until the deadline.
- The prize is a developer kit with no sound card: a USB audio interface is needed.
- You allow the hub to show, play and feature the Vibe (with your name) in videos, posts and the crowdfunding campaign.
- Voting needs hub accounts with double opt-in; do not buy or fake votes.
