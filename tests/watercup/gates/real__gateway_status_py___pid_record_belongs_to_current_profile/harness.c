/* gate: _pid_record_belongs_to_current_profile */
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
        WCUP_BEGIN("_pid_record_belongs_to_current_profile");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *rec = json_obj_get(fx, "record");
            int out = 0;
            if (rec && rec->type == JSON_OBJECT) {
                json_t *hv = json_obj_get(rec, "hermes_home");
                if (!hv || hv->type != JSON_STRING || !*hv->str_val) out = 1;
                else {
                    const char *cur = (json_obj_get(fx, "current_home") && json_obj_get(fx, "current_home")->type == JSON_STRING ? json_obj_get(fx, "current_home")->str_val : NULL);
                    out = cur && strcmp(hv->str_val, cur) == 0;
                }
            }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_pid_record_belongs_to_current_profile");
    }
    return 0;
}
