/* gate: _gateway_provider_error_reply */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_provider_reply_core(const char *text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_gateway_provider_error_reply");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pr[4096];
        gw_provider_reply_core((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), pr, sizeof(pr));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", pr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_provider_error_reply");
    }
    return 0;
}
