/* JSON-lines harness for the w24_telegramco_889ade gate.
 * One request object per stdin line; one response line carrying the computed
 * "out" plus every input key echoed back. */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w24_telegramco_889ade.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
    if (v) json_free(v);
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
        if (!strcmp(func, "mentions_other")) {
            out = w24_telegramco_889ade_mentions_other(json_obj_get(in, "adapter"),
                                                       json_obj_get(in, "msg"));
        } else if (!strcmp(func, "starts_with_other_mention")) {
            out = w24_telegramco_889ade_starts_with_other_mention(json_obj_get(in, "adapter"),
                                                                  json_obj_get(in, "msg"));
        } else if (!strcmp(func, "quoted_reply")) {
            out = w24_telegramco_889ade_quoted_reply(json_obj_get(in, "msg"));
        } else if (!strcmp(func, "group_reply_expected")) {
            out = w24_telegramco_889ade_group_reply_expected(json_obj_get(in, "chat_type"),
                                                             json_obj_get(in, "adapter"),
                                                             json_obj_get(in, "msg"));
        } else if (!strcmp(func, "group_trigger_text")) {
            out = w24_telegramco_889ade_group_trigger_text(json_obj_get(in, "adapter"),
                                                           json_obj_get(in, "msg"),
                                                           json_obj_get(in, "text"));
        } else if (!strcmp(func, "group_identity_prompt")) {
            out = w24_telegramco_889ade_group_identity_prompt(json_obj_get(in, "adapter"),
                                                              json_obj_get(in, "msg"),
                                                              json_obj_get(in, "channel_prompt"));
        } else if (!strcmp(func, "constants")) {
            out = w24_telegramco_889ade_constants();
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
        json_free(in);
    }
    return 0;
}
