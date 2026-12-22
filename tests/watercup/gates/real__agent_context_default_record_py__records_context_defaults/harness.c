/* gate: real__agent_context_default_record_py__records_context_defaults
 *
 * Fixture: {"mode":"known|default|nested_default|nested_known","window":N,"inner_window":M,
 *           "model":"m","base_url":"http://h"}.
 * Cup: "ret=<n>;last=<n|None>;recorded=<0|1>;outer=<0|1>" where `outer` is the flag seen by an
 * enclosing resolution (nested modes only).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern long mm_recorded_resolution(int (*resolve)(void *), void *arg, const char *profile_home,
                                   const char *model, const char *base_url);
extern long mm_last_defaulted_context_length(void);
extern int mm_was_context_defaulted(long ctx, const char *profile_home, const char *model, const char *base_url);
extern void mm_ctx_records_clear(void);
extern void mm_mark_context_defaulted(void);
extern void mm_context_push_defaulted(int *flag);
extern void mm_context_pop_defaulted(void);

static json_t *g_spec = NULL;
static const char *mode(void) { return g_spec ? json_get_str(g_spec, "mode", "") : ""; }

static int cb_inner(void *arg) {
    (void)arg;
    if (strcmp(mode(), "nested_default") == 0) mm_mark_context_defaulted();
    return (long)json_get_num(g_spec, "inner_window", 0);
}

static int cb_outer(void *arg) {
    (void)arg;
    if (strcmp(mode(), "nested_default") == 0 || strcmp(mode(), "nested_known") == 0)
        return (int)mm_recorded_resolution(cb_inner, NULL, "", "inner", "http://i");
    if (strcmp(mode(), "default") == 0) mm_mark_context_defaulted();
    return (int)json_get_num(g_spec, "window", 0);
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness records_context_defaults <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("records_context_defaults");
        g_spec = json_parse(argv[i], NULL);
        mm_ctx_records_clear();
        const char *model = json_get_str(g_spec, "model", "");
        const char *url = json_get_str(g_spec, "base_url", "");

        int outer_flag = 0;
        mm_context_push_defaulted(&outer_flag);       /* an enclosing resolution */
        long ret = mm_recorded_resolution(cb_outer, NULL, "", model, url);
        mm_context_pop_defaulted();

        long last = mm_last_defaulted_context_length();
        int recorded = mm_was_context_defaulted(ret, "", model, url);
        char buf[128];
        if (last >= 0) snprintf(buf, sizeof buf, "ret=%ld;last=%ld;recorded=%d;outer=%d", ret, last, recorded, outer_flag);
        else snprintf(buf, sizeof buf, "ret=%ld;last=None;recorded=%d;outer=%d", ret, recorded, outer_flag);
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        mm_ctx_records_clear();
        json_free(g_spec);
        g_spec = NULL;
        WCUP_END("records_context_defaults");
    }
    return 0;
}
