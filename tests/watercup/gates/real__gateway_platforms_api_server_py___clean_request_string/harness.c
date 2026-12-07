/* gate: _clean_request_string */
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
        WCUP_BEGIN("_clean_request_string");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *vv = json_obj_get(fx, "value");
            if (!vv || vv->type != JSON_STRING) {
                snprintf(pack, sizeof(pack), "none");
            } else {
                char cleaned[4096];
                gw_apis_clean_runtime_core(vv->str_val, 0, 0, 1000000000LL, cleaned, sizeof(cleaned));
                snprintf(pack, sizeof(pack), "%s", *cleaned ? cleaned : "none");
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_clean_request_string");
    }
    return 0;
}
