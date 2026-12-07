/* gate: _prefix_within_utf16_limit */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_prefix_utf16_core(const char *s, long long limit, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_prefix_within_utf16_limit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pu[8192];
        gw_prefix_utf16_core((json_obj_get(fx, "s") && json_obj_get(fx, "s")->type == JSON_STRING ? json_obj_get(fx, "s")->str_val : NULL), (long long)(json_obj_get(fx, "limit") && json_obj_get(fx, "limit")->type == JSON_NUMBER ? json_obj_get(fx, "limit")->num_val : 0.0), pu, sizeof(pu));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", pu);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prefix_within_utf16_limit");
    }
    return 0;
}
