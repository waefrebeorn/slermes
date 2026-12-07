/* gate: _handle_models */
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
        WCUP_BEGIN("_handle_models");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            const char *model_name = (json_obj_get(fx, "model_name") && json_obj_get(fx, "model_name")->type == JSON_STRING ? json_obj_get(fx, "model_name")->str_val : NULL);
            json_t *routes = json_obj_get(fx, "routes");
            if (model_name) {
                strncat(pack, model_name, sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, model_name, sizeof(pack) - strlen(pack) - 1);
            }
            if (routes && routes->type == JSON_OBJECT) {
                for (size_t i = 0; i < routes->c.count; i++) {
                    const char *alias = routes->c.keys[i];
                    if (model_name && strcmp(alias, model_name) == 0) continue;
                    json_t *cfg = routes->c.items[i];
                    json_t *mv = (cfg && cfg->type == JSON_OBJECT) ? json_obj_get(cfg, "model") : NULL;
                    const char *rmodel = (mv && mv->type == JSON_STRING && *mv->str_val) ? mv->str_val : alias;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, alias, sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, rmodel, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_models");
    }
    return 0;
}
