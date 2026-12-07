/* gate: _get_provider_chain */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_provider_chain_core(const json_t *names);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_provider_chain");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_provider_chain_core(json_obj_get(fx, "names"));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_provider_chain");
    }
    return 0;
}
