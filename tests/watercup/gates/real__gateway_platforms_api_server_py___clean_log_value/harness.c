/* gate: _clean_log_value */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_log_core(const char *value, int is_null, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_clean_log_value");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cl[8192];
        gw_apis_clean_log_core((json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL), (json_obj_get(fx, "value") == NULL || json_obj_get(fx, "value")->type == JSON_NULL) ? 1 : 0, (long long)(json_obj_get(fx, "max_len") && json_obj_get(fx, "max_len")->type == JSON_NUMBER ? json_obj_get(fx, "max_len")->num_val : 0.0), cl, sizeof(cl));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", cl);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_clean_log_value");
    }
    return 0;
}
