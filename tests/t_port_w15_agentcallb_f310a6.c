/* Port gate harness for tui_gateway/agent_callbacks.py (gate w15_agentcallb_f310a6). */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w15_agentcallb_f310a6.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}

static const char *jstr(json_t *in, const char *k, const char *def) {
    return json_get_str(in, k, def);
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
        char *tmp = NULL;
        if (!strcmp(func, "skills")) {
            out = w15_agentcallb_f310a6_parse_tui_skills_env(jstr(in, "raw", ""));
        } else if (!strcmp(func, "preview")) {
            tmp = w15_agentcallb_f310a6_preview_tool_result_preview(
                jstr(in, "name", ""), jstr(in, "result", ""));
            out = json_string(tmp ? tmp : "");
        } else if (!strcmp(func, "history")) {
            out = w15_agentcallb_f310a6_preview_restart_history(
                json_obj_get(in, "messages"),
                (int)json_get_num(in, "max_messages", 24.0),
                (int)json_get_num(in, "max_tool_chars", 1200.0));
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
        free(tmp);
        json_free(out);
        json_free(in);
    }
    return 0;
}
