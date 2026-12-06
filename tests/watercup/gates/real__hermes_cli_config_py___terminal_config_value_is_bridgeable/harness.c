/* gate: real__hermes_cli_config_py___terminal_config_value_is_bridgeable
 * Fixtures "KEY|VALUE_JSON". Pack 0/1. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int config_py_terminal_config_value_is_bridgeable(const char *key, const json_t *value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_terminal_config_value_is_bridgeable");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *key = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        char *err = NULL;
        json_t *v = bar ? json_parse(bar + 1, &err) : NULL;
        char pack[8];
        snprintf(pack, sizeof(pack), "%d", config_py_terminal_config_value_is_bridgeable(key, v));
        WCUP_VALSTR(pack);
        free(key);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_terminal_config_value_is_bridgeable");
    }
    return 0;
}
