/* gate: _nous_api_key */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_nous_api_key_core(const json_t *provider, int agent_usable, int access_usable);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_nous_api_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "provider") : NULL;
        json_t *av = fx ? json_obj_get(fx, "agent_usable") : NULL;
        json_t *acv = fx ? json_obj_get(fx, "access_usable") : NULL;
        char *rr = auxc_nous_api_key_core(pv,
            av && av->type == JSON_BOOL && av->bool_val ? 1 : 0,
            acv && acv->type == JSON_BOOL && acv->bool_val ? 1 : 0);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_nous_api_key");
    }
    return 0;
}
