/* gate: _salvage_reduce_todo_snapshot */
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
        WCUP_BEGIN("_salvage_reduce_todo_snapshot");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *out = json_obj_get(fx, "out");
            json_t *items[16];
            int n = 0;
            if (out && out->type == JSON_ARRAY)
                for (size_t i = 0; i < out->c.count && n < 16; i++) items[n++] = out->c.items[i];
            const char *hdr = "PRUNED-NOTICE-HDR";
            for (int i = n - 1; i >= 0; i--) {
                json_t *m = items[i];
                if (!m || m->type != JSON_OBJECT) continue;
                json_t *syn = json_obj_get(m, "_todo_snapshot_synthetic");
                json_t *role = json_obj_get(m, "role");
                if (!(syn && syn->type == JSON_BOOL && syn->bool_val)) continue;
                if (!role || role->type != JSON_STRING || strcmp(role->str_val, "user") != 0) continue;
                json_t *cv = json_obj_get(m, "content");
                const char *hit = (cv && cv->type == JSON_STRING) ? strstr(cv->str_val, hdr) : NULL;
                if (hit) {
                    for (int j = 0; j < n; j++) {
                        if (j) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                        if (j == i) strncat(pack, hit, sizeof(pack) - strlen(pack) - 1);
                        else {
                            json_t *c2 = json_obj_get(items[j], "content");
                            if (c2 && c2->type == JSON_STRING) strncat(pack, c2->str_val, sizeof(pack) - strlen(pack) - 1);
                        }
                    }
                } else {
                    for (int j = 0; j < n; j++) {
                        if (j == i) continue;
                        if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                        json_t *c2 = json_obj_get(items[j], "content");
                        if (c2 && c2->type == JSON_STRING) strncat(pack, c2->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
                }
                break;
            }
            if (!*pack) {
                for (int j = 0; j < n; j++) {
                    if (j) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                    json_t *c2 = json_obj_get(items[j], "content");
                    if (c2 && c2->type == JSON_STRING) strncat(pack, c2->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_salvage_reduce_todo_snapshot");
    }
    return 0;
}
