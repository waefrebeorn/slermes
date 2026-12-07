/* gate: _stop_typing_with_metadata */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_stop_typing_with_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *mv = json_obj_get(fx, "metadata");
            int has_meta = mv && mv->type != JSON_NULL && !(mv->type == JSON_OBJECT && mv->c.count == 0);
            snprintf(pack, sizeof(pack), "%s", has_meta ? "called-metadata" : "called-plain");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_stop_typing_with_metadata");
    }
    return 0;
}
