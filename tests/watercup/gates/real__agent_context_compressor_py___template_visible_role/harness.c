/* gate: _template_visible_role */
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
        WCUP_BEGIN("_template_visible_role");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *m = json_obj_get(fx, "message");
            const char *out = "none";
            if (m && m->type == JSON_OBJECT) {
                json_t *role = json_obj_get(m, "role");
                json_t *tc = json_obj_get(m, "tool_calls");
                int exempt = role && role->type == JSON_STRING && strcmp(role->str_val, "tool") == 0;
                int exempt2 = role && role->type == JSON_STRING && strcmp(role->str_val, "assistant") == 0 && tc && tc->type == JSON_ARRAY && tc->c.count > 0;
                if (!exempt && !exempt2 && role && role->type == JSON_STRING) out = role->str_val;
                else if (!exempt && !exempt2 && (!role || role->type == JSON_NULL)) out = "none";
            }
            snprintf(pack, sizeof(pack), "%s", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_template_visible_role");
    }
    return 0;
}
