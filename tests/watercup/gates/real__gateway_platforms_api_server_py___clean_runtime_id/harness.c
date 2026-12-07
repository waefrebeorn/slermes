/* gate: _clean_runtime_id */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_runtime_core(const char *value, int is_null, int has_nul, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_clean_runtime_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cr[8192];
        gw_apis_clean_runtime_core((json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL), (json_obj_get(fx, "value") == NULL || json_obj_get(fx, "value")->type == JSON_NULL) ? 1 : 0, (json_obj_get(fx, "has_nul") && json_obj_get(fx, "has_nul")->type == JSON_BOOL && json_obj_get(fx, "has_nul")->bool_val ? 1 : 0), (long long)(json_obj_get(fx, "max_len") && json_obj_get(fx, "max_len")->type == JSON_NUMBER ? json_obj_get(fx, "max_len")->num_val : 0.0), cr, sizeof(cr));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", cr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_clean_runtime_id");
    }
    return 0;
}
