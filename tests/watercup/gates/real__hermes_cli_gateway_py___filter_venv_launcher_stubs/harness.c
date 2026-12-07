/* gate: _filter_venv_launcher_stubs */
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
        WCUP_BEGIN("_filter_venv_launcher_stubs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = '\0';
        {
            json_t *pids = json_obj_get(fx, "pids");
            json_t *pmap = json_obj_get(fx, "ppid_map");
            long long drop[64];
            int ndrop = 0;
            if (pids && pids->type == JSON_ARRAY)
                for (size_t i = 0; i < pids->c.count; i++) {
                    json_t *pv = pids->c.items[i];
                    if (!pv || pv->type != JSON_NUMBER) continue;
                    char key[32];
                    snprintf(key, sizeof(key), "%lld", (long long)pv->num_val);
                    json_t *pp = pmap ? json_obj_get(pmap, key) : NULL;
                    if (!pp || pp->type != JSON_NUMBER) continue;
                    long long ppid = (long long)pp->num_val;
                    int in_set = 0;
                    for (size_t k = 0; k < pids->c.count; k++) {
                        json_t *kv = pids->c.items[k];
                        if (kv && kv->type == JSON_NUMBER && (long long)kv->num_val == ppid) in_set = 1;
                    }
                    if (in_set && ndrop < 64) drop[ndrop++] = ppid;
                }
            if (pids && pids->type == JSON_ARRAY)
                for (size_t i = 0; i < pids->c.count; i++) {
                    json_t *pv = pids->c.items[i];
                    if (!pv || pv->type != JSON_NUMBER) continue;
                    int is_drop = 0;
                    for (int d = 0; d < ndrop; d++) if (drop[d] == (long long)pv->num_val) is_drop = 1;
                    if (is_drop) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    char seg[32];
                    snprintf(seg, sizeof(seg), "%lld", (long long)pv->num_val);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_filter_venv_launcher_stubs");
    }
    return 0;
}
