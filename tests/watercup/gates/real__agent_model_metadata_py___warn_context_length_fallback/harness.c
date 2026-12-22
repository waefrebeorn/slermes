/* gate: real__agent_model_metadata_py___warn_context_length_fallback
 *
 * Fixture: {"recording":true|false, "calls":[["model","url"],...]}.
 * Cup: one N (new warning) / D (deduped) per call, then ";seen=<n>;flag=<0|1>".
 *
 * seen proves the dedupe really happened, and flag proves mark_context_defaulted() ran even for a
 * DEDUPED call -- the label must say "fallback" on every defaulted resolution, not only the first.
 * With recording=false there is no active recorder, so marking must be a no-op (flag stays 0).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern void mm_warn_context_length_fallback(const char *model, const char *base_url);
extern void mm_context_push_defaulted(int *flag);
extern void mm_context_pop_defaulted(void);
extern size_t mm_fallback_warned_size(void);
extern void mm_fallback_warned_clear(void);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness _warn_context_length_fallback <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_warn_context_length_fallback");
        json_t *spec = json_parse(argv[i], NULL);
        mm_fallback_warned_clear();
        int flag = 0;
        int recording = spec && json_obj_get(spec, "recording") &&
                        json_obj_get(spec, "recording")->type == JSON_BOOL &&
                        json_obj_get(spec, "recording")->bool_val;
        if (recording) mm_context_push_defaulted(&flag);
        char seq[128] = "";
        json_t *calls = spec ? json_obj_get(spec, "calls") : NULL;
        for (size_t q = 0; calls && q < calls->c.count; q++) {
            json_t *c = calls->c.items[q];
            size_t before = mm_fallback_warned_size();
            mm_warn_context_length_fallback(c->c.items[0]->str_val, c->c.items[1]->str_val);
            size_t after = mm_fallback_warned_size();
            strncat(seq, after > before ? "N" : "D", sizeof seq - strlen(seq) - 1);
        }
        if (recording) mm_context_pop_defaulted();
        char buf[256];
        snprintf(buf, sizeof buf, "%s;seen=%zu;flag=%d", seq, mm_fallback_warned_size(), flag);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        mm_fallback_warned_clear();
        json_free(spec);
        WCUP_END("_warn_context_length_fallback");
    }
    return 0;
}
