/* gate: runtime_status_is_stale */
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
        WCUP_BEGIN("runtime_status_is_stale");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *rec = json_obj_get(fx, "record");
            int out;
            if (!rec || rec->type != JSON_OBJECT) out = 1;
            else {
                json_t *uv = json_obj_get(rec, "updated_at");
                out = !(uv && uv->type == JSON_STRING && (json_obj_get(fx, "marker_fresh") && json_obj_get(fx, "marker_fresh")->type == JSON_BOOL && json_obj_get(fx, "marker_fresh")->bool_val ? 1 : 0));
            }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("runtime_status_is_stale");
    }
    return 0;
}
