/* gate: _gateway_list */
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
        WCUP_BEGIN("_gateway_list");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *procs = json_obj_get(fx, "profiles");
            const char *current = (json_obj_get(fx, "current") && json_obj_get(fx, "current")->type == JSON_STRING ? json_obj_get(fx, "current")->str_val : NULL);
            if (procs && procs->type == JSON_ARRAY && procs->c.count) {
                strncat(pack, "Gateways:", sizeof(pack) - strlen(pack) - 1);
                for (size_t i = 0; i < procs->c.count; i++) {
                    json_t *p = procs->c.items[i];
                    if (!p || p->type != JSON_OBJECT) continue;
                    json_t *nv = json_obj_get(p, "name");
                    json_t *rv = json_obj_get(p, "gateway_running");
                    json_t *pidv = json_obj_get(p, "pid");
                    const char *nm = (nv && nv->type == JSON_STRING) ? nv->str_val : "";
                    int running = rv && rv->type == JSON_BOOL && rv->bool_val;
                    char label[128];
                    if (current && strcmp(nm, current) == 0) snprintf(label, sizeof(label), "%s (current)", nm);
                    else snprintf(label, sizeof(label), "%s", nm);
                    char seg[512];
                    if (running) {
                        long long pid = (pidv && pidv->type == JSON_NUMBER) ? (long long)pidv->num_val : 0;
                        if (pid > 0) snprintf(seg, sizeof(seg), "|  \xe2\x9c\x93 %-24s \xe2\x80\x94 PID %lld", label, pid);
                        else snprintf(seg, sizeof(seg), "|  \xe2\x9c\x93 %-24s \xe2\x80\x94 served by the default multiplexer", label);
                    } else {
                        snprintf(seg, sizeof(seg), "|  \xe2\x9c\x97 %-24s \xe2\x80\x94 not running", label);
                    }
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
            } else {
                snprintf(pack, sizeof(pack), "No profiles found.");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_list");
    }
    return 0;
}
