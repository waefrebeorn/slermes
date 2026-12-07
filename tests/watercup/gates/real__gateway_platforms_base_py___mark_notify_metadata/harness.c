/* gate: _mark_notify_metadata */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_mark_notify_core(const json_t *meta, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_mark_notify_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mn[2048];
        gw_mark_notify_core(json_obj_get(fx, "metadata"), mn, sizeof(mn));
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", mn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_mark_notify_metadata");
    }
    return 0;
}
