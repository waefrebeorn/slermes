/* gate: _preserve_queued_followup_history_offset */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_preserve_offset_core(const json_t *current, const json_t *followup);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_preserve_queued_followup_history_offset");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_preserve_offset_core(json_obj_get(fx, "current"), json_obj_get(fx, "followup"));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_preserve_queued_followup_history_offset");
    }
    return 0;
}
