/* gate: _resolve_route */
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
        WCUP_BEGIN("_resolve_route");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *routes = json_obj_get(fx, "routes");
            const char *alias = (json_obj_get(fx, "alias") && json_obj_get(fx, "alias")->type == JSON_STRING ? json_obj_get(fx, "alias")->str_val : NULL);
            json_t *entry = NULL;
            if (routes && routes->type == JSON_OBJECT && alias) entry = json_obj_get(routes, alias);
            if (entry && entry->type == JSON_OBJECT) {
                static const char *allowed[4] = {"model", "provider", "api_key", "base_url"};
                for (int ki = 0; ki < 4; ki++) {
                    json_t *v = json_obj_get(entry, allowed[ki]);
                    if (!v || v->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, allowed[ki], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                }
                if (!*pack) snprintf(pack, sizeof(pack), "empty");
            } else {
                snprintf(pack, sizeof(pack), "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_route");
    }
    return 0;
}
