/* JSON-lines harness for the w26_profilemem_515314 gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back.
 *
 * The provider's on-disk home (<home>/<provider>/ or <home>/<provider>.json) is
 * the copy seam; what is compared here is the parsed config's value: which
 * provider name it selects and whether that name is safe as a path stem.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w26_profilemem_515314.h"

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
        if (!strcmp(func, "active_provider")) {
            out = w26_profilemem_515314_active_provider(json_obj_get(in, "config"));
        } else if (!strcmp(func, "names_external")) {
            out = w26_profilemem_515314_names_external(json_obj_get(in, "configs"));
        } else if (!strcmp(func, "constants")) {
            out = w26_profilemem_515314_constants();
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
