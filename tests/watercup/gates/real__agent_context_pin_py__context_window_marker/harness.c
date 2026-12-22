/* gate: real__agent_context_pin_py__context_window_marker
 *
 * Fixture: {"ctx":128000,"ctx_kind":"int","cfg":null,"model":"m","base_url":"http://h",
 *           "record":{"window":128000,"model":"m","base_url":"http://h"}}
 * The record is written through the REAL recorded-resolution path (the resolver marks itself as
 * defaulting), so this measures the label against the store the resolver actually fills.
 * Cup: "m=<pinned|fallback|->;s=<suffix|->".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "noc_w6_contextpin_633375.h"

extern long mm_recorded_resolution(int (*resolve)(void *), void *arg, const char *profile_home,
                                   const char *model, const char *base_url);
extern void mm_ctx_records_clear(void);
extern void mm_mark_context_defaulted(void);

static long g_window = 0;
static int cb(void *arg) { (void)arg; mm_mark_context_defaulted(); return g_window; }

static int kind_of(json_t *spec, const char *name) {
    const char *k = spec ? json_get_str(spec, name, "int") : "int";
    if (!strcmp(k, "bool")) return W6_CP_BOOL;
    if (!strcmp(k, "float")) return W6_CP_FLOAT;
    if (!strcmp(k, "str")) return W6_CP_STR;
    if (!strcmp(k, "none")) return W6_CP_NONE;
    return W6_CP_INT;
}

static const char *or_dash(const char *s) { return (s && *s) ? s : "-"; }

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness context_window_marker <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("context_window_marker");
        json_t *spec = json_parse(argv[i], NULL);
        mm_ctx_records_clear();
        json_t *rec = spec ? json_obj_get(spec, "record") : NULL;
        if (rec && rec->type == JSON_OBJECT) {
            g_window = (long)json_get_num(rec, "window", 0);
            mm_recorded_resolution(cb, NULL, "", json_get_str(rec, "model", ""), json_get_str(rec, "base_url", ""));
        }
        char cv[64] = "", pv[64] = "";
        json_t *c = spec ? json_obj_get(spec, "ctx") : NULL;
        json_t *cfg = spec ? json_obj_get(spec, "cfg") : NULL;
        if (c && c->type == JSON_NUMBER) snprintf(cv, sizeof cv, "%.0f", c->num_val);
        else if (c && c->type == JSON_STRING) snprintf(cv, sizeof cv, "%s", c->str_val);
        else if (c && c->type == JSON_BOOL) snprintf(cv, sizeof cv, "%s", c->bool_val ? "true" : "false");
        if (cfg && cfg->type == JSON_NUMBER) snprintf(pv, sizeof pv, "%.0f", cfg->num_val);
        else if (cfg && cfg->type == JSON_STRING) snprintf(pv, sizeof pv, "%s", cfg->str_val);

        const char *model = json_get_str(spec, "model", "");
        const char *url = json_get_str(spec, "base_url", "");
        const char *mk = w6_contextpin_633375_context_window_marker(kind_of(spec, "ctx_kind"), cv,
                                                                    kind_of(spec, "cfg_kind"), pv, model, url);
        const char *sx = w6_contextpin_633375_context_window_suffix(kind_of(spec, "ctx_kind"), cv,
                                                                    kind_of(spec, "cfg_kind"), pv, model, url);
        char buf[128];
        snprintf(buf, sizeof buf, "m=%s;s=%s", or_dash(mk), or_dash(sx));
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        mm_ctx_records_clear();
        json_free(spec);
        WCUP_END("context_window_marker");
    }
    return 0;
}
