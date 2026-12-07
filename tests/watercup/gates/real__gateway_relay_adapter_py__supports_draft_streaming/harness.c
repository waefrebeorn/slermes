/* gate: supports_draft_streaming */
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
        WCUP_BEGIN("supports_draft_streaming");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int desc_ok = (json_obj_get(fx, "desc_supports_draft") && json_obj_get(fx, "desc_supports_draft")->type == JSON_BOOL && json_obj_get(fx, "desc_supports_draft")->bool_val ? 1 : 0);
            int has_op = (json_obj_get(fx, "has_draft_op") && json_obj_get(fx, "has_draft_op")->type == JSON_BOOL && json_obj_get(fx, "has_draft_op")->bool_val ? 1 : 0);
            int hints = (json_obj_get(fx, "has_unfurl_hints") && json_obj_get(fx, "has_unfurl_hints")->type == JSON_BOOL && json_obj_get(fx, "has_unfurl_hints")->bool_val ? 1 : 0);
            snprintf(pack, sizeof(pack), "%d", (desc_ok && has_op && !hints) ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("supports_draft_streaming");
    }
    return 0;
}
