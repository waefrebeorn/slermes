/* gate: _log_safe_path */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_log_safe_core(const char *path, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_log_safe_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char lp[4096];
        gw_log_safe_core((json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL), lp, sizeof(lp));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", lp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_log_safe_path");
    }
    return 0;
}
