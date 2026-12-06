/* gate: real__hermes_cli_config_py___format_config_get_value
 * Fixtures "MODE|JSON" (MODE plain|json). Pack formatted text. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern void config_format_config_get_value_json(const json_t *value, int as_json, char *out, size_t out_sz);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_config_get_value");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        int as_json = (bar && strncmp(fix, "json", 4) == 0);
        char *err = NULL;
        json_t *v = bar ? json_parse(bar + 1, &err) : NULL;
        char *out = (char *)malloc(16384);
        config_format_config_get_value_json(v, as_json, out, 16384);
        WCUP_VALSTR(out);
        free(out);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_config_get_value");
    }
    return 0;
}
