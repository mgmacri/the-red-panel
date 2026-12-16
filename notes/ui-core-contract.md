# UI-CORE – contract notes (rp_ui.h / rp.h)

1. **Helpers other pages want** – exported from rp_ui.c but not in rp_ui.h (rp_ui_pages.c and rp_ui_seq.c declare them
   locally): `unsigned rpui_ms(void)`, `int rpui_blink(void)` (1.25 Hz, audio time), `int rpui_steps(int slot, float turn)`
   (whole detents from fractional turns), `void rpui_trig(int down)`, `void rpui_fill(int on)`,
   `void rpui_mute_toggle(int track)`, `char *rpui_app(char *d, const char *s)`. Suggest adding them to rp_ui.h.
2. **rpw_possum box** – rp_ui.h does not say what (x, y, h) mean. I use ART's definition: top-left, width 1.1·h, sits on
   the bottom edge.
3. **RP.keys.preset → voice** – there is no command for "preset voltage selected" (`rp_voice_preset` is [A]). The UI only
   writes `RP.keys.preset`; the voice / keys module must read it each chunk.
4. **OCT −/+** – rp_ui_event handles them (RP.keys.octave ±1, toast) and returns 1; main.c also has code for them that
   is therefore never reached (harmless, but only one of the two should own it).
5. **rpui_param_turn on stepped parameters** uses one shared remainder (reset when the parameter changes), so
   fractional touch drags still step choices.
6. `rp_page.event` is called for button releases too. `rpui_goto()` releases what the core holds (pad notes, STRIKE,
   FILL) and clears the overview; it does not touch `UI.held_step` (so a held step's locks can be edited on SOUND / GATE).
7. Header tap zone: x 104–255, y < 40 = next track. Tab fields: `fw = 466 / n; x = 10 + i·fw; w = fw − 6` (README geometry).
