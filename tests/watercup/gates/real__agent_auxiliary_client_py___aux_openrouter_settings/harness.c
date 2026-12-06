/* gate: _aux_openrouter_settings core -- fixtures CFG_JSON pack free|model */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_aux_openrouter_settings(const char *config_json, bool *out_free_only,
                                        char *out_model, size_t out_model_sz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_aux_openrouter_settings");
        bool free_only = false;
        char model[256];
        model[0] = '\0';
        int rc = auxc_aux_openrouter_settings(argv[i], &free_only, model, sizeof(model));
        char pack[512];
        snprintf(pack, sizeof(pack), "%d:%s", free_only ? 1 : 0, rc == 0 ? model : "");
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_aux_openrouter_settings");
    }
    return 0;
}
