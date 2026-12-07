/* gate: _resolve_runtime_agent_kwargs_for_provider */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_runtime_kwargs_provider_core(const json_t *runtime);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_resolve_runtime_agent_kwargs_for_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_runtime_kwargs_provider_core(json_obj_get(fx, "runtime"));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_resolve_runtime_agent_kwargs_for_provider");
    }
    return 0;
}
