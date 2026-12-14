/* gate: real__gateway_relay___init___py___policy_url
 *
 * Was a GAP SENTINEL: it returned the literal "_policy_url" for every input, so the gate read as a gap
 * whatever src/ held. The port is rly_policy_url (src/gateway/relay/relay_init_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * rly_policy_url(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_policy_url");
        char *r = rly_policy_url(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_policy_url");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
