/* gate: find_profile_gateway_processes */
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
        WCUP_BEGIN("find_profile_gateway_processes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *profs = json_obj_get(fx, "profiles");
            json_t *excl = json_obj_get(fx, "exclude");
            long long seen_pids[16];
            int nseen = 0;
            if (profs && profs->type == JSON_ARRAY)
                for (size_t i = 0; i < profs->c.count; i++) {
                    json_t *p = profs->c.items[i];
                    if (!p || p->type != JSON_OBJECT) continue;
                    json_t *nv = json_obj_get(p, "name");
                    json_t *pv = json_obj_get(p, "pid");
                    if (!nv || nv->type != JSON_STRING || !pv || pv->type != JSON_NUMBER) continue;
                    long long pid = (long long)pv->num_val;
                    if (pid <= 0) continue;
                    int skip = 0;
                    if (excl && excl->type == JSON_ARRAY)
                        for (size_t k = 0; k < excl->c.count; k++) {
                            json_t *ev = excl->c.items[k];
                            if (ev && ev->type == JSON_NUMBER && (long long)ev->num_val == pid) skip = 1;
                        }
                    for (int s = 0; s < nseen; s++) if (seen_pids[s] == pid) skip = 1;
                    if (skip) continue;
                    seen_pids[nseen++] = pid;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    char seg[256];
                    snprintf(seg, sizeof(seg), "%s:%lld", nv->str_val, pid);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("find_profile_gateway_processes");
    }
    return 0;
}
