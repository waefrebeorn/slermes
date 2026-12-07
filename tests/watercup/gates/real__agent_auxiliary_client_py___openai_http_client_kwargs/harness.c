/* gate: _openai_http_client_kwargs */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_openai_http_client_kwargs_core(int builder_ok);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_openai_http_client_kwargs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *bv = fx ? json_obj_get(fx, "builder_ok") : NULL;
        char *rr = auxc_openai_http_client_kwargs_core(bv && bv->type == JSON_BOOL && bv->bool_val ? 1 : 0);
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr && strstr(rr, "\"client\"") ? "client" : "empty");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_openai_http_client_kwargs");
    }
    return 0;
}
