/* gate: _is_context_summary_message */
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
        WCUP_BEGIN("_is_context_summary_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *m = json_obj_get(fx, "message");
            int is_dict = m && m->type == JSON_OBJECT;
            snprintf(pack, sizeof(pack), "%d", (is_dict && (json_obj_get(fx, "is_summary") && json_obj_get(fx, "is_summary")->type == JSON_BOOL && json_obj_get(fx, "is_summary")->bool_val ? 1 : 0)) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_context_summary_message");
    }
    return 0;
}
