/* gate: real__agent_auxiliary_client_py___read_main_api_key_if_same_host
 *
 * Was a GAP SENTINEL: it returned the literal "_read_main_api_key_if_same_host" for every input, so the gate read as a gap
 * whatever src/ held. The port is aux__read_main_api_key_if_same_host (src/agent/auxiliary_client_runtime.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * aux__read_main_api_key_if_same_host(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_main_api_key_if_same_host");
        char *r = aux__read_main_api_key_if_same_host(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_read_main_api_key_if_same_host");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
