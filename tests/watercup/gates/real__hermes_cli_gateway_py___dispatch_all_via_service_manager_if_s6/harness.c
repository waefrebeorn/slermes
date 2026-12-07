/* gate: _dispatch_all_via_service_manager_if_s6 */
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
        WCUP_BEGIN("_dispatch_all_via_service_manager_if_s6");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            const char *mgr = (json_obj_get(fx, "manager") && json_obj_get(fx, "manager")->type == JSON_STRING ? json_obj_get(fx, "manager")->str_val : NULL);
            const char *action = (json_obj_get(fx, "action") && json_obj_get(fx, "action")->type == JSON_STRING ? json_obj_get(fx, "action")->str_val : NULL);
            json_t *profs = json_obj_get(fx, "profiles");
            int is_s6 = mgr && strcmp(mgr, "s6") == 0;
            int valid = action && (!strcmp(action, "stop") || !strcmp(action, "restart"));
            if (!is_s6 || !valid) {
                snprintf(pack, sizeof(pack), "False");
            } else if (!profs || profs->type != JSON_ARRAY || profs->c.count == 0) {
                snprintf(pack, sizeof(pack), "True|none");
            } else {
                strncat(pack, "True", sizeof(pack) - strlen(pack) - 1);
                for (size_t i = 0; i < profs->c.count; i++) {
                    json_t *pv = profs->c.items[i];
                    if (!pv || pv->type != JSON_STRING) continue;
                    char seg[256];
                    snprintf(seg, sizeof(seg), "|%s:gateway-%s", action, pv->str_val);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_dispatch_all_via_service_manager_if_s6");
    }
    return 0;
}
