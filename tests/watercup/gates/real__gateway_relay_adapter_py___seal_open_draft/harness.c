/* gate: _seal_open_draft */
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
        WCUP_BEGIN("_seal_open_draft");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *open = json_obj_get(fx, "open_keys");
            const char *key = (json_obj_get(fx, "draft_key") && json_obj_get(fx, "draft_key")->type == JSON_STRING ? json_obj_get(fx, "draft_key")->str_val : NULL);
            int present = 0;
            long long remaining = 0;
            if (open && open->type == JSON_ARRAY)
                for (size_t i = 0; i < open->c.count; i++) {
                    json_t *kv = open->c.items[i];
                    if (!kv || kv->type != JSON_STRING) continue;
                    if (key && strcmp(kv->str_val, key) == 0) present = 1;
                    else remaining++;
                }
            snprintf(pack, sizeof(pack), "False|no transport|tomb:%d|open:%lld", present, remaining);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_seal_open_draft");
    }
    return 0;
}
