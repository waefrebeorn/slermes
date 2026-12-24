/* generated gate (rebuild): agent_agent_init_u_normalize_custom_provider_name  <- agent/agent_init.py::_normalize_custom_provider_name
 * C prototype: char * agent_agent_init_u_normalize_custom_provider_name(const char *value) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern char * agent_agent_init_u_normalize_custom_provider_name(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("agent_agent_init_u_normalize_custom_provider_name");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        char * r = agent_agent_init_u_normalize_custom_provider_name(arg);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("agent_agent_init_u_normalize_custom_provider_name");
    }
    return 0;
}
