/* gate: real__agent_file_safety_py__classify_cross_profile_target
 *
 * Was a GAP SENTINEL: it returned the literal "classify_cross_profile_target" for every input, so the gate read as a gap
 * whatever src/ held. The port is fsf_classify_cross_profile_target (src/agent/file_safety_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern bool fsf_classify_cross_profile_target(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("classify_cross_profile_target");
        bool r = fsf_classify_cross_profile_target(argv[i]);
        WCUP_VALSTR(r ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("classify_cross_profile_target");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
