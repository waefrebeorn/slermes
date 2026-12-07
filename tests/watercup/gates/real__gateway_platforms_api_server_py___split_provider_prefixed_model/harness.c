/* gate: _split_provider_prefixed_model */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_split_provider_core(const char *model, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_split_provider_prefixed_model");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sp[2048];
        gw_apis_split_provider_core((json_obj_get(fx, "model") && json_obj_get(fx, "model")->type == JSON_STRING ? json_obj_get(fx, "model")->str_val : NULL), sp, sizeof(sp));
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", sp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_split_provider_prefixed_model");
    }
    return 0;
}
