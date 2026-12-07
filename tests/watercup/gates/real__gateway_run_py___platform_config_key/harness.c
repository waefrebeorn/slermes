/* gate: _platform_config_key */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_platform_config_key(const char *platform, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_platform_config_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pk[128];
        gw_platform_config_key((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), pk, sizeof(pk));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", pk);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_platform_config_key");
    }
    return 0;
}
