/* gate: _credential_pool_for_provider */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_credential_pool_core(int provider_blank, int raises, const char *pool_tag, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_credential_pool_for_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cp[512];
        json_t *pv = fx ? json_obj_get(fx, "provider") : NULL;
        int blank = (!pv || pv->type == JSON_NULL || (pv->type == JSON_STRING && !*pv->str_val)) ? 1 : 0;
        gw_credential_pool_core(blank, (json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0),
            json_obj_get(fx, "pool") && json_obj_get(fx, "pool")->type == JSON_STRING ? json_obj_get(fx, "pool")->str_val : NULL,
            cp, sizeof(cp));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", cp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_credential_pool_for_provider");
    }
    return 0;
}
