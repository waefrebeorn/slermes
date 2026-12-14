/* gate: real__hermes_cli_config_providers_py___canonical_api_mode
 * links the REAL C port: src/agent/auxiliary_client.c::auxc_canonical_api_mode_core, reached through
 * src/hermes_cli/config_gaps.c::canonical_api_mode (one implementation; the config_gaps name was a
 * no-argument stub returning "openai" for every input).
 * LIVE twin: hermes_cli/config_providers.py::_canonical_api_mode
 *
 * Input argv: one api_mode spelling per arg.
 * Cup: the canonical transport name, or the cleaned spelling when the alias is unknown.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

char *canonical_api_mode(const char *api_mode);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("canonical_api_mode");
        char *r = canonical_api_mode(argv[i]);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("canonical_api_mode");
    }
    return 0;
}
