/* generated gate (rebuild): agent_redact_u_canonical_url_param_name  <- agent/redact.py::_canonical_url_param_name
 * C prototype: char * agent_redact_u_canonical_url_param_name(const char *arg) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern char * agent_redact_u_canonical_url_param_name(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("agent_redact_u_canonical_url_param_name");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        char * r = agent_redact_u_canonical_url_param_name(arg);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("agent_redact_u_canonical_url_param_name");
    }
    return 0;
}
