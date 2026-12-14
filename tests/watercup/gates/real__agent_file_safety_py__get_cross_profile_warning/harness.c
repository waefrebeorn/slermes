/* gate: real__agent_file_safety_py__get_cross_profile_warning
 *
 * Was a GAP SENTINEL: it returned the literal "get_cross_profile_warning" for every input, so the gate read as a gap
 * whatever src/ held. The port is fsf_get_cross_profile_warning (src/agent/file_safety_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * fsf_get_cross_profile_warning(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_cross_profile_warning");
        char *r = fsf_get_cross_profile_warning(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("get_cross_profile_warning");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
