/* gate: real__hermes_cli_config_py__resolve_turn_limit
 * Fixtures are "RAW_JSON|DEFAULT". Pack decimal result. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern long long resolve_turn_limit(const json_t *raw, long long default_value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("resolve_turn_limit");
        const char *fix = argv[i];
        const char *bar = strrchr(fix, '|');
        char *raw_s = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        long dflt = bar ? strtol(bar + 1, NULL, 10) : 90;
        char *err = NULL;
        json_t *raw = json_parse(raw_s, &err);
        long long res = resolve_turn_limit(raw, dflt);
        char pack[64];
        snprintf(pack, sizeof(pack), "%lld", res);
        WCUP_VALSTR(pack);
        if (raw) json_free(raw);
        free(raw_s); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_turn_limit");
    }
    return 0;
}
