/* gate: gateway_trust_env */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_trust_env_core(int kind, int bool_val, const char *str_val);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gateway_trust_env");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *vv = json_obj_get(fx, "value");
        int kind = 0;
        int bv = 0;
        const char *sv = NULL;
        if (vv) {
            if (vv->type == JSON_BOOL) { kind = 1; bv = vv->bool_val ? 1 : 0; }
            else if (vv->type == JSON_STRING) { kind = 2; sv = vv->str_val; }
            else if (vv->type != JSON_NULL) kind = 3;
        }
        int r = gw_trust_env_core(kind, bv, sv);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("gateway_trust_env");
    }
    return 0;
}
