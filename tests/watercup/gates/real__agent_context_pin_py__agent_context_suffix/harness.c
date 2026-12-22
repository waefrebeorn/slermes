/* gate: real__agent_context_pin_py__agent_context_suffix
 *
 * Fixture: {"compressor": {...} | null, "agent": {...}, "record": {...} | null}.
 * The compressor block mirrors the reference's getattr() world: a key that is ABSENT is a different
 * answer from a key whose value is null. Cup: "m=<pinned|fallback|->".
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
    json_t *k = spec ? json_obj_get(spec, name) : NULL;
    if (!k || k->type == JSON_NULL) return W6_CP_MISSING;   /* absent key == attribute missing */
    const char *s = k->type == JSON_STRING ? k->str_val : "int";
    if (!strcmp(s, "bool")) return W6_CP_BOOL;
    if (!strcmp(s, "float")) return W6_CP_FLOAT;
    if (!strcmp(s, "str")) return W6_CP_STR;
    if (!strcmp(s, "none")) return W6_CP_NONE;
    if (!strcmp(s, "missing")) return W6_CP_MISSING;
    return W6_CP_INT;
}

static void num_or_str(json_t *o, const char *name, char *buf, size_t n) {
    buf[0] = '\0';
    json_t *v = o ? json_obj_get(o, name) : NULL;
    if (!v) return;
    if (v->type == JSON_NUMBER) snprintf(buf, n, "%.0f", v->num_val);
    else if (v->type == JSON_STRING) snprintf(buf, n, "%s", v->str_val);
    else if (v->type == JSON_BOOL) snprintf(buf, n, "%s", v->bool_val ? "true" : "false");
}

/* Attribute semantics: a key present with null is None, an absent key is NULL (missing). */
static const char *attr(json_t *o, const char *name) {
    json_t *v = o ? json_obj_get(o, name) : NULL;
    if (!v || v->type == JSON_NULL) return NULL;
    return v->type == JSON_STRING ? v->str_val : NULL;
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness agent_context_suffix <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("agent_context_suffix");
        json_t *spec = json_parse(argv[i], NULL);
        mm_ctx_records_clear();
        json_t *rec = spec ? json_obj_get(spec, "record") : NULL;
        if (rec && rec->type == JSON_OBJECT) {
            g_window = (long)json_get_num(rec, "window", 0);
            mm_recorded_resolution(cb, NULL, "", json_get_str(rec, "model", ""), json_get_str(rec, "base_url", ""));
        }
        json_t *cj = spec ? json_obj_get(spec, "compressor") : NULL;
        w6_cp_compressor comp;
        memset(&comp, 0, sizeof comp);
        int have = cj && cj->type == JSON_OBJECT;
        if (have) {
            char *bufs[2] = {NULL, NULL};
            comp.pin_kind = kind_of(cj, "pin_kind");
            static char pinbuf[64], winbuf[64], ownwbuf[64];
            num_or_str(cj, "pin", pinbuf, sizeof pinbuf);
            comp.pin = pinbuf;
            comp.window_kind = kind_of(cj, "window_kind");
            num_or_str(cj, "window", winbuf, sizeof winbuf);
            comp.window = winbuf;
            comp.model = attr(cj, "model");
            comp.provider = attr(cj, "provider");
            comp.base_url = attr(cj, "base_url");
            json_t *own = json_obj_get(cj, "own");
            if (own && own->type == JSON_ARRAY && own->c.count == 3) {
                comp.own_present = 1;
                comp.own_model = own->c.items[0]->type == JSON_STRING ? own->c.items[0]->str_val : NULL;
                comp.own_base_url = own->c.items[1]->type == JSON_STRING ? own->c.items[1]->str_val : NULL;
                json_t *w = own->c.items[2];
                const char *ok = json_get_str(cj, "own_window_kind", "int");
                if (w->type == JSON_NUMBER && !strcmp(ok, "float")) {
                    comp.own_window_kind = W6_CP_FLOAT; snprintf(ownwbuf, sizeof ownwbuf, "%.1f", w->num_val);
                } else if (w->type == JSON_NUMBER) { comp.own_window_kind = W6_CP_INT; snprintf(ownwbuf, sizeof ownwbuf, "%.0f", w->num_val); }
                else if (w->type == JSON_STRING) { comp.own_window_kind = W6_CP_INT; snprintf(ownwbuf, sizeof ownwbuf, "%s", w->str_val); }
                else comp.own_window_kind = W6_CP_MISSING;
                comp.own_window = ownwbuf;
            }
            (void)bufs;
        }
        json_t *aj = spec ? json_obj_get(spec, "agent") : NULL;
        w6_cp_agent ag;
        memset(&ag, 0, sizeof ag);
        ag.compressor = have ? &comp : NULL;
        static char apin[64];
        ag.pin_kind = kind_of(aj, "pin_kind");
        num_or_str(aj, "pin", apin, sizeof apin);
        ag.pin = apin;
        ag.model = attr(aj, "model");
        ag.provider = attr(aj, "provider");
        ag.base_url = attr(aj, "base_url");

        /* Bracketed so a MISSING leading space is visible: " (fallback)" != "(fallback)". */
        const char *sx = w6_contextpin_633375_agent_context_suffix(&ag);
        char buf[64];
        snprintf(buf, sizeof buf, "s=[%s]", sx ? sx : "");
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        mm_ctx_records_clear();
        json_free(spec);
        WCUP_END("agent_context_suffix");
    }
    return 0;
}
