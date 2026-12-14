/* gate: port__hermes_cli_foreign_sessions_py__parse_codex_session
 *
 * Was a GAP SENTINEL: it returned the literal "parse_codex_session" for every input, so the gate read as a gap
 * whatever src/ held. The port is foreign_sessions_parse_codex_session (src/hermes_cli/foreign_sessions_pure.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * foreign_sessions_parse_codex_session(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("parse_codex_session");
        char *r = foreign_sessions_parse_codex_session(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("parse_codex_session");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
