/* gate: fronts_platform */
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
        WCUP_BEGIN("fronts_platform");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *want = (json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL);
            json_t *ids = json_obj_get(fx, "identities");
            int found = 0;
            if (want && *want && ids && ids->type == JSON_ARRAY)
                for (size_t i = 0; i < ids->c.count; i++) {
                    json_t *iv = ids->c.items[i];
                    if (iv && iv->type == JSON_STRING && strcmp(iv->str_val, want) == 0) found = 1;
                }
            snprintf(pack, sizeof(pack), "%d", found);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("fronts_platform");
    }
    return 0;
}
