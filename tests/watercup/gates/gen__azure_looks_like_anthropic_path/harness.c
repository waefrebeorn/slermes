/* generated gate (rebuild): azure_looks_like_anthropic_path  <- hermes_cli/azure_detect.py::_looks_like_anthropic_path
 * C prototype: int azure_looks_like_anthropic_path(const char *url) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern int azure_looks_like_anthropic_path(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("azure_looks_like_anthropic_path");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        int r = azure_looks_like_anthropic_path(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("azure_looks_like_anthropic_path");
    }
    return 0;
}
