#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w6_runvoice_5cc499.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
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
        if (!strcmp(func, "voice_key")) {
            const char *pv = json_get_str(in, "platform", "");
            const char *cid = json_get_str(in, "chat_id", "");
            json_t *pf = json_obj_get(in, "profile");
            const char *profile = (pf && pf->type == JSON_STRING) ? pf->str_val : NULL;
            char *k = w6_runvoice_5cc499_voice_key(pv, cid, profile);
            out = json_string(k ? k : "");
            w6_runvoice_5cc499_free_str(k);
        } else if (!strcmp(func, "is_legacy")) {
            out = json_bool(w6_runvoice_5cc499_is_legacy_voice_key(json_get_str(in, "key", "")) ? 1 : 0);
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
