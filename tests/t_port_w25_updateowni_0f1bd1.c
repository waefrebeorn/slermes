/* JSON-lines harness for the w25_updateowni_0f1bd1 gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w25_updateowni_0f1bd1.h"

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
        json_t *in, *out;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "install_key")) {
            const json_t *p = json_obj_get(in, "path");
            out = w25_updateowni_0f1bd1_install_key(p && p->type == JSON_STRING ? p->str_val : "");
        } else if (!strcmp(func, "owning_root")) {
            out = w25_updateowni_0f1bd1_owning_root(json_obj_get(in, "diag"));
        } else if (!strcmp(func, "pm_owner")) {
            out = w25_updateowni_0f1bd1_pm_owner(json_obj_get(in, "diag"));
        } else if (!strcmp(func, "retarget")) {
            out = w25_updateowni_0f1bd1_retarget(json_obj_get(in, "req"));
        } else if (!strcmp(func, "constants")) {
            out = w25_updateowni_0f1bd1_constants();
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
