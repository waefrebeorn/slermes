/* gate: _wait_for_scoped_lock_owner_exit */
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
        WCUP_BEGIN("_wait_for_scoped_lock_owner_exit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *seq = json_obj_get(fx, "states");
            long long attempts = (long long)(json_obj_get(fx, "attempts") && json_obj_get(fx, "attempts")->type == JSON_NUMBER ? json_obj_get(fx, "attempts")->num_val : 0.0);
            const char *out = "False|False";
            if (seq && seq->type == JSON_ARRAY)
                for (long long i = 0; i < attempts && i < (long long)seq->c.count; i++) {
                    json_t *sv = seq->c.items[i];
                    if (!sv || sv->type != JSON_STRING) continue;
                    if (!strcmp(sv->str_val, "exited")) { out = "True|False"; break; }
                    if (!strcmp(sv->str_val, "unknown")) { out = "False|False"; break; }
                }
            snprintf(pack, sizeof(pack), "%s", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wait_for_scoped_lock_owner_exit");
    }
    return 0;
}
