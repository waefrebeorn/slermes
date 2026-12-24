/* generated gate (rebuild): cp_is_manual_source  <- agent/credential_pool.py::_is_manual_source
 * C prototype: bool cp_is_manual_source(const char *source) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern bool cp_is_manual_source(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cp_is_manual_source");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        bool r = cp_is_manual_source(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("cp_is_manual_source");
    }
    return 0;
}
