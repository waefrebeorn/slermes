/* gate: merge_pending_message_event */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_merge_pending_core(const json_t *existing, const json_t *event, int merge_text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("merge_pending_message_event");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mp[8192];
        gw_merge_pending_core(json_obj_get(fx, "existing"), json_obj_get(fx, "event"), (json_obj_get(fx, "merge_text") && json_obj_get(fx, "merge_text")->type == JSON_BOOL && json_obj_get(fx, "merge_text")->bool_val ? 1 : 0), mp, sizeof(mp));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", mp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("merge_pending_message_event");
    }
    return 0;
}
