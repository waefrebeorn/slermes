/* gate: _path_lacks_deliverable_extension */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_lacks_deliverable_ext_core(const char *path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_path_lacks_deliverable_extension");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_lacks_deliverable_ext_core((json_obj_get(fx, "path") && json_obj_get(fx, "path")->type == JSON_STRING ? json_obj_get(fx, "path")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_path_lacks_deliverable_extension");
    }
    return 0;
}
