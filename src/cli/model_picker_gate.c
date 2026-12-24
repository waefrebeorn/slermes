/* Gate-support port: _compute_model_picker_viewport @ hermes_cli/cli_model_switch_mixin.py
 * Pure: resolve (scroll_offset, visible) for the /model picker. Returns "offset,visible". */
#include <stdlib.h>
#include <stdio.h>
#include "slermes_json.h"

static long jlong(const json_t *fx, const char *k, long dflt) {
    const json_t *v = (fx && fx->type == JSON_OBJECT) ? json_obj_get(fx, k) : NULL;
    if (v && v->type == JSON_NUMBER) return (long)v->num_val;
    if (v && v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    return dflt;
}

char *cc_model_picker_viewport_json(const json_t *fx) {
    long selected = jlong(fx, "selected", 0);
    long scroll_offset = jlong(fx, "scroll_offset", 0);
    long n = jlong(fx, "n", 0);
    long term_rows = jlong(fx, "term_rows", 0);
    long reserved_below = jlong(fx, "reserved_below", 6);
    long panel_chrome = jlong(fx, "panel_chrome", 6);
    long min_visible = jlong(fx, "min_visible", 3);

    long max_visible = term_rows - reserved_below - panel_chrome;
    if (max_visible < min_visible) max_visible = min_visible;

    long off, vis;
    if (n <= max_visible) {
        off = 0; vis = n;
    } else {
        vis = max_visible;
        if (selected < scroll_offset) {
            scroll_offset = selected;
        } else if (selected >= scroll_offset + vis) {
            scroll_offset = selected - vis + 1;
        }
        off = scroll_offset;
        long cap = n - vis;
        if (off > cap) off = cap;
        if (off < 0) off = 0;
    }
    char buf[64];
    snprintf(buf, sizeof buf, "%ld,%ld", off, vis);
    return strdup(buf);
}
