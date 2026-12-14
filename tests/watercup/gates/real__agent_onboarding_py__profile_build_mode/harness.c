/* gate: real__agent_onboarding_py__profile_build_mode
 *
 * Was a GAP SENTINEL: it returned the literal "profile_build_mode" for every input, so the gate read as a gap
 * whatever src/ held. The port is obd_profile_build_mode (src/agent/onboarding_ports.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "watercup.h"

extern char * obd_profile_build_mode(const char *x);

static int g_calls = 0;

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("profile_build_mode");
        char *r = obd_profile_build_mode(argv[i]);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("profile_build_mode");
        g_calls++;
    }
    return g_calls ? 0 : 2;
}
