/* gate: _validate_summary_user_provenance */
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
        WCUP_BEGIN("_validate_summary_user_provenance");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *summary = (json_obj_get(fx, "summary") && json_obj_get(fx, "summary")->type == JSON_STRING ? json_obj_get(fx, "summary")->str_val : NULL);
            int has_user = (json_obj_get(fx, "has_user_turn") && json_obj_get(fx, "has_user_turn")->type == JSON_BOOL && json_obj_get(fx, "has_user_turn")->bool_val ? 1 : 0);
            int raised = 0;
            if (!has_user) {
                const char *sentinel = "None. This session contains no user-authored turns.";
                int task_is_sentinel = 0;
                if (summary && strstr(summary, sentinel)) task_is_sentinel = 1;
                int user_asked = 0;
                if (summary) {
                    const char *p = summary;
                    while ((p = strcasestr(p, "user")) != NULL) {
                        const char *q = p + 4;
                        while (*q && isspace((unsigned char)*q)) q++;
                        if (!strncasecmp(q, "asked", 5) && (q[5] == '\0' || !(isalnum((unsigned char)q[5]) || q[5] == '_'))) { user_asked = 1; break; }
                        p++;
                    }
                }
                if (!task_is_sentinel || user_asked) raised = 1;
            }
            snprintf(pack, sizeof(pack), "%s", raised ? "raise" : "ok");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validate_summary_user_provenance");
    }
    return 0;
}
