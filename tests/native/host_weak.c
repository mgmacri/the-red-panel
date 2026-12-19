/* SPDX-License-Identifier: GPL-3.0-or-later
 * The host's storage and log functions for native tests that link rp_factory.c (and so rp_store.c, ADR 0026) but do
 * not test storage: an empty store. Weak, so a test that does test storage (test_store) defines its own.
 * tests/native/run.sh adds this file by itself whenever rp_factory.c is linked. */
#include <stdio.h>
#include "vibe.h"
__attribute__((weak)) int vibe_store_write(const char *n, const void *d, int b) { (void)n; (void)d; (void)b; return -1; }
__attribute__((weak)) int vibe_store_read(const char *n, void *d, int m) { (void)n; (void)d; (void)m; return -1; }
__attribute__((weak)) int vibe_store_size(const char *n) { (void)n; return -1; }
__attribute__((weak)) int vibe_store_delete(const char *n) { (void)n; return -1; }
__attribute__((weak)) void vibe_log(const char *t) { fprintf(stderr, "vibe_log: %s\n", t); }
__attribute__((weak)) uint64_t vibe_frames(void) { return 0; }
/* rp_store.c's autosave asks the editor whether anything changed; a test that does not link rp_edit.c has no edits */
__attribute__((weak)) int  rp_edit_dirty(void) { return 0; }
__attribute__((weak)) void rp_edit_clean(void) {}
__attribute__((weak)) uint32_t rp_edit_changes(void) { return 0; }
__attribute__((weak)) void rp_edit_touch_view(void) {}
