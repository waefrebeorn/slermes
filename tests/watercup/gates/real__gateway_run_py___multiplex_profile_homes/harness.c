/* gate: _multiplex_profile_homes */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_multiplex_homes_core(int has_reserved, const json_t *reserved, const json_t *served, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_multiplex_profile_homes");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char mh[4096];
        gw_multiplex_homes_core((json_obj_get(fx, "has_reserved") && json_obj_get(fx, "has_reserved")->type == JSON_BOOL && json_obj_get(fx, "has_reserved")->bool_val ? 1 : 0), json_obj_get(fx, "reserved"), json_obj_get(fx, "served"), mh, sizeof(mh));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", mh);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_multiplex_profile_homes");
    }
    return 0;
}
