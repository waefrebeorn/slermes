/* Harness for hermes_cli/model_retirement.py — inclusion compile.
 *
 * The two normalizers are scripted per case through `in.io` ({provider, wire}) so the table, the config key choice and
 * the notice text are what is compared -- not the alias catalog, which has its own gates.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "model_retirement.c"

typedef struct { const char *provider; const char *wire; } hio_t;

static hio_t *s_hio = NULL;
static const char *h_norm_provider(const char *p) { (void)p; return s_hio ? s_hio->provider : ""; }
static const char *h_norm_model(const char *m, const char *canon) { (void)m; (void)canon; return s_hio ? s_hio->wire : ""; }

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[262144];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *a = json_obj_get(in, "in");
        json_t *ios = a ? json_obj_get(a, "io") : NULL;
        hio_t h;
        h.provider = ios ? json_get_str(ios, "provider", "") : "";
        h.wire = ios ? json_get_str(ios, "wire", "") : "";
        s_hio = &h;
        mret_io_t io = {h_norm_provider, h_norm_model};
        json_t *out = NULL;
        if (!strcmp(func, "model_retirement")) {
            const mret_t *r = mret_model_retirement(json_get_str(a, "provider", NULL), json_get_str(a, "model", NULL), &io);
            out = r ? mret_to_json(r) : json_null();
        } else if (!strcmp(func, "find_retired_primary_model")) {
            json_t *issue = mret_find_retired_primary_model(json_obj_get(a, "config"), &io);
            out = issue ? issue : json_null();
        } else if (!strcmp(func, "format_retirement_notice")) {
            const mret_t *r = mret_model_retirement(json_get_str(a, "provider", NULL), json_get_str(a, "model", NULL), &io);
            char *t = r ? mret_format_retirement_notice(r->provider, json_get_str(a, "configured_model", ""), r) : NULL;
            out = t ? json_string(t) : json_null();
            free(t);
        } else {
            out = json_string("UNKNOWN_FUNC");
        }
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); i++) {
            const char *k = json_object_get_key_at(in, i);
            if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
            fputs(",", stdout);
            emit_key(k, json_copy(json_object_get_at(in, i)));
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
    }
    return 0;
}
