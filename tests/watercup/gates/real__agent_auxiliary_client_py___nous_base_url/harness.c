/* gate: real__agent_auxiliary_client_py___nous_base_url
 *
 * Was a GAP SENTINEL: it returned the literal "_nous_base_url" for every input, so the gate read as a gap
 * whatever src/ held. The port is auxc_nous_base_url (src/agent/auxiliary_client.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * auxc_nous_base_url(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_nous_base_url");
        char *r = auxc_nous_base_url(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_nous_base_url");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
