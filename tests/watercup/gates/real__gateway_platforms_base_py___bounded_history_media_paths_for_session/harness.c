/* gate: _bounded_history_media_paths_for_session */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_bounded_history_core(int admission_ok, int worker_kind);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_bounded_history_media_paths_for_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_bounded_history_core((json_obj_get(fx, "admission_ok") && json_obj_get(fx, "admission_ok")->type == JSON_BOOL && json_obj_get(fx, "admission_ok")->bool_val ? 1 : 0), json_obj_get(fx, "worker_kind") && json_obj_get(fx, "worker_kind")->type == JSON_NUMBER ? (int)json_obj_get(fx, "worker_kind")->num_val : 0);
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_bounded_history_media_paths_for_session");
    }
    return 0;
}
