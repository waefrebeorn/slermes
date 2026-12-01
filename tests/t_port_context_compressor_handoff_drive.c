/* Gate for the handoff-drive predicates that shipped inside src/agent/context_compressor_pure.c with no gate:
 *   _is_paraphrased_handoff_head          (#132934)
 *   is_compaction_summary_message
 *   _handoff_carries_live_user_content
 *   reference_handoff_would_drive_next_model_call   (#80622)
 * Live twin: agent/context_compressor_handoff_drive.py + ContextCompressor classmethods.
 */
#include "hermes_json.h"
#include "context_compressor_pure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

int main(void) {
    char line[1048576];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *a = json_obj_get(in, "in");
        json_t *out = NULL;
        if (!strcmp(func, "classify")) {
            char *c = cc_classify_summary_content(json_obj_get(a, "content"));
            out = c ? json_string(c) : json_null();
            free(c);
        } else if (!strcmp(func, "paraphrased_head")) {
            out = json_bool(cc_is_paraphrased_handoff_head(json_get_str(a, "text", NULL)));
        } else if (!strcmp(func, "is_summary_message")) {
            out = json_bool(cc_is_compaction_summary_message(json_obj_get(a, "message")));
        } else if (!strcmp(func, "carries_live_user_content")) {
            out = json_bool(cc_handoff_carries_live_user_content(json_obj_get(a, "message")));
        } else if (!strcmp(func, "stripped")) {
            json_t *m = json_obj_get(a, "message");
            json_t *s = cc_strip_context_summary_handoff_message(m);
            out = s ? json_copy(s) : json_null();
            if (s) json_free(s);
        } else if (!strcmp(func, "would_drive")) {
            out = json_bool(cc_reference_handoff_would_drive_next_model_call(json_obj_get(a, "messages")));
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
