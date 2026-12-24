/* generated gate (rebuild): antr_is_third_party_anthropic_endpoint  <- agent/anthropic_endpoints.py::_is_third_party_anthropic_endpoint
 * C prototype: bool antr_is_third_party_anthropic_endpoint(const char *base_url) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern bool antr_is_third_party_anthropic_endpoint(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("antr_is_third_party_anthropic_endpoint");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        bool r = antr_is_third_party_anthropic_endpoint(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("antr_is_third_party_anthropic_endpoint");
    }
    return 0;
}
