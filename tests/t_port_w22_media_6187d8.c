/* JSON-lines harness for the w22_media_6187d8 gate.
 * One request object per stdin line; one response object per line carrying the
 * computed "out" plus every input key echoed back. Missing keys never crash. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w22_media_6187d8.h"
#include "persistence/sqlite/conversation/_store/media.c"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[65536];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        json_t *in, *out = NULL;
        const char *func;
        if (!strchr(line, '{')) continue;
        in = json_parse(line, NULL);
        if (!in) continue;
        func = json_get_str(in, "func", "");
        if (!strcmp(func, "prefix")) {
            out = json_string(w22_media_6187d8_prefix());
        } else if (!strcmp(func, "spillover_prefix")) {
            out = json_string(w22_media_6187d8_spillover_prefix());
        } else if (!strcmp(func, "retire_media")) {
            out = w22_media_6187d8_retire_media(json_obj_get(in, "payload"),
                                                json_get_str(in, "request_id", NULL),
                                                json_get_str(in, "media_root", NULL));
        } else if (!strcmp(func, "spillover_records")) {
            out = w22_media_6187d8_spillover_records(json_obj_get(in, "rows"));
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
