/* gate: _resolve_aux_verify */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_resolve_aux_verify_core(const char *ca_bundle, const json_t *ssl_verify_node, int cert_env_present);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_aux_verify");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "verify") : NULL;
        json_t *ev = fx ? json_obj_get(fx, "cert_env") : NULL;
        int r = auxc_resolve_aux_verify_core((json_obj_get(fx, "ca") && json_obj_get(fx, "ca")->type == JSON_STRING ? json_obj_get(fx, "ca")->str_val : NULL), sv, (ev && ev->type == JSON_BOOL && ev->bool_val) ? 1 : 0);
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", r == 0 ? "false" : (r == 2 ? "ctx" : "true"));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_aux_verify");
    }
    return 0;
}
