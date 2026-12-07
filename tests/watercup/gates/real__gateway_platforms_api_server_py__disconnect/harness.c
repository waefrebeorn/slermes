/* gate: disconnect */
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
        WCUP_BEGIN("disconnect");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        snprintf(pack, sizeof(pack), "marked|%s|%lld", (long long)(json_obj_get(fx, "store_count") && json_obj_get(fx, "store_count")->type == JSON_NUMBER ? json_obj_get(fx, "store_count")->num_val : 0.0) > 0 ? "closed" : "none", (long long)(json_obj_get(fx, "store_count") && json_obj_get(fx, "store_count")->type == JSON_NUMBER ? json_obj_get(fx, "store_count")->num_val : 0.0));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("disconnect");
    }
    return 0;
}
