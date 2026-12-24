/* generated gate (rebuild): antr_base_url_needs_context_1m_beta  <- agent/anthropic_endpoints.py::_base_url_needs_context_1m_beta
 * C prototype: bool antr_base_url_needs_context_1m_beta(const char *base_url) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern bool antr_base_url_needs_context_1m_beta(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("antr_base_url_needs_context_1m_beta");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        bool r = antr_base_url_needs_context_1m_beta(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("antr_base_url_needs_context_1m_beta");
    }
    return 0;
}
