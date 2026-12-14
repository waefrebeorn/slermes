/* gate: real__gateway_slash_commands_py___gateway_session_origin_for_id
 *
 * Was a GAP SENTINEL: it returned the literal "_gateway_session_origin_for_id" for every input, so the gate read as a gap
 * whatever src/ held. The port is slash_session_origin_for_id (src/gateway/slash_commands.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern const char * slash_session_origin_for_id(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_gateway_session_origin_for_id");
        const char *r = slash_session_origin_for_id(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_gateway_session_origin_for_id");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
