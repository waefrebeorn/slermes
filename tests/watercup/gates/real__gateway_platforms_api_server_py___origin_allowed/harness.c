/* gate: _origin_allowed */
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
        WCUP_BEGIN("_origin_allowed");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *origin = (json_obj_get(fx, "origin") && json_obj_get(fx, "origin")->type == JSON_STRING ? json_obj_get(fx, "origin")->str_val : NULL);
            json_t *orgs = json_obj_get(fx, "origins");
            int allowed = (!origin || !*origin);
            if (orgs && orgs->type == JSON_ARRAY)
                for (size_t i = 0; i < orgs->c.count; i++) {
                    json_t *it = orgs->c.items[i];
                    if (!it || it->type != JSON_STRING) continue;
                    if (strcmp(it->str_val, "*") == 0) allowed = 1;
                    if (origin && strcmp(it->str_val, origin) == 0) allowed = 1;
                }
            snprintf(pack, sizeof(pack), "%d", allowed ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_origin_allowed");
    }
    return 0;
}
