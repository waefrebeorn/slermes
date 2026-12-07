/* gate: _bind_declared_conversation */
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
        WCUP_BEGIN("_bind_declared_conversation");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *kv = json_obj_get(fx, "key");
            json_t *sv = json_obj_get(fx, "sid");
            const char *key = (kv && kv->type == JSON_STRING) ? kv->str_val : NULL;
            const char *sid = (sv && sv->type == JSON_STRING) ? sv->str_val : NULL;
            int store_present = (json_obj_get(fx, "store_present") && json_obj_get(fx, "store_present")->type == JSON_BOOL && json_obj_get(fx, "store_present")->bool_val) ? 1 : 0;
            json_t *cv = json_obj_get(fx, "current_key");
            const char *cur = (cv && cv->type == JSON_STRING) ? cv->str_val : NULL;
            int key_ok = key && *key;
            int sid_ok = sid && *sid;
            if (!key_ok || !sid_ok || !store_present) {
                snprintf(pack, sizeof(pack), "none");
            } else if (cur && *cur && strcmp(cur, key) != 0) {
                snprintf(pack, sizeof(pack), "refused");
            } else {
                snprintf(pack, sizeof(pack), "bound");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_bind_declared_conversation");
    }
    return 0;
}
