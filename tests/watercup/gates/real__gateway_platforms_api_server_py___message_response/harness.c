/* gate: _message_response */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_message_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *msg = json_obj_get(fx, "message");
            static const char *safe_keys[13] = {"id", "session_id", "role", "content", "tool_call_id", "tool_calls", "tool_name", "timestamp", "token_count", "finish_reason", "reasoning", "reasoning_content", "display_kind"};
            if (msg && msg->type == JSON_OBJECT)
                for (int ki = 0; ki < 13; ki++) {
                    json_t *v = json_obj_get(msg, safe_keys[ki]);
                    if (!v || v->type == JSON_NULL) {
                        if (v && v->type == JSON_NULL) {
                            /* LIVE includes key with None value when present */
                        } else continue;
                    }
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, safe_keys[ki], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        if (v->num_val == (long long)v->num_val) snprintf(nb, sizeof(nb), "%lld", (long long)v->num_val);
                        else snprintf(nb, sizeof(nb), "%g", v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else if (v->type == JSON_BOOL) strncat(pack, v->bool_val ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NULL) strncat(pack, "None", sizeof(pack) - strlen(pack) - 1);
                    else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_message_response");
    }
    return 0;
}
