/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native test only (tests/stubs_uiseq/test_browse.c): the SDK's drawing, FOCUS and light calls as recording no-ops, so
 * the REAL UI core (rp_ui.c) and the real pages run on the host. Text drawn this frame is kept (nsdk_text), so a test can
 * ask what the screen says (the header's EDITED tag, the legend, the UNDO SOUND chip). FOCUS stays off (vf_event: VF_NO). */
#include <stdio.h>
#include <string.h>
#include "rp.h"
#include "vibe_gfx.h"

#define NT 512
static char     txt[NT][48];
static int      tx[NT], ty[NT], nt;
static uint64_t frames;

void nsdk_frame(void) { nt = 0; }
void nsdk_advance_ms(unsigned ms) { frames += (uint64_t)ms * 48u; }   /* RP_SR is 48 kHz in the test */
/* is this text on the screen (drawn since nsdk_frame)? Its x / y, if asked */
int nsdk_text(const char *s, int *x, int *y)
{
  for (int i = 0; i < nt; i++) if (!strcmp(txt[i], s)) { if (x) *x = tx[i]; if (y) *y = ty[i]; return 1; }
  return 0;
}

/* a text on the screen that starts with s (a toast the legend's chips shortened with a ".") */
int nsdk_text_prefix(const char *s)
{
  for (int i = 0; i < nt; i++) if (!strncmp(txt[i], s, strlen(s))) return 1;
  return 0;
}

uint64_t vibe_frames(void) { return frames; }
void vibe_label(int b, const char *t) { (void)b; (void)t; }
void vibe_led_button(int b, uint32_t c, float l) { (void)b; (void)c; (void)l; }
void vibe_led_pad(int p, uint32_t c, float l) { (void)p; (void)c; (void)l; }
void vibe_led_ring(int e, float v, int b) { (void)e; (void)v; (void)b; }
void vibe_link_encoder(int e, const char *n, const char *v) { (void)e; (void)n; (void)v; }
void vibe_link_page(const char *n) { (void)n; }

int  vf_active(void) { return 0; }
void vf_begin(void) {}
void vf_button(int id, int x, int y, int w, int h) { (void)id; (void)x; (void)y; (void)w; (void)h; }
void vf_value(int id, int x, int y, int w, int h, float *v, float lo, float hi, float st) { (void)id; (void)x; (void)y; (void)w; (void)h; (void)v; (void)lo; (void)hi; (void)st; }
void vf_encoder(int e, int x, int y, int w, int h) { (void)e; (void)x; (void)y; (void)w; (void)h; }
void vf_key(int b, int x, int y, int w, int h) { (void)b; (void)x; (void)y; (void)w; (void)h; }
void vf_end(uint32_t c) { (void)c; }
int  vf_event(const vibe_event *e, int *id) { (void)e; *id = -1; return VF_NO; }
void vf_mode(int m) { (void)m; }
void vf_clicks(int on) { (void)on; }
void vf_enable(int on) { (void)on; }

void vg_begin(uint16_t *fb) { (void)fb; }
void vg_clear(uint32_t c) { (void)c; }
void vg_rect(int x, int y, int w, int h, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
void vg_rect_a(int x, int y, int w, int h, uint32_t c, float a) { (void)x; (void)y; (void)w; (void)h; (void)c; (void)a; }
void vg_round(int x, int y, int w, int h, int r, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)r; (void)c; }
void vg_frame(int x, int y, int w, int h, int t, uint32_t c) { (void)x; (void)y; (void)w; (void)h; (void)t; (void)c; }
void vg_line(float x0, float y0, float x1, float y1, float w, uint32_t c) { (void)x0; (void)y0; (void)x1; (void)y1; (void)w; (void)c; }
void vg_circle(float cx, float cy, float r, uint32_t c) { (void)cx; (void)cy; (void)r; (void)c; }
void vg_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) { (void)x0; (void)y0; (void)x1; (void)y1; (void)x2; (void)y2; (void)c; }
void vg_controls(const char *t, const char *const *rows, int n) { (void)t; (void)rows; (void)n; }
int  vg_text_width(const char *s, int font) { (void)font; return (int)strlen(s) * 7; }
int  vg_font_height(int font) { return font == VG_BIG ? 22 : 15; }
int  vg_text(const char *s, int x, int y, int font, uint32_t c, int align)
{
  (void)c;
  int w = vg_text_width(s, font), x0 = align == VG_CENTER ? x - w / 2 : align == VG_RIGHT ? x - w : x;
  if (nt < NT) { strncpy(txt[nt], s, sizeof txt[0] - 1); txt[nt][sizeof txt[0] - 1] = 0; tx[nt] = x0; ty[nt] = y; nt++; }
  return w;
}
char *vg_itoa(int v, char *b) { sprintf(b, "%d", v); return b; }
char *vg_ftoa(float v, int dec, char *b) { sprintf(b, "%.*f", dec, (double)v); return b; }
uint32_t vg_mix(uint32_t a, uint32_t b, float t)
{
  uint32_t o = 0;
  for (int s = 0; s < 24; s += 8) { float x = (float)((a >> s) & 255), y = (float)((b >> s) & 255); o |= (uint32_t)(x + (y - x) * t) << s; }
  return o;
}
