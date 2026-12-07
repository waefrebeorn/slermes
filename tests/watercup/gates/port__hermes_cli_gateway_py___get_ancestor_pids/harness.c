/* gate: _get_ancestor_pids */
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
        WCUP_BEGIN("_get_ancestor_pids");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *pmap = json_obj_get(fx, "parent_map");
            long long start = (long long)(json_obj_get(fx, "start_pid") && json_obj_get(fx, "start_pid")->type == JSON_NUMBER ? json_obj_get(fx, "start_pid")->num_val : 0.0);
            long long seen[64];
            int nseen = 0;
            long long pid = start;
            for (int step = 0; step < 64; step++) {
                int dup = 0;
                for (int i = 0; i < nseen; i++) if (seen[i] == pid) dup = 1;
                if (dup) break;
                seen[nseen++] = pid;
                char key[32];
                snprintf(key, sizeof(key), "%lld", pid);
                json_t *v = pmap ? json_obj_get(pmap, key) : NULL;
                if (!v || v->type != JSON_NUMBER) break;
                long long parent = (long long)v->num_val;
                if (parent <= 0) break;
                pid = parent;
            }
            /* sort ascending (set pack) */
            for (int a = 0; a < nseen; a++) for (int b = a + 1; b < nseen; b++) if (seen[a] > seen[b]) { long long t2 = seen[a]; seen[a] = seen[b]; seen[b] = t2; }
            for (int i = 0; i < nseen; i++) {
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                char seg[32];
                snprintf(seg, sizeof(seg), "%lld", seen[i]);
                strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_ancestor_pids");
    }
    return 0;
}
