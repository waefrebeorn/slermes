/* generated gate (rebuild): cli_agent_anthropic_adapter__forbids_sampling_params  <- agent/anthropic_adapter.py::_forbids_sampling_params
 * C prototype: int cli_agent_anthropic_adapter__forbids_sampling_params(const char *model) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern int cli_agent_anthropic_adapter__forbids_sampling_params(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cli_agent_anthropic_adapter__forbids_sampling_params");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        int r = cli_agent_anthropic_adapter__forbids_sampling_params(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("cli_agent_anthropic_adapter__forbids_sampling_params");
    }
    return 0;
}
