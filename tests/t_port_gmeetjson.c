#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "noc_gmeetjson.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

/* Materialise the fixture's file under .testbin/ before reading it. The oracle
 * writes the identical file, so both sides see the same bytes. */
static void prepare_file(const char *name, int create, const char *content, int bom) {
    char path[1024];
    snprintf(path, sizeof(path), ".testbin/%s", name);
    if (!create) { remove(path); return; }
    FILE *f = fopen(path, "wb");
    if (!f) return;
    if (bom) {
        const unsigned char b[3] = {0xEF, 0xBB, 0xBF};
        fwrite(b, 1, 3, f);
    }
    fwrite(content, 1, strlen(content), f);
    fclose(f);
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

        if (!strcmp(func, "read_json")) {
            const char *name = json_get_str(in, "path", "");
            int create = json_get_bool(in, "create", true) ? 1 : 0;
            int bom = json_get_bool(in, "bom", false) ? 1 : 0;
            const char *content = json_get_str(in, "content", "");
            prepare_file(name, create, content, bom);
            char path[1024];
            snprintf(path, sizeof(path), ".testbin/%s", name);
            out = gmeetjson_read_json(path);
            if (!out) out = json_null();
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
