/* gate: _extract_url_query_params */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_extract_url_query_params_core(const char *url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_url_query_params");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_extract_url_query_params_core((json_obj_get(fx, "u") && json_obj_get(fx, "u")->type == JSON_STRING ? json_obj_get(fx, "u")->str_val : NULL));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_url_query_params");
    }
    return 0;
}
