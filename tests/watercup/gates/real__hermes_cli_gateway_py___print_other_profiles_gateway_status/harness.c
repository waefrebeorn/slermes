/* gate: _print_other_profiles_gateway_status */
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
        WCUP_BEGIN("_print_other_profiles_gateway_status");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            const char *current = (json_obj_get(fx, "current") && json_obj_get(fx, "current")->type == JSON_STRING ? json_obj_get(fx, "current")->str_val : NULL);
            json_t *procs = json_obj_get(fx, "procs");
            int any = 0;
            char body[2048] = "";
            if (procs && procs->type == JSON_ARRAY)
                for (size_t i = 0; i < procs->c.count; i++) {
                    json_t *p = procs->c.items[i];
                    if (!p || p->type != JSON_OBJECT) continue;
                    json_t *pv = json_obj_get(p, "profile");
                    json_t *pidv = json_obj_get(p, "pid");
                    if (!pv || pv->type != JSON_STRING) continue;
                    if (current && strcmp(pv->str_val, current) == 0) continue;
                    any = 1;
                    if (*body) strncat(body, "|", sizeof(body) - strlen(body) - 1);
                    char seg[512];
                    snprintf(seg, sizeof(seg), "  \xe2\x9c\x93 %-16s \xe2\x80\x94 PID %lld", pv->str_val, pidv ? (long long)pidv->num_val : 0);
                    strncat(body, seg, sizeof(body) - strlen(body) - 1);
                }
            if (any) snprintf(pack, sizeof(pack), "|Other profiles:|%s", body);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_print_other_profiles_gateway_status");
    }
    return 0;
}
