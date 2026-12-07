/* gate: _session_response */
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
        WCUP_BEGIN("_session_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *sess = json_obj_get(fx, "session");
            static const char *safe_keys[25] = {"id", "source", "user_id", "model", "title", "started_at", "ended_at", "end_reason", "message_count", "tool_call_count", "input_tokens", "output_tokens", "cache_read_tokens", "cache_write_tokens", "reasoning_tokens", "estimated_cost_usd", "actual_cost_usd", "api_call_count", "parent_session_id", "last_active", "preview", "_lineage_root_id", "pinned", "archived", "hidden"};
            if (sess && sess->type == JSON_OBJECT) {
                for (int ki = 0; ki < 25; ki++) {
                    json_t *v = json_obj_get(sess, safe_keys[ki]);
                    if (!v) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, safe_keys[ki], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    int is_flag = !strcmp(safe_keys[ki], "pinned") || !strcmp(safe_keys[ki], "archived") || !strcmp(safe_keys[ki], "hidden");
                    if (is_flag) {
                        int truthy = 0;
                        if (v->type == JSON_BOOL) truthy = v->bool_val;
                        else if (v->type == JSON_NUMBER) truthy = v->num_val != 0.0;
                        else if (v->type == JSON_STRING) truthy = *v->str_val != '\0';
                        strncat(pack, truthy ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                    } else if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        if (v->num_val == (long long)v->num_val) snprintf(nb, sizeof(nb), "%lld", (long long)v->num_val);
                        else snprintf(nb, sizeof(nb), "%g", v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else if (v->type == JSON_BOOL) strncat(pack, v->bool_val ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NULL) strncat(pack, "None", sizeof(pack) - strlen(pack) - 1);
                    else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                }
                json_t *sp = json_obj_get(sess, "system_prompt");
                json_t *mc = json_obj_get(sess, "model_config");
                int has_sp = sp && sp->type != JSON_NULL && !(sp->type == JSON_STRING && !*sp->str_val) && !(sp->type == JSON_NUMBER && sp->num_val == 0.0) && !(sp->type == JSON_BOOL && !sp->bool_val);
                int has_mc = mc && mc->type != JSON_NULL && !(mc->type == JSON_STRING && !*mc->str_val) && !(mc->type == JSON_NUMBER && mc->num_val == 0.0) && !(mc->type == JSON_BOOL && !mc->bool_val);
                strncat(pack, "|has_system_prompt=", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, has_sp ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "|has_model_config=", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, has_mc ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_response");
    }
    return 0;
}
