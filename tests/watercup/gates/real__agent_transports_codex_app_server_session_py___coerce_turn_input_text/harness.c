/* gate: real__agent_transports_codex_app_server_session_py___coerce_turn_input_text
 *
 * Was a GAP SENTINEL: it returned the literal "_coerce_turn_input_text" for every input, so the gate read as a gap
 * whatever src/ held. The port is cas2_coerce_turn_input_text (src/agent/transports/codex_app_server_session_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * cas2_coerce_turn_input_text(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_coerce_turn_input_text");
        char *r = cas2_coerce_turn_input_text(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_coerce_turn_input_text");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
