/* gate: _non_conversational_metadata */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_non_conversational_core(const char *platform_raw, const json_t *metadata, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_non_conversational_metadata");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char nc[4096];
        gw_non_conversational_core((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), json_obj_get(fx, "metadata"), nc, sizeof(nc));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", nc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_non_conversational_metadata");
    }
    return 0;
}
