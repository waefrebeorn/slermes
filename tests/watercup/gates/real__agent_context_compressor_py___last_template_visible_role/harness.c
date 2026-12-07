/* gate: _last_template_visible_role */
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
        WCUP_BEGIN("_last_template_visible_role");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *roles = json_obj_get(fx, "visible_roles");
            const char *found = NULL;
            if (roles && roles->type == JSON_ARRAY)
                for (long long i = (long long)roles->c.count - 1; i >= 0; i--) {
                    json_t *v = roles->c.items[i];
                    if (v && v->type == JSON_STRING) { found = v->str_val; break; }
                }
            snprintf(pack, sizeof(pack), "%s", found ? found : "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_last_template_visible_role");
    }
    return 0;
}
