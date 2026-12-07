/* gate: _platform_name */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_platform_name_core(const char *value, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_platform_name");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pn[256];
        gw_platform_name_core((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), pn, sizeof(pn));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", pn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_platform_name");
    }
    return 0;
}
