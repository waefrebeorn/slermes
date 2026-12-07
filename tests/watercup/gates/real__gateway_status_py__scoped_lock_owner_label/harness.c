/* gate: scoped_lock_owner_label */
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
        WCUP_BEGIN("scoped_lock_owner_label");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *rec = json_obj_get(fx, "record");
            const char *out = "none";
            if (rec && rec->type == JSON_OBJECT) {
                json_t *pv = json_obj_get(rec, "profile");
                if (pv && pv->type == JSON_STRING && *pv->str_val) out = pv->str_val;
                else {
                    json_t *hv = json_obj_get(rec, "hermes_home");
                    const char *lab = (json_obj_get(fx, "home_label") && json_obj_get(fx, "home_label")->type == JSON_STRING ? json_obj_get(fx, "home_label")->str_val : NULL);
                    if (hv && hv->type == JSON_STRING && *hv->str_val && lab && *lab) out = lab;
                }
            }
            snprintf(pack, sizeof(pack), "%s", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("scoped_lock_owner_label");
    }
    return 0;
}
