/* gate: port__hermes_cli_config_py__get_missing_config_fields
 *
 * Fixtures are "CURRENT_JSON|DEFAULTS_JSON"; pack the JSON array dump.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *cfg_get_missing_config_fields(const char *config_json, const char *defaults_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_missing_config_fields <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_missing_config_fields");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *cur_s = bar ? strndup(fix, (size_t)(bar - fix)) : NULL;
        char *res = (cur_s && bar) ? cfg_get_missing_config_fields(cur_s, bar + 1) : NULL;
        WCUP_VALSTR(res ? res : "NULL");
        free(res); free(cur_s);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_missing_config_fields");
    }
    return 0;
}
