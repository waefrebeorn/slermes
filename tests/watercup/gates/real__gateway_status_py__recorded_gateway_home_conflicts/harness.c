/* gate: recorded_gateway_home_conflicts */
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
        WCUP_BEGIN("recorded_gateway_home_conflicts");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *rec = json_obj_get(fx, "record");
            json_t *hv = rec ? json_obj_get(rec, "hermes_home") : NULL;
            int out = 0;
            if (hv && hv->type == JSON_STRING && *hv->str_val) {
                const char *exp = (json_obj_get(fx, "expected_home") && json_obj_get(fx, "expected_home")->type == JSON_STRING ? json_obj_get(fx, "expected_home")->str_val : NULL);
                const char *base = exp && *exp ? exp : (json_obj_get(fx, "process_home") && json_obj_get(fx, "process_home")->type == JSON_STRING ? json_obj_get(fx, "process_home")->str_val : NULL);
                out = !(base && strcmp(hv->str_val, base) == 0);
            }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("recorded_gateway_home_conflicts");
    }
    return 0;
}
