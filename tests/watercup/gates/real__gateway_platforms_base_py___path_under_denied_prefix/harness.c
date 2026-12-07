/* gate: _path_under_denied_prefix */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_path_under_denied_core(const char *path, const json_t *denied_arr, const char *home);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_path_under_denied_prefix");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        snprintf(pack, sizeof(pack), "%d", gw_path_under_denied_core((json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL), json_obj_get(fx, "denied"), (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL)));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_path_under_denied_prefix");
    }
    return 0;
}
