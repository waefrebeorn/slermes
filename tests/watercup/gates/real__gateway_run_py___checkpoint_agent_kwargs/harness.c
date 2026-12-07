/* gate: _checkpoint_agent_kwargs */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_checkpoint_kwargs_core(const json_t *config);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_checkpoint_agent_kwargs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_checkpoint_kwargs_core(json_obj_get(fx, "cfg"));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_checkpoint_agent_kwargs");
    }
    return 0;
}
