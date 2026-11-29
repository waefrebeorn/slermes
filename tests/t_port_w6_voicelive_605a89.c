#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w6_voicelive_605a89.h"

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
        json_t *empty = json_object();
        json_t *voice = json_obj_get(in, "voice");
        json_t *live = json_obj_get(in, "live");
        if (!voice) voice = empty;
        if (!live) live = empty;
        if (!strcmp(func, "voice_live_turn_note")) {
            char *s = w6_voicelive_605a89_voice_live_turn_note(json_get_str(in, "context", ""));
            out = json_string(s ? s : "");
            free(s);
        } else if (!strcmp(func, "voice_chat_mode")) {
            out = json_string(w6_voicelive_605a89_voice_chat_mode(voice));
        } else if (!strcmp(func, "live_instructions")) {
            char *s = w6_voicelive_605a89_live_instructions(live);
            out = json_string(s ? s : "");
            free(s);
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
        json_free(empty);
        json_free(in);
    }
    return 0;
}
