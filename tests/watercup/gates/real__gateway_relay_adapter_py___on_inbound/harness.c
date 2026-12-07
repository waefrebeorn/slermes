/* gate: _on_inbound */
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
        WCUP_BEGIN("_on_inbound");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *key = (json_obj_get(fx, "dedupe_key") && json_obj_get(fx, "dedupe_key")->type == JSON_STRING ? json_obj_get(fx, "dedupe_key")->str_val : NULL);
            json_t *seen = json_obj_get(fx, "seen");
            int seen_before = 0;
            if (seen && seen->type == JSON_ARRAY && key)
                for (size_t i = 0; i < seen->c.count; i++) {
                    json_t *sv = seen->c.items[i];
                    if (sv && sv->type == JSON_STRING && strcmp(sv->str_val, key) == 0) seen_before = 1;
                }
            if (seen_before) snprintf(pack, sizeof(pack), "dropped");
            else snprintf(pack, sizeof(pack), "admitted|captured|handled");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_on_inbound");
    }
    return 0;
}
