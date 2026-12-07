/* gate: _get_existing_session_or_404 */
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
        WCUP_BEGIN("_get_existing_session_or_404");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            int store_none = (json_obj_get(fx, "store_none") && json_obj_get(fx, "store_none")->type == JSON_BOOL && json_obj_get(fx, "store_none")->bool_val) ? 1 : 0;
            json_t *fv = json_obj_get(fx, "found_id");
            const char *found = (fv && fv->type == JSON_STRING) ? fv->str_val : NULL;
            if (store_none) snprintf(pack, sizeof(pack), "none|UNAVAIL");
            else if (found) snprintf(pack, sizeof(pack), "%s|none", found);
            else snprintf(pack, sizeof(pack), "none|404");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_existing_session_or_404");
    }
    return 0;
}
