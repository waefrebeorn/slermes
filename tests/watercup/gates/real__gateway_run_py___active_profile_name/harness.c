/* gate: _active_profile_name */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_active_profile_core(int raises, const char *name, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_active_profile_name");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ap[256];
        gw_active_profile_core((json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0), (json_obj_get(fx, "name") && json_obj_get(fx, "name")->type == JSON_STRING ? json_obj_get(fx, "name")->str_val : NULL), ap, sizeof(ap));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", ap);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_active_profile_name");
    }
    return 0;
}
