/* gate: port__hermes_cli_config_py__redact_config_value
 *
 * Fixtures are JSON values; pack the JSON dump (python-default
 * separators, matching libjson dumps) of the redacted copy.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_redact_config_value_json(const json_t *value);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s redact_config_value <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("redact_config_value");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        json_t *res = v ? config_redact_config_value_json(v) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("redact_config_value");
    }
    return 0;
}
