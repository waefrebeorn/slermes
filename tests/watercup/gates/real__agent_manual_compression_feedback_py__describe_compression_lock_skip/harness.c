/* gate: real__agent_manual_compression_feedback_py__describe_compression_lock_skip
 *
 * Was a GAP SENTINEL: it returned the literal "describe_compression_lock_skip" for every input, so the gate read as a gap
 * whatever src/ held. The port is mcf_describe_compression_lock_skip (src/agent/core_helpers.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * mcf_describe_compression_lock_skip(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("describe_compression_lock_skip");
        char *r = mcf_describe_compression_lock_skip(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("describe_compression_lock_skip");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
