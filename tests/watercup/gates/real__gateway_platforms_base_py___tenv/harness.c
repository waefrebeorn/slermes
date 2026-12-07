/* gate: _tenv */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_tenv");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *nv = json_obj_get(fx, "name");
            const char *nm = nv && nv->type == JSON_STRING ? nv->str_val : "";
            const char *val = json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL;
            const char *dflt = json_obj_get(fx, "default") && json_obj_get(fx, "default")->type == JSON_STRING ? json_obj_get(fx, "default")->str_val : "";
            (void)nm;
            snprintf(pack, sizeof(pack), "%s", val ? val : dflt);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_tenv");
    }
    return 0;
}
