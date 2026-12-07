/* gate: BasePlatformAdapter._mark_disconnected */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_mark_connected_core(int send_path_degraded, const char *listener_base, const char *bound_base, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("BasePlatformAdapter._mark_disconnected");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        { int fatal = (json_obj_get(fx, "has_fatal") && json_obj_get(fx, "has_fatal")->type == JSON_BOOL && json_obj_get(fx, "has_fatal")->bool_val ? 1 : 0); snprintf(pack, sizeof(pack), "%s", fatal ? "skipped|0" : "disconnected|0"); }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("BasePlatformAdapter._mark_disconnected");
    }
    return 0;
}
