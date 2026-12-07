/* gate: _resolve_request_runtime_agent_kwargs */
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
        WCUP_BEGIN("_resolve_request_runtime_agent_kwargs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            if ((json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "raise:%s", (json_obj_get(fx, "formatted_error") && json_obj_get(fx, "formatted_error")->type == JSON_STRING ? json_obj_get(fx, "formatted_error")->str_val : NULL) ? (json_obj_get(fx, "formatted_error") && json_obj_get(fx, "formatted_error")->type == JSON_STRING ? json_obj_get(fx, "formatted_error")->str_val : NULL) : "");
            } else {
                json_t *rt = json_obj_get(fx, "runtime");
                static const char *skeys[5] = {"api_key", "base_url", "provider", "api_mode", "command"};
                pack[0] = '\0';
                for (int i = 0; i < 5; i++) {
                    json_t *v = (rt && rt->type == JSON_OBJECT) ? json_obj_get(rt, skeys[i]) : NULL;
                    if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, skeys[i], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    if (v && v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v && v->type == JSON_NUMBER) {
                        char nb[64];
                        snprintf(nb, sizeof(nb), "%lld", (long long)v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else strncat(pack, "None", sizeof(pack) - strlen(pack) - 1);
                }
                json_t *args = (rt && rt->type == JSON_OBJECT) ? json_obj_get(rt, "args") : NULL;
                strncat(pack, "|args=[", sizeof(pack) - strlen(pack) - 1);
                if (args && args->type == JSON_ARRAY)
                    for (size_t i = 0; i < args->c.count; i++) {
                        json_t *av = args->c.items[i];
                        if (i) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        if (av && av->type == JSON_STRING) strncat(pack, av->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
                strncat(pack, "]", sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_request_runtime_agent_kwargs");
    }
    return 0;
}
