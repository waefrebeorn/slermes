/* gate: _relay_auxiliary_metadata */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_relay_metadata_core(json_t *context, const char *provider, const char *api_mode);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_relay_auxiliary_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *ctx = json_obj_get(fx, "context");
        json_t *cc = ctx ? json_copy(ctx) : json_object();
        char *rr = auxc_relay_metadata_core(cc, (json_obj_get(fx, "provider") && json_obj_get(fx, "provider")->type == JSON_STRING ? json_obj_get(fx, "provider")->str_val : NULL), (json_obj_get(fx, "api_mode") && json_obj_get(fx, "api_mode")->type == JSON_STRING ? json_obj_get(fx, "api_mode")->str_val : NULL));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_relay_auxiliary_metadata");
    }
    return 0;
}
