/* gate: real__gateway_session_py___legacy_slack_session_key
 *
 * Was a GAP SENTINEL: it returned the literal "_legacy_slack_session_key" for every input, so the gate read as a gap
 * whatever src/ held. The port is legacy_slack_session_key (src/gateway/gw_session.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * legacy_slack_session_key(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_legacy_slack_session_key");
        char *r = legacy_slack_session_key(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_legacy_slack_session_key");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
