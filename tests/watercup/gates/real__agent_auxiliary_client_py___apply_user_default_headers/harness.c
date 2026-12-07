/* gate: _apply_user_default_headers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_apply_user_default_headers_core(const json_t *headers, const json_t *cfg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_apply_user_default_headers");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_apply_user_default_headers_core(json_obj_get(fx, "headers"), json_obj_get(fx, "cfg"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_apply_user_default_headers");
    }
    return 0;
}
