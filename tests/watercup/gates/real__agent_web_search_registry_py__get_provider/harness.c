/* gate: real__agent_web_search_registry_py__get_provider
 *
 * Was a GAP SENTINEL: it returned the literal "get_provider" for every input, so the gate read as a gap
 * whatever src/ held. The port is wsr_get_provider (src/agent/web_search_registry_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * wsr_get_provider(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_provider");
        char *r = wsr_get_provider(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("get_provider");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
