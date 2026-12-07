/* gate: _history_media_paths_for_session */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_history_trim_core(const json_t *transcript);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_history_media_paths_for_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_history_trim_core(json_obj_get(fx, "transcript"));
        char pack[16384];
        if (strcmp(rr, "none") == 0) {
            snprintf(pack, sizeof(pack), "none");
        } else {
            /* collector fed: pack is the trimmed history dump (twin patches collector to identity-dump) */
            snprintf(pack, sizeof(pack), "%s", rr);
        }
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_history_media_paths_for_session");
    }
    return 0;
}
