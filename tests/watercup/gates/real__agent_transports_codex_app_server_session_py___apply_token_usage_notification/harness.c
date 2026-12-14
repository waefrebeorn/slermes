/* gate: real__agent_transports_codex_app_server_session_py___apply_token_usage_notification
 *
 * Was a GAP SENTINEL: it returned the literal "_apply_token_usage_notification" for every input, so the gate read as a gap
 * whatever src/ held. The port is cas2_apply_token_usage_notification (src/agent/transports/codex_app_server_session_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cas2_apply_token_usage_notification(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_apply_token_usage_notification");
        char *r = cas2_apply_token_usage_notification(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_apply_token_usage_notification");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
