/* gate: real__hermes_cli_config_providers_py__stringify_provider_map
 * links the REAL C port: src/hermes_cli/config_gaps.c::stringify_provider_map
 *   (was `return strdup("{}")` -- a constant -- before this gate existed).
 * LIVE twin: hermes_cli/config_providers.py::stringify_provider_map
 * Input argv: one providers payload (JSON) per arg. Cup: the copied map as JSON text.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *stringify_provider_map(const char *providers_json);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("stringify_provider_map");
        char *r = stringify_provider_map(argv[i]);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("stringify_provider_map");
    }
    return 0;
}
