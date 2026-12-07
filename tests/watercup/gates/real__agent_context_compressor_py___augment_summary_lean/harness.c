/* gate: _augment_summary_lean */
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
        WCUP_BEGIN("_augment_summary_lean");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        {
            const char *summary = (json_obj_get(fx, "summary") && json_obj_get(fx, "summary")->type == JSON_STRING) ? json_obj_get(fx, "summary")->str_val : "";
            const char *mode = (json_obj_get(fx, "tail_mode") && json_obj_get(fx, "tail_mode")->type == JSON_STRING) ? json_obj_get(fx, "tail_mode")->str_val : "lean";
            char acc[8192];
            snprintf(acc, sizeof(acc), "%s", summary);
            if (mode && strcmp(mode, "lean") == 0) {
                static const char *headings[3] = {"## Anchor Index (mechanically extracted, exact)", "## User Messages (verbatim, newest first)", "## Context Recovery"};
                const char *keys[3] = {"anchor_text", "verbatim_text", "footer_text"};
                for (int hi = 0; hi < 3; hi++) {
                    if (!strstr(acc, headings[hi])) {
                        json_t *bv = json_obj_get(fx, keys[hi]);
                        if (bv && bv->type == JSON_STRING) strncat(acc, bv->str_val, sizeof(acc) - strlen(acc) - 1);
                    }
                }
            }
            snprintf(pack, sizeof(pack), "%s", acc);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_augment_summary_lean");
    }
    return 0;
}
