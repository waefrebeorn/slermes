/* t_port_whtarget.c — differential harness for gate whtarget.
 * Reads {"func":"known","name":...} or {"func":"dispatch","target":<json>},
 * emits {"func":...,"out":bool,...echoed input keys}.
 * Gate: run_one_oracle.sh whtarget oracle_whtarget.py "" \
 *   "src/gateway/webhook_targets.o lib/libjson/json.o"
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_whtarget.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

typedef struct {
    const json_t *left_core;   /* array of platform strings in the migration catalog */
    const json_t *registered;  /* array of names the plugin registry answers True for */
} whio_t;

static int h_left_core(const char *name, void *ud) {
    whio_t *w = (whio_t *)ud;
    if (!w || !w->left_core || w->left_core->type != JSON_ARRAY || !name) return 0;
    for (size_t i = 0; i < json_len(w->left_core); i++) {
        json_t *v = json_get(w->left_core, i);
        if (v && v->type == JSON_STRING && v->str_val && !strcmp(v->str_val, name)) return 1;
    }
    return 0;
}

static int h_registered(const char *name, void *ud) {
    whio_t *w = (whio_t *)ud;
    if (!w || !w->registered || w->registered->type != JSON_ARRAY || !name) return 0;
    for (size_t i = 0; i < json_len(w->registered); i++) {
        json_t *v = json_get(w->registered, i);
        if (v && v->type == JSON_STRING && v->str_val && !strcmp(v->str_val, name)) return 1;
    }
    return 0;
}

int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *out = NULL;
        if (!strcmp(func, "known")) {
            whio_t w = {json_obj_get(in, "left_core"), json_obj_get(in, "registered")};
            whtarget_io_t io = {h_left_core, h_registered, &w};
            out = json_bool((bool)whtarget_is_known_platform_ex(json_get_str(in, "name", ""), &io));
        } else if (!strcmp(func, "dispatch")) {
            whio_t w = {json_obj_get(in, "left_core"), json_obj_get(in, "registered")};
            whtarget_io_t io = {h_left_core, h_registered, &w};
            out = json_bool((bool)whtarget_is_dispatchable_target_ex(json_obj_get(in, "target"), &io));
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
