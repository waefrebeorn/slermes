/* gate: _with_scope */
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
        WCUP_BEGIN("_with_scope");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *meta = json_obj_get(fx, "metadata");
            json_t *caches = json_obj_get(fx, "caches");
            static const char *keys[3] = {"scope_id", "user_id", "profile"};
            static const char *ckeys[3] = {"scope_id", "user_id", "profile"};
            for (int i = 0; i < 3; i++) {
                const char *val = NULL;
                json_t *mv = meta ? json_obj_get(meta, keys[i]) : NULL;
                if (mv && mv->type == JSON_STRING && *mv->str_val) val = mv->str_val;
                else {
                    json_t *cv = caches ? json_obj_get(caches, ckeys[i]) : NULL;
                    if (cv && cv->type == JSON_STRING && *cv->str_val) val = cv->str_val;
                }
                if (val) {
                    if (*pack) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                    char seg[512];
                    snprintf(seg, sizeof(seg), "%s=%s", keys[i], val);
                    strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                }
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_with_scope");
    }
    return 0;
}
