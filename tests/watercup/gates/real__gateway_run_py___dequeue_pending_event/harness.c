/* gate: _dequeue_pending_event */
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
        WCUP_BEGIN("_dequeue_pending_event");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ev = fx ? json_obj_get(fx, "event") : NULL;
        char pack[8192];
        if (!ev || ev->type == JSON_NULL) {
            snprintf(pack, sizeof(pack), "none");
        } else {
            char *d = json_dumps_default(ev);
            snprintf(pack, sizeof(pack), "%s", d ? d : "none");
            free(d);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_dequeue_pending_event");
    }
    return 0;
}
