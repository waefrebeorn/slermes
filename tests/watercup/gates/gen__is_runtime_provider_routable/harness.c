/* generated gate (rebuild): is_runtime_provider_routable  <- hermes_cli/auth.py::is_runtime_provider_routable
 * C prototype: bool is_runtime_provider_routable(const char *provider_id) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern bool is_runtime_provider_routable(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_runtime_provider_routable");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        bool r = is_runtime_provider_routable(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("is_runtime_provider_routable");
    }
    return 0;
}
