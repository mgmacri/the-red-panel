/* SPDX-License-Identifier: GPL-3.0-or-later
 * UI-SEQ private build only: a pass-through stand-in for rp_comp.c while FX's is not there. */
#include "rp.h"
void  rp_comp_init(float sr) { (void)sr; }
void  rp_comp_process(float *l, float *r, int frames) { (void)l; (void)r; (void)frames; }
float rp_comp_gr_db(void) { return 0.0f; }
