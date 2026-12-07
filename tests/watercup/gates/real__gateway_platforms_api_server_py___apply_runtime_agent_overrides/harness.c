/* gate: _apply_runtime_agent_overrides */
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
        WCUP_BEGIN("_apply_runtime_agent_overrides");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            static const char *keys[9] = {"api_key", "base_url", "provider", "api_mode", "command", "args", "credential_pool", "capabilities", "request_overrides"};
            json_t *runtime = json_obj_get(fx, "runtime");
            json_t *over = json_obj_get(fx, "overrides");
            pack[0] = '\0';
            /* merged keys set: runtime keys overridden by non-null overrides */
            for (int ki = 0; ki < 9; ki++) {
                const char *k = keys[ki];
                json_t *ov = (over && over->type == JSON_OBJECT) ? json_obj_get(over, k) : NULL;
                json_t *rv = (runtime && runtime->type == JSON_OBJECT) ? json_obj_get(runtime, k) : NULL;
                json_t *use = (ov && ov->type != JSON_NULL) ? ov : rv;
                if (!use || use->type == JSON_NULL) continue;
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, k, sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                if (use->type == JSON_STRING) strncat(pack, use->str_val, sizeof(pack) - strlen(pack) - 1);
                else if (use->type == JSON_NUMBER) {
                    char nb[64];
                    if (use->num_val == (long long)use->num_val) snprintf(nb, sizeof(nb), "%lld", (long long)use->num_val);
                    else snprintf(nb, sizeof(nb), "%g", use->num_val);
                    strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                } else if (use->type == JSON_BOOL) strncat(pack, use->bool_val ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                else if (use->type == JSON_ARRAY) {
                    strncat(pack, "[", sizeof(pack) - strlen(pack) - 1);
                    for (size_t ai = 0; ai < use->c.count; ai++) {
                        json_t *ai_v = use->c.items[ai];
                        if (ai) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        if (ai_v && ai_v->type == JSON_STRING) strncat(pack, ai_v->str_val, sizeof(pack) - strlen(pack) - 1);
                        else if (ai_v && ai_v->type == JSON_NUMBER) {
                            char nb[64];
                            snprintf(nb, sizeof(nb), "%lld", (long long)ai_v->num_val);
                            strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                        }
                    }
                    strncat(pack, "]", sizeof(pack) - strlen(pack) - 1);
                } else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_runtime_agent_overrides");
    }
    return 0;
}
