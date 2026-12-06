/* gate: real__hermes_cli_config_py__split_model_config_default
 * Fixtures are JSON values; pack "<model>|<provider>". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void split_model_config_default(const json_t *raw_default, char **out_model, char **out_provider);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("split_model_config_default");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        char *model = NULL, *prov = NULL;
        split_model_config_default(v, &model, &prov);
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s|%s", model ? model : "", prov ? prov : "");
        WCUP_VALSTR(pack);
        free(model); free(prov);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("split_model_config_default");
    }
    return 0;
}
