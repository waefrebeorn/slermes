/* gate: real__hermes_cli_config_py__get_compatible_custom_providers
 * Fixtures are CFG_JSON values; pack dump(result). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *config_py_get_compatible_custom_providers(const json_t *config);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_compatible_custom_providers");
        char *err = NULL;
        json_t *cfg = json_parse(argv[i], &err);
        json_t *res = cfg ? config_py_get_compatible_custom_providers(cfg) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (cfg) json_free(cfg);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_compatible_custom_providers");
    }
    return 0;
}
